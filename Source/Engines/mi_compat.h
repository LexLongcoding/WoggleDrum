// Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Force-included (never #included) when compiling the Mutable Instruments sources and their glue, so the
// vendored code in ThirdParty/eurorack builds on desktop compilers without a single edit:
//  - the firmware is built with TEST defined, its desktop/simulation mode (no STM32 headers, portable DSP);
//  - plaits/user_data.h's TEST mock uses printf without including <cstdio>;
//  - MSVC doesn't know GCC's __attribute__ (used for always_inline hints in stmlib), nor M_PI by default.
#pragma once
#if defined(_MSC_VER) && ! defined(__clang__)
 #ifndef _USE_MATH_DEFINES
  #define _USE_MATH_DEFINES
 #endif
 #define __attribute__(x)
#endif
#include <cstdio>
#include <cstdint>
#include <cmath>
