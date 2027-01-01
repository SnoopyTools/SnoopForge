#ifndef snoopcc_h
#define snoopcc_h

// Compiles C `src` on-device with TinyCC, relocates it into executable
// memory, looks up `fname` (expected signature int(int,int)) and calls it
// with (a, b). The call is fault-guarded so a crash is reported, not fatal.
//
// libpath: directory containing libtcc1.a (the app bundle resource path).
// Writes a human-readable diagnostic into `report`.
// Returns the function's result; *ok is set to 1 only if it truly executed.
int snoop_compile_run(const char *libpath, const char *src, const char *fname,
                      int a, int b, int *ok, char *report, int report_len);

#endif /* snoopcc_h */
