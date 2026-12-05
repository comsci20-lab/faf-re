#pragma once

// Which of two places a member is declared at (engine addition).
//
// The recovered classes keep the 2007 binary's member order on x86, where offsets are checked
// (LayoutAsserts.h) and object sizes pick the allocator's lane. A 64-bit build can't have that layout
// anyway, so there the members every tick reads sit together, on few cache lines, and the rest behind
// them. A member that moves is declared twice: FAF_RETAIL_PLACE(...) at its place in the binary and
// FAF_PACKED_PLACE(...) at its 64-bit place; one of the two expands to nothing.
//
// Members whose construction or destruction does something (handles, containers, strings) keep their
// order among themselves, so what a constructor or a destructor does, and in which order, stays the same.
//
// Write the `;` after the macro, not in it: FAF_PACKED_PLACE(bool mFlag);
#include "PlatformDefines.h"

#if FAFRE_ARCH_64BIT
#define FAF_RETAIL_PLACE(...)
#define FAF_PACKED_PLACE(...) __VA_ARGS__
#else
#define FAF_RETAIL_PLACE(...) __VA_ARGS__
#define FAF_PACKED_PLACE(...)
#endif
