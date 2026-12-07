/*!************************************************************************************************
  FlyTest.c

  @brief  Test Framework

  Copyright 2022 Drew Gislason

  @defgroup ffly_test test framework and test cases

  The test framework has the following features

  Usage = TestSuite [test_suite_args] [-a] [-f filter] [-m] [-v]

*///***********************************************************************************************
#include <time.h>
#include <stdarg.h>
#include <ctype.h>
#include "FlyTest.h"
#include "FlyUtilStr.h"
#include "FlyUtilFile.h"

typedef enum
{
  RESULT_SKIPPED = 0,
  RESULT_PASSED,
  RESULT_FAILED
} testResult_t;

typedef struct
{
  const char         *szSuiteName;
  unsigned            numCases;
  unsigned            curCase;
  const sTestCase_t  *pTestCases;
  testResult_t       *aResult;
  unsigned            passCount;
  unsigned            failCount;
  unsigned            skipCount;
  bool_t              fStopped;
} sTestSuite_t;

static void               T_Color  (unsigned iColor);
static void               T_Line   (void);
static const sTestCase_t *T_Case   (void);

static sTestSuite_t  *m_pSuite;
static unsigned       m_verbose;          // -v[#]
static bool_t         m_fAutomatedOnly;   // -a
static bool_t         m_fMachineReadable; // -m
static bool_t         m_fList; // -m
static const char    *m_szFilter;         // -f filter
const char            m_szColumn[]  = "%-40s";

// for machine readable parsing
const char m_szMTestStart[]    = "$TEST_START";
const char m_szMTestPassed[]   = "$PASSED";
const char m_szMTestFailed[]   = "$FAILED";
const char m_szMTestSkipped[]  = "$SKIPPED";
const char m_szRetCodeFile[]   = "tmp_retcode.txt";

/*---------------------------------------------------------------------------
  Process command-line and Display header info into log file
---------------------------------------------------------------------------*/
void FlyTestInit(int argc, char *argv[])
{
  const char szBanner[] =
  {
    "\n\n"
    "=======  -----  -----   ---  -----  =======\n"
    "_______    |    |__    /       |    _______\n"
    "           |    |      ----    |\n"
    "=======    |    |____  ___/    |    =======\n"
    "\n\n"
  };
  const char szHelp[] = "\nUsage = %s [test_suite_args] [-l] [-a] [-f filter] [-m] [-v[#]]\n\n";
  int       i;
  char     *psz;
  bool_t    fGotIt;

  m_pSuite            = NULL;
  m_verbose           = 0;
  m_fAutomatedOnly    = FALSE;
  m_szFilter          = NULL;
  m_fMachineReadable  = FALSE;
  m_fList             = FALSE;
  for(i = 1; i < argc; ++i)
  {
    if(strcmp(argv[1], "--help") == 0)
    {
      printf(szHelp, argv[0]);
      exit(1);
    }
    else if(strcmp(argv[i], "-l") == 0)
      m_fList = TRUE;
    else if(strcmp(argv[i], "-a") == 0)
      m_fAutomatedOnly = TRUE;
    else if((strcmp(argv[i], "-f") == 0) && (i + 1 < argc))
    {
      m_szFilter = argv[i + 1];
      ++i;
    }
    else if(strcmp(argv[i], "-m") == 0)
      m_fMachineReadable = TRUE;
    else if(strncmp(argv[i], "-v", 2) == 0)
    {
      m_verbose = 1;
      if(isdigit(argv[i][2]))
        m_verbose = atoi(&argv[i][2]);
    }
  }

  // banner shows C compiler info, SHA, etc...
  // if -m, then don't print banner, as it's part of a bigger suite
  if(!m_fMachineReadable)
  {
    // display banner and basic info
    FlyLogPrintf("%sc version %lu, datetime of test run: %s\nargc %d argv { ", szBanner, __STDC_VERSION__,
                 FlyStrDateTimeCur(), argc);
    for(i=0; i<argc; ++i)
      FlyLogPrintf("%s ",argv[i]);
    FlyLogPrintf("}\n");

    // display Git SHA version
    fGotIt = FALSE;
    FlyLogPrintf("\nSHA of project: ");
    if(system("git log -n 1 >tmp_test.txt") == 0)
    {
      psz = FlyFileRead("tmp_test.txt");
      if(psz)
      {
        fGotIt = TRUE;
        FlyLogPrintf("%s\n", psz);
        free(psz);
      }
    }
    if(!fGotIt)
      FlyLogPrintf("SHA not found! Perhaps Git not installed?\n");

    // display gcc version
    fGotIt = FALSE;
    FlyLogPrintf("\nC Version Info: ");
    if(system("gcc --version >tmp_test.txt 2>tmp_test.txt") == 0)
    {
      psz = FlyFileRead("tmp_test.txt");
      if(psz)
      {
        fGotIt = TRUE;
        FlyLogPrintf("%s\n\n", psz);
        free(psz);
      }
    }
    if(!fGotIt)
      FlyLogPrintf("C Version not found! Perhaps gcc not installed?\n\n");
    remove("tmp_test.txt");

    FlyTestPrintf("Options: automated %u, verbose %u, machine %u, filter: %s\n", m_fAutomatedOnly,
      m_verbose, m_fMachineReadable, m_szFilter ? m_szFilter : "(none)");

    FlyLogPrintf("%s\n\n", m_szMTestStart);
  }
}

