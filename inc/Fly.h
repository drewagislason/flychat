/*!************************************************************************************************
  @file Fly.h

  @brief  Included in all Firefly project files.

  Copyright 2021 Drew Gislason
*///***********************************************************************************************
#ifndef FLY_H
#define FLY_H

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

// not defined in older compilers
#ifndef __STDC_VERSION__
  #ifdef __cplusplus
    #define __STDC_VERSION__ __cplusplus
  #else
    #define __STDC_VERSION__ 198901L
  #endif
#endif

// determine platform
#define FLY_WINDOWS   0
#define FLY_MACOS     1
#define FLY_LINUX     2
#ifdef _WIN32
  #define FLY_PLATFORM    FLY_WINDOWS
  #define FLY_OS   "Windows"
#else
  #ifdef __APPLE__
    #define FLY_PLATFORM  FLY_MACOS
    #define FLY_OS   "macOs"
  #else
    #define FLY_PLATFORM  FLY_LINUX
    #define FLY_OS   "Linux"
  #endif
#endif

// common includes
#include <stdio.h>        // for printf(), etc..
#include <stdint.h>       // for uint32_t, uint8_t, etc..
#include <limits.h>       // for LONG_MAX, etc...
#include <stdlib.h>       // for malloc(), etc..
#include <string.h>       // for memcpy(), etc..
#include "FlyCfg.h"      // for configuring source
#include "FlyErr.h"      // for standard error codes
#include "FlyAssert.h"   // for flexible assert

#define FLY_VER        "FFly v1.0.0"
#define FLY_VERNUM     10000

// turn debugging on by default
#define FLY_DEBUG_MIN   1
#define FLY_DEBUG_MORE  2
#ifndef FLY_DEBUG
 #define FLY_DEBUG      0
#endif

// boolean
typedef unsigned bool_t;
#define TRUE  1
#define FALSE 0

// number of elements in an array of any kind
#define NumElements(a) (sizeof(a)/sizeof((a)[0]))

#ifdef __cplusplus
  }
#endif

#endif // FLY_H
