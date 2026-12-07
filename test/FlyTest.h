/*!************************************************************************************************
  @file FltTest.h

  @brief  Test Harness Framework API

  Copyright 2022 Drew Gislason

  @defgroup ff=ly_test Test System API provides an easy framework for unit testing with logs.

  This framework provides the following features:

    * Common test framework for all unit tests
    * Stylized (parsable) logging system
    * Test Cases and Test Groups
    * Similar to Python Unit Test
    * Colorized or not
    * Test Summary Report

  Some general rules that make testing easier:

    * "TestNnn.c"     are unit test source code for subsystems
    * "test_nnn.*"    are unit test programs
    * "tmp_nnn.*"     are temporary files that can be deleted
    * "tcdata_nnn.*"  are input files to test cases

*///***********************************************************************************************
#ifndef FLY_TEST_H
#define FLY_TEST_H
#include "FlyAnsi.h"
#include "FlyLog.h"

#define TESTATTR_PASSED  FLYATTR_GREEN
#define TESTATTR_FAILED  FLYATTR_RED
#define TESTATTR_SKIPPED FLYATTR_YELLOW
#define TESTATTR_NORMAL  FLYATTR_RESET

#define TC_USER_INPUT    0x0001   // requires user input/examination
#define TC_LONG          0x0002   // takes a long time to run
#define TC_SCREEN        0x0004   // uses screen, so test framework must not (log only)
#define TC_VERBOSE       0x0008   // enables FlyTestPrintf()...

#define TEST_EXIT_PASS    0
#define TEST_EXIT_FAIL    1
#define TEST_EXIT_SKIP    2

typedef void * hTestSuite_t;
typedef void (*pfnTestCase_t)(void);

typedef struct
{
  const char     *szName;       // used for filtering
  pfnTestCase_t   pfnTestCase;  // order of test cases
  unsigned        opts;         // see TC_xxx
} sTestCase_t;

// INTERNAL: DO NOT USE
void T_Failed  (const char *szExpr, const char *szFile, unsigned line);
void T_Skipped (void);
void T_Passed  (void);
void T_Begin   (void);


// API
void          FlyTestInit           (int argc, char *argv[]);
hTestSuite_t  FlyTestNew            (const char *szSuiteName, unsigned numCases, const sTestCase_t *pTestCases);
void          FlyTestFree           (hTestSuite_t hSuite);
void          FlyTestRun            (hTestSuite_t hSuite);
int           FlyTestSummary        (hTestSuite_t hSuite);
void          FlyTestStop           (hTestSuite_t hSuite);
#define       FlyTestBegin()        bool_t fNt_fPassed = TRUE; T_Begin();
#define       FlyTestEnd()          TestEnd: if(fNt_fPassed) T_Passed();
#define       FlyTestFailed()       { T_Failed("", __FILE__,__LINE__); fNt_fPassed = FALSE; goto TestEnd; }
#define       FlyTestAssert(expr)   if(!(expr)) { T_Failed(#expr, __FILE__, __LINE__); fNt_fPassed = FALSE; goto TestEnd; }
#define       FlyTestSkipped()      { fNt_fPassed = FALSE; T_Skipped(); goto TestEnd; }
#define       FlyTestPassed()       { fNt_fPassed = TRUE; goto TestEnd; }
int           FlyTestPrintf         (const char *szFormat, ...);
void          FlyTestDump           (const void *pData, unsigned len);
unsigned      FlyTestVerbose        (void);
bool_t        FlyTestAutomated      (void);
void          FlyTestVerboseSet     (unsigned verboseLevel);
bool_t        FlyTestPassFail       (void);
unsigned      FlyTestRandRange      (unsigned low, unsigned high);
unsigned      FlyTestGetAnswer      (const char *szPrompt, const char *szChoices);
bool_t        FlyTestGetYesNo       (const char *szPrompt);
bool_t        FlyTestCalcLogTotals  (unsigned *pPassed, unsigned *pFailed, unsigned *pSkipped);

// for machine parsing of log file
extern const char m_szColumn[];
extern const char m_szMTestStart[];     // "$TEST_START"
extern const char m_szMTestPassed[];    // "$PASSED";
extern const char m_szMTestFailed[];    // "$FAILED";
extern const char m_szMTestSkipped[];   // "$SKIPPED";
extern const char m_szRetCodeFile[];    // "tmp_retcode.txt"

#endif // FLY_TEST_H
