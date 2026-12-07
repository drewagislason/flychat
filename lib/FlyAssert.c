/*!************************************************************************************************
  @file FFlyAssert.c

  @brief FFlyError by defaut prints the assert and exits.

  @defgroup  ffly_lib   FFly Library: a set of useful C tools for both embedded and dektop systems.

*///***********************************************************************************************
#include "FFly.h"
#include "FFlyAssert.h"

/*!------------------------------------------------------------------------------------------------
  Default assert print function.

  @param    szxExpr     assert expression or helpful message
  @param    szFile      string version of the file
  @param    szFunc      string function name
  @param    line        line number
  @return   1 (error code for failed)
*///-----------------------------------------------------------------------------------------------
int FFlyErrorPrint(const char *szExpr, const char *szFile, const char *szFunc, unsigned line)
{
  printf("FFlyAssert: (%s), file: %s, func: %s(), line: %u\n", szExpr, szFile, szFunc, line);
  return 1;
}

static pfnFFlyAssert_t m_pfnAssert = FFlyErrorPrint;

/*!------------------------------------------------------------------------------------------------
  Set the exit function when an assert happens. Doesn't allow assert to reoccur.

  @param    pfnAssert   pinter to assert function to use on exit instead of default
  @return   none
*///-----------------------------------------------------------------------------------------------
void FFlyAssertSetExit(pfnFFlyAssert_t pfnAssert)
{
  m_pfnAssert = pfnAssert;
}

/*!------------------------------------------------------------------------------------------------
  An Assert has occurred. Exit with error code. Prevents exit/shutdown functions from asserting
  more than once.

  @param    szxExpr     assert expression or helpful message
  @param    szFile      string version of the file
  @param    szFunc      string function name
  @param    line        line number
  @return   none
*///-----------------------------------------------------------------------------------------------
void FFlyError(const char *szExpr, const char *szFile, const char *szFunc, unsigned line)
{
  static int  m_fAssert = 0;
  int         err       = 1;

  if(!m_fAssert)
  {
    m_fAssert = 1;
    if(m_pfnAssert)
      err = m_pfnAssert(szExpr, szFile, szFunc, line);
    exit(err);
  }
}
