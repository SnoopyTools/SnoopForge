#ifndef jitexec_h
#define jitexec_h

// Runs a tiny ARM64 function (a + b) written into memory at runtime.
// Tries three ways of getting executable memory, guarding each against
// faults so a bad path is reported instead of crashing the app.
//
// Writes a human-readable per-path log into `report` (up to report_len).
// *method is set to the first path that executed cleanly (0 = none):
//   1 = MAP_JIT + write-protect toggle
//   2 = plain RWX mmap
//   3 = mmap RW then mprotect to RX
// Returns the computed result if any path worked, else 0.
int jit_run_add(int a, int b, int *method, char *report, int report_len);

#endif /* jitexec_h */
