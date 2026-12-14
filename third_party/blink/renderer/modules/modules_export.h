// Copyright 2015 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This header defines macros to export component's symbols.
// See "platform/PlatformExport.h" for details.

#ifndef THIRD_PARTY_BLINK_RENDERER_MODULES_MODULES_EXPORT_H_
#define THIRD_PARTY_BLINK_RENDERER_MODULES_MODULES_EXPORT_H_

#include "build/build_config.h"

//
// BLINK_MODULES_IMPLEMENTATION
//
#if !defined(BLINK_MODULES_IMPLEMENTATION)
#define BLINK_MODULES_IMPLEMENTATION 0
#endif

//
// MODULES_EXPORT
//
#if !defined(COMPONENT_BUILD)
#define MODULES_EXPORT  // No need of export
#else

#if defined(COMPILER_MSVC) || defined(__MINGW32__)
#if BLINK_MODULES_IMPLEMENTATION
#define MODULES_EXPORT __declspec(dllexport)
#else
#define MODULES_EXPORT __declspec(dllimport)
#endif
#endif  // defined(COMPILER_MSVC) || defined(__MINGW32__)

#if defined(COMPILER_GCC) && !defined(__MINGW32__)
#define MODULES_EXPORT __attribute__((visibility("default")))
#endif  // defined(COMPILER_GCC) && !defined(__MINGW32__)

#endif  // !defined(COMPONENT_BUILD)

//
// MODULES_EXTERN_TEMPLATE_EXPORT
// MODULES_TEMPLATE_EXPORT
//
#if BLINK_MODULES_IMPLEMENTATION

#if defined(COMPILER_MSVC)
#define MODULES_EXTERN_TEMPLATE_EXPORT
#define MODULES_TEMPLATE_EXPORT MODULES_EXPORT
#elif defined(__MINGW32__)
// clang (GNU driver) ignores dllexport on an explicit instantiation definition
// when the specialization was already declared via `extern template` without
// the attribute, so put the attribute on the extern template declaration.
#define MODULES_EXTERN_TEMPLATE_EXPORT MODULES_EXPORT
#define MODULES_TEMPLATE_EXPORT MODULES_EXPORT
#elif defined(COMPILER_GCC)
#define MODULES_EXTERN_TEMPLATE_EXPORT MODULES_EXPORT
#define MODULES_TEMPLATE_EXPORT
#endif

#else  // BLINK_MODULES_IMPLEMENTATION

#define MODULES_EXTERN_TEMPLATE_EXPORT MODULES_EXPORT
#define MODULES_TEMPLATE_EXPORT

#endif  // BLINK_MODULES_IMPLEMENTATION

#endif  // THIRD_PARTY_BLINK_RENDERER_MODULES_MODULES_EXPORT_H_
