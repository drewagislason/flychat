/*!************************************************************************************************
  @file FLyTestTime.c

  @brief  Unit test for time functions
  @copyright 2022 Drew Gislason
  @ingroup test
*///***********************************************************************************************
#include "FlyTest.h"
#include "FlyTime.h"

/*!------------------------------------------------------------------------------------------------
  Test waiting milliseconds
*///-----------------------------------------------------------------------------------------------
void FlyTestTimeWaitMs(void)
{
  long      aWait[] = { 5*1000L, 1*1000L, 500L, 1L };
  unsigned  i;

  FlyTestBegin();

  for(i = 0; i < NumElements(aWait); ++i)
  {
    printf("Sleeping %ld milliseconds...\n", aWait[i]);
    FlySleepMs(aWait[i]);
    if(!FlyTestGetYesNo("Did it wait properly?"))
    {
      FlyLogPrintf("Failed on wait %ld\n", aWait[i]);
      FlyTestFailed();
    }
  }

  FlyTestEnd();
}

/*!------------------------------------------------------------------------------------------------
  Test waiting milliseconds
*///-----------------------------------------------------------------------------------------------
void FlyTestTimeGetMs(void)
{
  long      aWait[] = { 3*1000L, 1*1000L, 500L, 1L };
  unsigned  i;
  long      timeMsOrg;
  long      timeMs;
  long      timeDiffMs;

  FlyTestBegin();

  timeMsOrg = FlyTimeMsGet();
  FlyTestPrintf("Current UTC time %s\n", FlyTimeMsUtcStr(timeMsOrg));

  for(i = 0; i < NumElements(aWait); ++i)
  {

    printf("Sleeping %ld milliseconds...\n", aWait[i]);
    timeMs = FlyTimeMsGet();
    FlySleepMs(aWait[i]);
    timeDiffMs = FlyTimeMsDiff(timeMs);
    printf("Slept %ld milliseconds...\n", timeDiffMs);
    if(timeDiffMs < aWait[i])
    {
      FlyLogPrintf("Failed to sleep %ld, got %ld\n", aWait[i], timeDiffMs);
      FlyTestFailed();
    }
  }

  timeMs = FlyTimeMsGet();
  timeDiffMs = FlyTimeMsDiff(timeMsOrg);
  FlyTestPrintf("Current UTC time at end of test %ld, %s\n", timeMs, FlyTimeMsUtcStr(timeMs));

  FlyTestPrintf("Diff for entire test: %ld\n", timeDiffMs);
  if(timeDiffMs > 5000L)
      FlyTestFailed();    

  FlyTestEnd();
}

int main(int argc, char *argv[])
{
  const sTestCase_t   aTestCases[] =
  { 
    { "FlyTestTimeWaitMs",  FlyTestTimeWaitMs, TC_USER_INPUT },
    { "FlyTestTimeGetMs",   FlyTestTimeGetMs }
  };
  hTestSuite_t        hSuite;
  int                 ret;

  FlyTestInit(argc, argv);
  hSuite = FlyTestNew("TestTimeSuite", NumElements(aTestCases), aTestCases);
  FlyTestRun(hSuite);
  ret = FlyTestSummary(hSuite);
  FlyTestFree(hSuite);

  return ret;
}

