/* scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
 * Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE. */
/*
 * Force-included into lunasvg and its plutovg (cmake/deps/lunasvg) on POSIX systems, so the Linux client runs on
 * glibc 2.34: glibc 2.35 added new hypot and hypotf, hypot@GLIBC_2.35 and hypotf@GLIBC_2.35, and links new calls to
 * them. This binds plutovg's calls (its path lengths and dashes) to the hypot and hypotf every glibc since 2.2.5 has,
 * as cmake/deps/ffmpeg-linux-glibc.h does for FFmpeg. Their results are only drawn into the interface's pictures.
 * Elsewhere (no glibc) it does nothing.
 */
#if defined(__has_include)
#if __has_include(<features.h>)
#include <features.h>
#endif
#endif
#if defined(__x86_64__) && defined(__GLIBC__)
__asm__(".symver hypot,hypot@GLIBC_2.2.5");
__asm__(".symver hypotf,hypotf@GLIBC_2.2.5");
#endif
