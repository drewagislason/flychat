/*!************************************************************************************************
  @file FFlyTestAssert.c

  @brief FFltyTestAssert is a common assert for the test framework

  @ingroup  ffly_test
*///***********************************************************************************************
#include <stdio.h>
#include <stdlib.h>
#include "Fly.h"

/*!------------------------------------------------------------------------------------------------
  An Assert or Error has occurred. Display it to logfile if open and to screen and put keyboard
  back to normal and exit.

  @param    szExpr    expression that was false
  @param    szFile    code file   
  @param    szFunc    function name
  @param    line      line in code file   
  @return   none
*///-----------------------------------------------------------------------------------------------
void FlyError(const char *szExpr, const char *szFile, const char *szFunc, unsigned line)
{
  printf("Assert: (%s), file: %s, func: %s(), line: %u\n", szExpr, szFile, szFunc, line);
  exit(1);
}
