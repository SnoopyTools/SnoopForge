/* Minimal config for SnoopForge's on-device build.
   No target is forced here: tcc.h auto-detects TCC_TARGET_ARM64 and
   TCC_TARGET_MACHO from the compiler's own __aarch64__ / __APPLE__ macros.
   The library directory is overridden at runtime via tcc_set_lib_path(). */

#define TCC_VERSION "0.9.28rc"

#ifndef CONFIG_TCCDIR
#define CONFIG_TCCDIR "/tmp/tcc"
#endif

#define CONFIG_TCC_PREDEFS 1
