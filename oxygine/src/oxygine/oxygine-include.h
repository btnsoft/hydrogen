#pragma once
#ifndef OXYGINE_INCLUDE_HEADER
#define OXYGINE_INCLUDE_HEADER

#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>


#if __APPLE__
#include <TargetConditionals.h>
#endif



//Round everything to whole pixels during rendering.
// Helps to avoid artifacts in pixel art games
// when using textures with linearFilter="false"
// and fractional sprite coordinates or sprite scaling.
// Introduces some CPU overhead.
//#define OXYGINE_NO_SUBPIXEL_RENDERING 1


#define OX_HAS_GLOBAL_TF_SCALE 1

//#define OXYGINE_NO_YEILD 1

#ifdef _WIN32
#   ifndef _CRT_SECURE_NO_WARNINGS
#       define _CRT_SECURE_NO_WARNINGS
#   endif
#endif


#if _DEBUG || DEBUG
#   ifndef OX_DEBUG
#       define OX_DEBUG 1
#   endif
#endif


#define DYNAMIC_OBJECT_NAME 1


#ifndef OX_DEBUG
#       define USE_MEMORY_POOL 1
#       define OBJECT_POOL_ALLOCATOR 1
#endif

#if OX_DEBUG
#   define OXYGINE_DEBUG_TRACE_LEAKS 1
#   define OXYGINE_DEBUG_T2P 1
#   define OXYGINE_DEBUG_SAFECAST 1
#endif

#   define OXYGINE_TRACE_VIDEO_STATS 1

#define OXYGINE_ASSERT2LOG 1


namespace oxygine { namespace logs { void error(const char* format, ...); } }
namespace ox = oxygine;

#define OX_LOG_ERROR(x)     if (!(x)) {oxygine::logs::error("Assert! %s in %s:%d", #x, __FILE__, __LINE__);}


//assert without logs::error
#if !OX_DEBUG
#   define OX_ASSERT_NL(x)
#else
#   define OX_ASSERT_NL(x) {assert(x);}
#endif


#if OXYGINE_ASSERT2LOG
#   define OX_ASSERT(x) {OX_LOG_ERROR(x); OX_ASSERT_NL(x);}
#else
#   define OX_ASSERT(x) {OX_ASSERT_NL(x);}
#endif

#define OXYGINE_HAS_RESTORE

#define OXYGINE_RENDERER 6

#define OXYGINE_VERSION 11

#ifdef __GNUC__
#   define OXYGINE_DEPRECATED __attribute__((deprecated))
#elif defined(_MSC_VER)
#   define OXYGINE_DEPRECATED __declspec(deprecated)
#else
#   pragma message("WARNING: You need to implement DEPRECATED for this compiler")
#   define OXYGINE_DEPRECATED
#endif


typedef unsigned long long uint64;
typedef signed long long int64;

#define INHERITED(CLASS) private: typedef CLASS inherited



#include "oxygine-forwards.h"
#endif
