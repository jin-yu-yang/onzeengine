// SPDX-License-Identifier: LGPL-2.1-or-later
// SPDX-FileCopyrightText: 2026 Jinyu Yang
//
// Floating-point code in headers
//
// The core is compiled with fixed floating-point flags. A function that is defined
// in a header is compiled again in every file that includes it, with the flags of
// that file. Two things can go wrong:
//   1. Sharing. An inline function with external linkage is one function per
// program. The linker keeps one copy, and it may keep the copy of a host file that
// was compiled with other flags. The core would then run the host's arithmetic.
// Forced inlining alone does not prevent this. MSVC ignores __forceinline at /Ob0,
// which is its Debug default, and every compiler emits a shared copy when code
// takes the address of the function.
//   2. The caller's flags. Code that is inlined into a host file is the host's
// arithmetic.
//
// Rules:
//   - A function that is defined in a core header and computes or compares
// floating-point values is ONZE_FP_INLINE. The macro gives it internal linkage:
// every file has its own copy, and the linker shares none. So the core always runs
// the copy that was compiled with the core's
// flags, at any optimization level, also when code takes the address. The macro
// also forces inlining where the compiler allows it. That is for speed only.
//   - ONZE_FP_INLINE is for free functions at namespace scope. A member function
// cannot have internal linkage: on a member, the macro's `static` means a static
// member function, which is shared again. The compiler rejects that on a const
// member, and the lint on every member. A member function with floating-point
// arithmetic is defined in a .cpp file, or it becomes a free function.
//   - A function with external linkage that is defined in a header does not call an
// ONZE_FP_INLINE function. Its shared copy would call the helper of the file it
// came from. Such a caller is ONZE_FP_INLINE itself; a function template is
// `static`.
//   - Arithmetic whose result must be the same for every caller is defined in a
// `.cpp` file of the core: the distributions of the keyed RNG and the functions of
// onze::dmath that are declared without a body.

#pragma once

#if defined(_MSC_VER)
#define ONZE_FP_INLINE static __forceinline
#else
#define ONZE_FP_INLINE static inline __attribute__((always_inline))
#endif