/*!------------------------------------------------------------------------------------------------
  Create a test suite from test cases

  @param    szSuiteName     ptr to persistent string
  @param    numCases        number of test cases
  @param    pTestCases      pointer to peristent array of test cases

  @returns  length of printed string
*///-----------------------------------------------------------------------------------------------
hTestSuite_t FlyTestNew(const char *szSuiteName, unsigned numCases, const sTestCase_t *pTestCases)
{
  sTestSuite_t   *pSuite;
  unsigned        i;

  pSuite = malloc(sizeof(sTestSuite_t));
  if(pSuite)
  {
    memset(pSuite, 0, sizeof(sTestSuite_t));
    pSuite->szSuiteName = szSuiteName;
    pSuite->numCases    = numCases;
    pSuite->pTestCases  = pTestCases;
    if(numCases)
      pSuite->aResult = malloc(numCases * sizeof(testResult_t));

    if(m_fList)
    {
      printf("%s:\n", szSuiteName);
      for(i = 0; i < numCases; ++i)
        printf("  %s\n", pTestCases[i].szName);
      exit(1);
    }
  }

  return (hTestSuite_t)pSuite;
}

/*!------------------------------------------------------------------------------------------------
  Free the test suite

  @param    hSuite          handle to test suite
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyTestFree(hTestSuite_t hSuite)
{
  if(hSuite)
  {
    if(hSuite == m_pSuite)
      m_pSuite = NULL;
    free(hSuite);
  }
}

/*!------------------------------------------------------------------------------------------------
  Free the test suite

  @param    hSuite          handle to test suite
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyTestRun(hTestSuite_t hSuite)
{
  sTestSuite_t   *pSuite = hSuite;
  bool_t          fSkipped;

  FlyAssert(hSuite);

  FlyLogPrintf("TEST SUITE: %s\n", pSuite->szSuiteName);
  m_pSuite              = pSuite;
  pSuite->passCount     = 0;
  pSuite->failCount     = 0;
  pSuite->skipCount     = 0;
  pSuite->fStopped      = FALSE;
  for(pSuite->curCase = 0; pSuite->curCase < pSuite->numCases; ++pSuite->curCase)
  {
    fSkipped = FALSE;
    if(m_szFilter && (strstr(T_Case()->szName, m_szFilter) == 0))
      fSkipped  = TRUE;
    if(m_fAutomatedOnly && (T_Case()->opts & TC_USER_INPUT))
      fSkipped  = TRUE;

    // run the case (or indicated skipped)
    if(fSkipped)
    {
      T_Begin();
      T_Skipped();
    }
    else if(T_Case()->pfnTestCase)
      (T_Case()->pfnTestCase)();

    if(pSuite->fStopped)
      break;
  }

  // no longer in test suite
  m_pSuite = NULL;
}

/*!------------------------------------------------------------------------------------------------
  Stop the test run. Used by test cases that know continuing would be bad

  @param    hSuite    valid test suite
  @returns  TRUE if verbose, FALSE if not
*///-----------------------------------------------------------------------------------------------
void FlyTestStop(hTestSuite_t hSuite)
{
  sTestSuite_t   *pSuite = hSuite;
  pSuite->fStopped = TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Summarize the test in both log and on-screen. Assumes any full-screen stuff is done.

  @param    hSuite    valid test suite
  @returns  0 if all tests passed, 1 if any tests failed, 2 if all tests skipped
*///-----------------------------------------------------------------------------------------------
int FlyTestSummary(hTestSuite_t hSuite)
{
  sTestSuite_t   *pSuite = hSuite;
  int             ret;
  char            szRetCode[6];
  FILE           *fp;

  m_pSuite = pSuite;

  T_Color(TESTATTR_NORMAL);
  printf("\nSUITE SUMMARY: %s -- opts: %s%sfilter %s\n", pSuite->szSuiteName, m_verbose ? "verbose " : "",
    m_fAutomatedOnly ? "automated only " : "", m_szFilter ? m_szFilter : "(none)");
  FlyLogPrintf("\nSUITE SUMMARY: %s -- opts: %s%sfilter %s\n", pSuite->szSuiteName, m_verbose ? "verbose " : "",
    m_fAutomatedOnly ? "automated only " : "", m_szFilter ? m_szFilter : "(none)");
  T_Line();

  // summarize to screen
  T_Color(TESTATTR_PASSED);
  printf(m_szColumn, "Passed");
  printf("%u\n",pSuite->passCount);
  T_Color(TESTATTR_FAILED);
  printf(m_szColumn, "Failed");
  printf("%u\n", pSuite->failCount);
  T_Color(TESTATTR_SKIPPED);
  printf(m_szColumn, "Skipped");
  printf("%u\n", pSuite->skipCount);
  T_Color(TESTATTR_NORMAL);

  // summarize to log
  FlyLogPrintf(m_szColumn, "Passed");
  FlyLogPrintf("%u\n", pSuite->passCount);
  FlyLogPrintf(m_szColumn, "Failed");
  FlyLogPrintf("%u\n", pSuite->failCount);
  FlyLogPrintf(m_szColumn, "Skipped");
  FlyLogPrintf("%u\n", pSuite->skipCount);

  T_Line();

  // return 0=pass, 1=fail, 2=skipped
  // if any failures, that takes precedence
  // if some skipped and some passed, that is still a pass
  // if all skipped, then skipped
  if(pSuite->failCount > 0)
    ret = TEST_EXIT_FAIL;
  else if(pSuite->passCount == 0 && pSuite->skipCount > 0)
    ret = TEST_EXIT_SKIP;
  else
    ret = TEST_EXIT_PASS;

  // for FlyTestAll, to pass return this code, as system() does not
  remove(m_szRetCodeFile);
  if(m_fMachineReadable)
  {
    fp = fopen(m_szRetCodeFile, "w");
    if(fp)
    {
      sprintf(szRetCode, "%d\n", ret);
      fwrite(szRetCode, 1, strlen(szRetCode), fp);
      fclose(fp);
    }
  }

  return ret;
}

/*!------------------------------------------------------------------------------------------------
  Small banner for log, shows test case name and result

  @returns  TRUE if verbose, FALSE if not
*///-----------------------------------------------------------------------------------------------
void T_End(unsigned attr, const char *szResult)
{
  static const char     m_szEndLine[] = "----- %s(%s) -----\n";

  // Passed, Failed, Skipped
  if(!(T_Case()->opts & TC_SCREEN))
  {
    T_Color(attr);
    printf("%s\n", szResult);
  }

  if(strcmp(szResult, "Passed") == 0)
    szResult = m_szMTestPassed;
  if(strcmp(szResult, "Skipped") == 0)
    szResult = m_szMTestSkipped;

  FlyLogPrintf(m_szEndLine, T_Case()->szName, szResult);
}

/*-------------------------------------------------------------------------------------------------
  Internal function to indicate failed with small end banner
-------------------------------------------------------------------------------------------------*/
void T_Failed(const char *szExpr, const char *szFile, unsigned line)
{
  static const char     m_szEndLine[] = "----- %s(%s) -----\n";

  ++m_pSuite->failCount;
  m_pSuite->aResult[m_pSuite->curCase] = RESULT_FAILED;
  FlyLogPrintf("%s:%u:1: failed %s: %s\n", szFile, line, T_Case()->szName, szExpr);

  // display to screen in color
  if(!(T_Case()->opts & TC_SCREEN))
  {
    T_Color(TESTATTR_FAILED);
    printf("%s, File: %s, line %u\n", "Failed", szFile, line);
  }

  FlyLogPrintf(m_szEndLine, T_Case()->szName, m_szMTestFailed);
}

/*-------------------------------------------------------------------------------------------------
  Internal function to indicate skipped with small end banner
-------------------------------------------------------------------------------------------------*/
void T_Skipped(void)
{
  ++m_pSuite->skipCount;
  m_pSuite->aResult[m_pSuite->curCase] = RESULT_SKIPPED;
  T_End(TESTATTR_SKIPPED, "Skipped");
}

/*-------------------------------------------------------------------------------------------------
  Internal function to indicate passed with small end banner
-------------------------------------------------------------------------------------------------*/
void T_Passed(void)
{
  ++m_pSuite->passCount;
  m_pSuite->aResult[m_pSuite->curCase] = RESULT_PASSED;
  T_End(TESTATTR_PASSED, "Passed");
}

/*!------------------------------------------------------------------------------------------------
  Indicates the name of the test with small banner

  @returns  TRUE if verbose, FALSE if not
*///-----------------------------------------------------------------------------------------------
void T_Begin(void)
{
  // to screen
  if(!(T_Case()->opts & TC_SCREEN))
  {
    T_Color(TESTATTR_NORMAL);
    printf(m_szColumn, T_Case()->szName);
  }

  // log to debug.log
  FlyLogPrintf("----- %s -----\n", T_Case()->szName);
}

/*!------------------------------------------------------------------------------------------------
  Print to screen and the log. Doesn't print to screen if TC_SCREEN flag is set for this test

  @param    szFormat    constant format string
  @param    ...         optional variable number of parameters
  @returns  length of printed string
*///-----------------------------------------------------------------------------------------------
int FlyTestPrintf(const char *szFormat, ...)
{
  char        szLine[1024];
  va_list     arglist;
  int         len;

  // print, and clear to end of line
  va_start(arglist, szFormat);
  len = vsnprintf(szLine, sizeof(szLine) - 1, szFormat, arglist);
  va_end(arglist);

  FlyLogPrintf("%s", szLine);
  if((m_pSuite == NULL) || !(T_Case()->opts & TC_SCREEN))
    printf("%s", szLine);

  return len;
}

/*!------------------------------------------------------------------------------------------------
  Dump to screen and log

  @param    pData   data to dump
  @param    len     length of data
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyTestDump(const void *pData, unsigned len)
{
  char            szLine[FLY_CHAR_DUMP_LINE_LEN];
  unsigned        thisLen;
  long            addr = 0;
  const uint8_t  *p = pData;

  while(len > 0)
  {
    if(len > FLY_CHAR_DUMP_COLS)
      thisLen = FLY_CHAR_DUMP_COLS;
    else
      thisLen = len;
    FlyCharDumpLine(szLine, addr, p, thisLen);
    FlyTestPrintf("%s\n", szLine);
    p    += thisLen;
    len  -= thisLen;
    addr += thisLen;
  }
}

/*!------------------------------------------------------------------------------------------------
  Run tests in automated mode only?

  @returns  TRUE if automated tests only, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyTestAutomated(void)
{
  return m_fAutomatedOnly;
}

/*!------------------------------------------------------------------------------------------------
  What level is verbose on for this test case?

  @returns  verbose level (0-n)
*///-----------------------------------------------------------------------------------------------
unsigned FlyTestVerbose(void)
{
  unsigned    verboseLevel = m_verbose;

  if(m_pSuite && (T_Case()->opts & TC_VERBOSE))
    ++verboseLevel;

  return verboseLevel;
}

/*!------------------------------------------------------------------------------------------------
  Turn verbose on or off

  @param    verboseLevel
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyTestVerboseSet(unsigned verboseLevel)
{
  m_verbose = verboseLevel;
}

/*-------------------------------------------------------------------------------------------------
  Gets keyboard input using getchar() with 'p' for pass, 'f' for fail, Returns TRUE if passed,
  FALSE if not.

  @returns  TRUE if passed, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyTestPassFail(void)
{
  bool_t    fPassed = TRUE;
  char      sz[5];

  printf("Press <enter> for pass, 'f'<enter> for fail: ");
  *sz = '\0';
  fgets(sz, sizeof(sz)-1, stdin);
  if(*sz == 'f' || *sz == 'F')
    fPassed = FALSE;

  return fPassed;
}

/*!------------------------------------------------------------------------------------------------
  Get command-line arguments (argv and argc). 

  @param      pArgc   pointer to recieve argc
  @returns    argv (return char**), and argc (parm int *pArgc)
*///-----------------------------------------------------------------------------------------------
unsigned FlyTestRandRange(unsigned low, unsigned high)
{
  static bool_t fInit = TRUE;

  if(fInit)
  {
    srand(time(0));
    fInit = FALSE;
  }
  return low + (unsigned)(random()%(high-low));
}

/*---------------------------------------------------------------------------
  Print a line
---------------------------------------------------------------------------*/
static void T_Line(void)
{
  char      szBuffer[51];

  memset(szBuffer, '-', sizeof(szBuffer));
  szBuffer[sizeof(szBuffer)-1] = '\0';

  printf("%s\n", szBuffer);
  FlyLogPrintf("%s\n", szBuffer);
}

/*---------------------------------------------------------------------------
  Set the color
---------------------------------------------------------------------------*/
static void T_Color(unsigned color)
{
  AnsiSetAttr((fflyAttr_t)color);
}

/*-------------------------------------------------------------------------------------------------
  Internal function: returns ptr to current suite suite case
-------------------------------------------------------------------------------------------------*/
static const sTestCase_t * T_Case(void)
{
  const sTestCase_t *pTestCase = NULL;

  FlyAssert(m_pSuite);
  pTestCase = &m_pSuite->pTestCases[m_pSuite->curCase];

  return pTestCase;
}


/*--------------------------------------------------------------------------------------------------
  Return count of substring needles found in large string haystack

  pszHaystack   large string to search
  pszNeedle     substring to count within haystack
  returns       count of needles in haystack (0-n)
--------------------------------------------------------------------------------------------------*/
unsigned Nt2Count(const char *pszHaystack, const char *pszNeedle)
{
  const char   *psz;
  unsigned      count = 0;

  psz = pszHaystack;
  while(psz)
  {
    psz = strstr(psz, pszNeedle);
    if(psz)
    {
      ++count;
      psz += strlen(pszNeedle);
    }
  }

  return count;
}

/*!------------------------------------------------------------------------------------------------
  Get one of multiple choice from console user and return index into the choices (0-n).
  Repeats prommpt if user gives invalid anser. Enter = choice index 0

  @param      szPrompt    prompt to display
  @param      szChoices   choices to display
  @returns    index into choices 0-n. Enter = choice index 0
-------------------------------------------------------------------------------------------------*/
unsigned FlyTestGetAnswer(const char *szPrompt, const char *szChoices)
{
  char        sz[64];
  unsigned    i;
  unsigned    numChoices = strlen(szChoices);
  unsigned    ret = 0;
  bool_t      fFound;
  char       *szSep;

  while(numChoices)
  {
    // print prompt and choices
    printf("\n%s (", szPrompt);
    szSep = "";
    for(i = 0; i  < numChoices; ++i)
    {
      printf("%s%c", szSep, szChoices[i]);
      szSep = "/";
    }
    printf(") ");
    fflush(stdout);

    memset(sz, '\0', sizeof(sz));
    fgets(sz, sizeof(sz)-1, stdin);

    // return only is choosing choice index 0
    if(*sz == '\0' || *sz == '\n' || *sz == '\r')
      break;

    else
    {
      fFound = FALSE;
      for(i = 0; i < numChoices; ++i)
      {
        if(toupper(*sz) == toupper(szChoices[i]))
        {
          ret = i;
          fFound = TRUE;
          break;
        }
      }
      if(fFound)
        break;
    }
  }

  return ret;
}

/*!------------------------------------------------------------------------------------------------
  Get yes/no choice with prompt

  @param      szPrompt    prompt to display
  @returns    TRUE or FALSE
-------------------------------------------------------------------------------------------------*/
bool_t FlyTestGetYesNo(const char *szPrompt)
{
  return (FlyTestGetAnswer(szPrompt, "yn") == 0) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Calculate totals from log file

  @param    pPassed    pointer to receive passed count
  @param    pFailed    pointer to receive failed count
  @param    pSkipped   pointer to receive skipped count
  @returns  TRUE if log file contains test results, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyTestCalcLogTotals(unsigned *pPassed, unsigned *pFailed, unsigned *pSkipped)
{
  const char       *pszFile;
  const char       *pszStart;
  const char       *psz;
  unsigned          passed  = 0;
  unsigned          failed  = 0;
  unsigned          skipped = 0;
  bool_t            fWorked = TRUE;

  // read the log file
  FlyLogFileClose();
  pszFile = FlyFileRead(FlyLogDefaultName());
  if(!pszFile)
    fWorked = FALSE;

  if(fWorked)
  {
    // find last test suite run (last $TEST_START)
    psz = pszFile;
    pszStart = NULL;
    while(psz)
    {
      psz = strstr(psz, m_szMTestStart);
      if(psz != NULL)
      {
        pszStart = psz;
        psz += strlen(m_szMTestStart);
      }
    }

    if(pszStart == NULL)
      fWorked = FALSE;
    else
    {
      passed  = Nt2Count(pszStart, m_szMTestPassed);
      failed  = Nt2Count(pszStart, m_szMTestFailed);
      skipped = Nt2Count(pszStart, m_szMTestSkipped);
    }

    free((void *)pszFile);
  }

  *pPassed  = passed;
  *pFailed  = failed;
  *pSkipped = skipped;
  return fWorked;
}
