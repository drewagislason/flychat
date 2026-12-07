/*!************************************************************************************************
  @file FlyTime.h

  @brief A simplified time interface

*///***********************************************************************************************
#ifndef FLY_TIME_H
#define FLY_TIME_H

#include "Fly.h"

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  #define EXTERN_C extern "C" {
#endif

void          FlySleepMs        (long milliseconds);
long          FlyTimeMsGet      (void);
long          FlyTimeMsDiff     (long timeMs);
const char *  FlyTimeMsUtcStr   (long timeMs);

#ifdef __cplusplus
  }
#endif

#endif // FLY_TIME_H
