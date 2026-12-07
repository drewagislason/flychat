/*!************************************************************************************************
  @file FlyTime.c

  @brief  A simplified time interface

  @copyright Copyright 2022 Drew Gislason
  @ingroup  fly_utils
*///***********************************************************************************************
#include <time.h>
#include <sys/time.h>
#include "FlyTime.h"

/*!-----------------------------------------------------------------------------------------------
  Wait a certain number of milliseconds

  @param    milliseconds
  @return   none
*///-----------------------------------------------------------------------------------------------
void FlySleepMs(long milliseconds)
{
   struct timespec req = {
       (int)(milliseconds / 1000),
       (milliseconds % 1000) * 1000000
   };

   nanosleep(&req , NULL);  
}

/*!-----------------------------------------------------------------------------------------------
  Wait a certain number of milliseconds

  @param    milliseconds
  @return   none
*///-----------------------------------------------------------------------------------------------
long  FlyTimeMsGet(void)
{
  struct timeval  tv;
  long            timeStamp;

  gettimeofday(&tv, NULL);
  timeStamp = 1000L * tv.tv_sec + (long)(tv.tv_usec / 1000);

  return timeStamp;
}

/*!-----------------------------------------------------------------------------------------------
  Determine time difference

  @param    timeMs   time returned by FlyTimeMsGet()
  @return   time difference. May be negative if timeMs is less than current time
*///-----------------------------------------------------------------------------------------------
long FlyTimeMsDiff(long timeMs)
{
  return FlyTimeMsGet() - timeMs;
}

/*!-----------------------------------------------------------------------------------------------
  Return time in 24 hour UTC string format: 23:59:59.999

  Note: returned string is a static, so copy if needed longer term or in a multi-threaded
  environment.

  @param    timeMs
  @return   ptr to asciiz string
*///-----------------------------------------------------------------------------------------------
const char * FlyTimeMsUtcStr(long timeMs)
{
  static char szTime[16];     // 23:59:59.999
  unsigned    milliseconds;
  unsigned    seconds;
  unsigned    minutes;
  unsigned    hours;

  milliseconds  = timeMs % 1000L;
  timeMs       /= 1000L;
  seconds       = timeMs % 60;
  timeMs       /= 60L;
  minutes       = timeMs % 60;
  timeMs       /= 60L;
  hours         = timeMs % 24;
  sprintf(szTime, "%02u:%02u:%02u.%03u", hours, minutes, seconds, milliseconds);

  return (const char *)szTime;
}
