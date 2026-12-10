#pragma once
#ifndef HYDROGEN_INCLUDE_HEADER
#define HYDROGEN_INCLUDE_HEADER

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
//#define HYDROGEN_NO_SUBPIXEL_RENDERING 1


#define HY_HAS_GLOBAL_TF_SCALE 1

//#define HYDROGEN_NO_YEILD 1

#ifdef _WIN32
#   ifndef _CRT_SECURE_NO_WARNINGS
#       define _CRT_SECURE_NO_WARNINGS
#   endif
#endif


#if _DEBUG || DEBUG
#   ifndef HY_DEBUG
#       define HY_DEBUG 1
#   endif
#endif


#define DYNAMIC_OBJECT_NAME 1


#ifndef HY_DEBUG
#       define USE_MEMORY_POOL 1
#       define OBJECT_POOL_ALLOCATOR 1
#endif

#if HY_DEBUG
#   define HYDROGEN_DEBUG_TRACE_LEAKS 1
#   define HYDROGEN_DEBUG_T2P 1
#   define HYDROGEN_DEBUG_SAFECAST 1
#endif

#   define HYDROGEN_TRACE_VIDEO_STATS 1

#define HYDROGEN_ASSERT2LOG 1


namespace hydrogen { namespace logs { void error(const char* format, ...); } }
namespace ox = hydrogen;

#define HY_LOG_ERROR(x)     if (!(x)) {hydrogen::logs::error("Assert! %s in %s:%d", #x, __FILE__, __LINE__);}


//assert without logs::error
#if !HY_DEBUG
#   define HY_ASSERT_NL(x)
#else
#   define HY_ASSERT_NL(x) {assert(x);}
#endif


#if HYDROGEN_ASSERT2LOG
#   define HY_ASSERT(x) {HY_LOG_ERROR(x); HY_ASSERT_NL(x);}
#else
#   define HY_ASSERT(x) {HY_ASSERT_NL(x);}
#endif

#define HYDROGEN_HAS_RESTORE

#define HYDROGEN_RENDERER 6

#define HYDROGEN_VERSION 11

#ifdef __GNUC__
#   define HYDROGEN_DEPRECATED __attribute__((deprecated))
#elif defined(_MSC_VER)
#   define HYDROGEN_DEPRECATED __declspec(deprecated)
#else
#   pragma message("WARNING: You need to implement DEPRECATED for this compiler")
#   define HYDROGEN_DEPRECATED
#endif


typedef unsigned long long uint64;
typedef signed long long int64;

#define INHERITED(CLASS) private: typedef CLASS inherited



#include "hydrogen-forwards.h"
#endif
