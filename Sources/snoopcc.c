#include "snoopcc.h"
#include "libtcc.h"

#include <string.h>
#include <stdio.h>
#include <setjmp.h>
#include <signal.h>

static char g_err[1024];

static void err_cb(void *u, const char *msg) {
    (void)u;
    size_t used = strlen(g_err);
    if (used < sizeof(g_err) - 1)
        snprintf(g_err + used, sizeof(g_err) - used, "%s\n", msg);
}

static sigjmp_buf g_jmp;
static volatile sig_atomic_t g_sig;
static void on_fault(int s) { g_sig = s; siglongjmp(g_jmp, 1); }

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

typedef int (*fn2)(int, int);

int snoop_compile_run(const char *libpath, const char *src, const char *fname,
                      int a, int b, int *ok, char *report, int rlen) {
    int pos = 0;
    if (ok) *ok = 0;
    g_err[0] = 0;
    #define APP(...) do { if (pos < rlen) pos += snprintf(report + pos, (size_t)(rlen - pos), __VA_ARGS__); } while (0)

    TCCState *s = tcc_new();
    if (!s) { APP("tcc_new() failed\n"); return 0; }

    tcc_set_error_func(s, NULL, err_cb);
    tcc_set_lib_path(s, libpath);
    tcc_set_output_type(s, TCC_OUTPUT_MEMORY);

    if (tcc_compile_string(s, src) == -1) {
        APP("COMPILE ERROR:\n%s", g_err[0] ? g_err : "(no detail)\n");
        tcc_delete(s);
        return 0;
    }

    if (tcc_relocate(s) < 0) {
        APP("RELOCATE FAILED:\n%s", g_err[0] ? g_err : "(no detail)\n");
        tcc_delete(s);
        return 0;
    }

    fn2 f = (fn2)tcc_get_symbol(s, fname);
    if (!f) {
        APP("symbol '%s' not found after compile\n", fname);
        if (g_err[0]) APP("--- tcc log ---\n%s", g_err);
        tcc_delete(s);
        return 0;
    }

    struct sigaction sa, o1, o2, o3, o4, o5;
    sa.sa_handler = on_fault;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGSEGV, &sa, &o1);
    sigaction(SIGBUS,  &sa, &o2);
    sigaction(SIGILL,  &sa, &o3);
    sigaction(SIGTRAP, &sa, &o4);
    sigaction(SIGABRT, &sa, &o5);

    int r = 0, good = 0;
    g_sig = 0;
    if (sigsetjmp(g_jmp, 1) == 0) { r = f(a, b); good = 1; }

    sigaction(SIGSEGV, &o1, NULL);
    sigaction(SIGBUS,  &o2, NULL);
    sigaction(SIGILL,  &o3, NULL);
    sigaction(SIGTRAP, &o4, NULL);
    sigaction(SIGABRT, &o5, NULL);

    if (good) {
        APP("Compiled on device.\n%s(%d, %d) = %d\n", fname, a, b, r);
        if (ok) *ok = 1;
    } else {
        APP("Compiled, but execution FAULTED (%s)\n", signame(g_sig));
    }
    if (g_err[0]) APP("--- tcc log ---\n%s", g_err);

    tcc_delete(s);
    return r;
}
