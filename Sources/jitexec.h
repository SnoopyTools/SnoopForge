#ifndef jitexec_h
#define jitexec_h

// Runs a tiny ARM64 function that was written into memory at runtime.
// The function computes a + b. Returns the result.
// *method reports how the JIT mapping was obtained:
//   0 = failed (no usable path — JIT not active)
//   1 = MAP_JIT + pthread_jit_write_protect toggle
//   2 = plain RWX mmap
//   3 = mmap RW then mprotect to RX
int jit_run_add(int a, int b, int *method);

#endif /* jitexec_h */
