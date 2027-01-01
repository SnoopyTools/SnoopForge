#include "jitexec.h"

#include <sys/mman.h>
#include <dlfcn.h>
#include <libkern/OSCacheControl.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <setjmp.h>
#include <signal.h>

// Hand-assembled ARM64:
//   add w0, w0, w1   -> 0x0B010000   (w0 = a + b)
//   ret              -> 0xD65F03C0
static const uint32_t kCode[] = { 0x0B010000u, 0xD65F03C0u };

typedef int  (*add_fn)(int, int);
typedef void (*jit_wp_t)(int);   // pthread_jit_write_protect_np

static sigjmp_buf g_jmp;
static volatile sig_atomic_t g_sig;

static void fault_handler(int sig) {
    g_sig = sig;
    siglongjmp(g_jmp, 1);
}

static const char *signame(int s) {
    switch (s) {
        case SIGSEGV: return "SIGSEGV";
        case SIGBUS:  return "SIGBUS";
        case SIGILL:  return "SIGILL";
        case SIGTRAP: return "SIGTRAP";
        case SIGABRT: return "SIGABRT";
        default:      return "signal";
    }
}

// Prepare one memory region and call into it, guarded against faults.
// Returns 1 on clean execution (sets *out); 0 otherwise.
// *mapped = whether mmap succeeded. *fsig = fault signal, or -errno if mprotect failed.
static int run_path(int p, int a, int b, int *out, int *fsig, int *mapped, jit_wp_t jit_wp) {
    const size_t len = 4096;
    void *mem;
    *mapped = 0;
    *fsig = 0;

    if (p == 1)
        mem = mmap(NULL, len, PROT_READ | PROT_WRITE | PROT_EXEC,
                   MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    else if (p == 2)
        mem = mmap(NULL, len, PROT_READ | PROT_WRITE | PROT_EXEC,
                   MAP_PRIVATE | MAP_ANON, -1, 0);
    else
        mem = mmap(NULL, len, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANON, -1, 0);

    if (mem == MAP_FAILED) return 0;
    *mapped = 1;

    struct sigaction sa, o1, o2, o3, o4, o5;
    sa.sa_handler = fault_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGSEGV, &sa, &o1);
    sigaction(SIGBUS,  &sa, &o2);
    sigaction(SIGILL,  &sa, &o3);
    sigaction(SIGTRAP, &sa, &o4);
    sigaction(SIGABRT, &sa, &o5);

    int ok = 0, mperr = 0;
    g_sig = 0;

    if (sigsetjmp(g_jmp, 1) == 0) {
        if (p == 1 && jit_wp) jit_wp(0);          // JIT region writable
        memcpy(mem, kCode, sizeof(kCode));
        if (p == 1 && jit_wp) jit_wp(1);          // JIT region executable
        if (p == 3) {
            if (mprotect(mem, len, PROT_READ | PROT_EXEC) != 0) { mperr = errno; goto done; }
        }
        sys_icache_invalidate(mem, sizeof(kCode));
        *out = ((add_fn)mem)(a, b);
        ok = 1;
    } else {
        *fsig = g_sig;
        ok = 0;
    }

done:
    sigaction(SIGSEGV, &o1, NULL);
    sigaction(SIGBUS,  &o2, NULL);
    sigaction(SIGILL,  &o3, NULL);
    sigaction(SIGTRAP, &o4, NULL);
    sigaction(SIGABRT, &o5, NULL);
    munmap(mem, len);

    if (mperr) { *fsig = -mperr; return 0; }
    return ok;
}

int jit_run_add(int a, int b, int *method, char *report, int rlen) {
    jit_wp_t jit_wp = (jit_wp_t)dlsym(RTLD_DEFAULT, "pthread_jit_write_protect_np");
    if (method) *method = 0;

    int pos = 0, result = 0, have = 0;
    #define APPEND(...) do { if (pos < rlen) pos += snprintf(report + pos, (size_t)(rlen - pos), __VA_ARGS__); } while (0)

    APPEND("pthread_jit_write_protect_np: %s\n\n", jit_wp ? "found" : "not found");

    for (int p = 1; p <= 3; p++) {
        const char *name = (p == 1) ? "MAP_JIT + toggle"
                         : (p == 2) ? "RWX mmap"
                                    : "mmap RW -> mprotect RX";
        if (p == 1 && !jit_wp) {
            APPEND("[%d] %s: skipped (symbol absent)\n", p, name);
            continue;
        }

        int out = 0, fsig = 0, mapped = 0;
        int ok = run_path(p, a, b, &out, &fsig, &mapped, jit_wp);

        if (!mapped) {
            APPEND("[%d] %s: mmap failed (errno %d)\n", p, name, errno);
        } else if (ok) {
            APPEND("[%d] %s: executed OK -> %d\n", p, name, out);
            if (!have) { result = out; have = 1; if (method) *method = p; }
        } else if (fsig < 0) {
            APPEND("[%d] %s: mprotect failed (errno %d)\n", p, name, -fsig);
        } else {
            APPEND("[%d] %s: FAULTED (%s)\n", p, name, signame(fsig));
        }
    }

    if (!have) APPEND("\nNo path executed. JIT is not usable in this process.\n");
    else       APPEND("\nWinning path: %d\n", method ? *method : 0);

    return result;
}
