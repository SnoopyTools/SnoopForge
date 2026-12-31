#include "jitexec.h"

#include <sys/mman.h>
#include <dlfcn.h>
#include <libkern/OSCacheControl.h>
#include <string.h>
#include <stdint.h>

// pthread_jit_write_protect_np is marked unavailable on iOS in the public SDK,
// but the symbol exists at runtime when JIT is active. Resolve it dynamically.
typedef void (*jit_wp_t)(int);

// Hand-assembled ARM64:
//   add w0, w0, w1   -> 0x0B010000   (w0 = a + b)
//   ret              -> 0xD65F03C0
// Calling convention: first int in w0, second in w1, return in w0.
static const uint32_t kCode[] = { 0x0B010000u, 0xD65F03C0u };

typedef int (*add_fn)(int, int);

int jit_run_add(int a, int b, int *method) {
    const size_t len = 4096;
    void *mem;
    if (method) *method = 0;

    // Path 1: MAP_JIT. The sanctioned Apple route. Needs the JIT entitlement
    // or an active debugger (your LiveContainer JIT provides this).
    jit_wp_t jit_wp = (jit_wp_t)dlsym(RTLD_DEFAULT, "pthread_jit_write_protect_np");
    if (jit_wp) {
        mem = mmap(NULL, len, PROT_READ | PROT_WRITE | PROT_EXEC,
                   MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
        if (mem != MAP_FAILED) {
            jit_wp(0);                                // region writable
            memcpy(mem, kCode, sizeof(kCode));
            jit_wp(1);                                // region executable
            sys_icache_invalidate(mem, sizeof(kCode));
            int r = ((add_fn)mem)(a, b);
            munmap(mem, len);
            if (method) *method = 1;
            return r;
        }
    }

    // Path 2: plain RWX. Works when the process already has dynamic
    // code-signing active (JIT attached), without MAP_JIT.
    mem = mmap(NULL, len, PROT_READ | PROT_WRITE | PROT_EXEC,
               MAP_PRIVATE | MAP_ANON, -1, 0);
    if (mem != MAP_FAILED) {
        memcpy(mem, kCode, sizeof(kCode));
        sys_icache_invalidate(mem, sizeof(kCode));
        int r = ((add_fn)mem)(a, b);
        munmap(mem, len);
        if (method) *method = 2;
        return r;
    }

    // Path 3: map RW, fill, then flip to RX with mprotect.
    mem = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (mem != MAP_FAILED) {
        memcpy(mem, kCode, sizeof(kCode));
        if (mprotect(mem, len, PROT_READ | PROT_EXEC) == 0) {
            sys_icache_invalidate(mem, sizeof(kCode));
            int r = ((add_fn)mem)(a, b);
            munmap(mem, len);
            if (method) *method = 3;
            return r;
        }
        munmap(mem, len);
    }

    return 0;
}
