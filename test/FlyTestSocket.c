/*!************************************************************************************************
  @file FlyTestSocket.c

  @brief  Test Cases for the socket subsystem

  Copyright 2022 Drew Gislason

  @ingroup    ned_test
*///***********************************************************************************************
#include <unistd.h>
#include "Fly.h"
#include "FlyLog.h"
#include "FlyTest.h"
#include "FlyUtilFile.h"
#include "FlyUtilStr.h"
#include "FlySocket.h"

#define DEFAULT_PORT  1212  // default server/client port

/*!------------------------------------------------------------------------------------------------
  Send a packet to a server. Get the response.

  @returns    TRUE if worked, FALSE if failed
-------------------------------------------------------------------------------------------------*/
bool_t TestSock(flySockType_t type, unsigned port)
{
  (void)type;
  (void)port;
#if 0
  const char          *aszPromptType[] = { "IPV4_UDP", "IPV4_TCP", "IPV6_UDP", "IPV6_TCP" };
  consst char         sz
  hFlySock_t          hSock = NULL;
  sFlySockNewParms_t  sParms;

  FlyTestBegin();

  FlyTestPrintf("\n%s\n", "Make sure you have a %s server running on port %u\n", aPromptType[type], port);
  
  if(FlyTestGetYesNo("Ready?"))
  {
    memset(&sParms, 0, sizeof(sParms));
    sParms.pszRemoteHost  = ;
    sParms.type           = type;
    sParms.fIsServer      = FALSE;
    sParms.port           = port;
    sParms.waitMs;
  int             maxBufSize;

    hSock = FlySockNew(sParms);


  void          FlySockFree         (hFlySock_t hSock, bool_t fFlush);
  bool_t        FlySockIsSock       (hFlySock_t hSock);
  }

  else
  {
    FlyTestFailed();
  }

  FlyTestEnd();
#endif
}

/*!------------------------------------------------------------------------------------------------
  Test FlyLogDump()

  @ingroup    ned_test
  @returns    none
-------------------------------------------------------------------------------------------------*/
void TcSockTcpIpv4(void)
{
  char szString[] = "Hello World is the classic phrase. How does this look in the dump world?\n";
  char szStringDbg[] = "Dbg: Hello World is the classic phrase. How does this look in the dump world?\n";

  FlyTestBegin();

  FlyLogHexDump(szString, sizeof(szString), 16, 2);
  if(!TestLogOk("in the log file, is dump 16 characters, indented by 2?"))
    FlyTestFailed();

  FlyLogHexDump(szString, sizeof(szString), 24, 4);
  if(!TestLogOk("is dump 24 characters, indented by 4?"))
    FlyTestFailed();

  FlyLogHexDump(szStringDbg, sizeof(szStringDbg), 8, 0);
  if(!TestLogOk("is Dbg: dump 8 characters, not indented?"))
    FlyTestFailed();

  FlyTestEnd();
}

/*!------------------------------------------------------------------------------------------------
  Test FlyLogPrintf()

  @ingroup    ned_test
  @returns    none
-------------------------------------------------------------------------------------------------*/
void TcLogPrintf(void)
{
  FlyTestBegin();

  if(FlyLogPrintf("Hello %d %s\n", 3, "Worlds") != 15)
    FlyTestFailed();

  if(!TestLogOk("Did it print Hello 3 Worlds?"))
    FlyTestFailed();

  FlyLogPrintf("Date/time: %s\n", FlyStrDateTimeCur());
  if(!TestLogOk("Did it print the current date/time?"))
    FlyTestFailed();

  FlyTestEnd();
}

/*!------------------------------------------------------------------------------------------------
  Test FlyLogPrintfEx()

  @ingroup    ned_test
  @returns    none
-------------------------------------------------------------------------------------------------*/
void TcLogPrintfEx(void)
{
  fflyLogMask_t  oldMask;
  fflyLogMask_t  newMask;
  #define TESTLOG_CMD     1
  #define TESTLOG_VIEW    2
  #define TESTLOG_WIN     4
  #define TESTLOG_EDITOR  0x8000
  #define TESTLOG_ALL     (TESTLOG_CMD | TESTLOG_VIEW | TESTLOG_WIN | TESTLOG_EDITOR)

  FlyTestBegin();

  oldMask = FlyLogMaskSet(TESTLOG_CMD | TESTLOG_VIEW);
  if(oldMask != 0)
    FlyTestFailed();
  if(FlyLogMaskGet() != (TESTLOG_CMD | TESTLOG_VIEW))
    FlyTestFailed();

  FlyLogPrintfEx(TESTLOG_CMD, "A: should print TESTLOG_CMD\n");
  FlyLogPrintfEx(TESTLOG_WIN, "B: should NOT print TESTLOG_WIN\n");
  FlyLogPrintfEx(TESTLOG_VIEW, "C: should print TESTLOG_VIEW\n");
  FlyLogPrintfEx(TESTLOG_EDITOR | TESTLOG_VIEW, "D: should print TESTLOG_EDITOR | TESTLOG_VIEW\n");
  FlyLogPrintfEx(TESTLOG_ALL, "E: should print %s\n", "TESTLOG_ALL");
  if(!TestLogOk("Did it print A,C,D,E but not B?"))
    FlyTestFailed();

  newMask = FlyLogMaskSet(oldMask);
  if(newMask != (TESTLOG_CMD | TESTLOG_VIEW))
    FlyTestFailed();

  FlyTestEnd();  
}

/*!------------------------------------------------------------------------------------------------
  Test TcSockUdpIPv4()

  @ingroup    ned_test
  @returns    none
-------------------------------------------------------------------------------------------------*/
void TcSockUdpIPv4(void)
{
  FlyTestBegin();
  FlyTestSkipped();
  FlyTestEnd();  
}

/*-------------------------------------------------------------------------------------------------
  Test each function

  test_socket [-a] [-f filter] [-m] [-v[#]

-------------------------------------------------------------------------------------------------*/
int main(int argc, char *argv[])
{
  const char szHelp[] = "[-a] [-f filter] [-m] [-v[#] -s[server] -p#\n"
    "\n"
    "-a           automated tests only\n"
    "-m           machine readable (part of larger suite)\n"
    "-f filter    only run tests that match filter. Case sensitive\n"
    "-v[#]        verbose level 0-n\n"
    "-s[server]   example: -s192.16.0.1, -s::1, -sgoogle.com, or just -s to make this a server\n"
    "-p#          port #, e.g. 4960\n"

  const sTestCase_t   aTestCases[] =
  { 
    { "TcSockUdpIPv4",  TcSockUdpIPv4,  TC_USER_INPUT },
    { "TcSockTcpIPv4",  TcSockTcpIPv4,  TC_USER_INPUT },
    { "TcSockUdpIPv6",  TcSockUdpIPv6,  TC_USER_INPUT },
    { "TcSockTcpIPv6",  TcSockTcpIPv6,  TC_USER_INPUT }
  };
  hTestSuite_t        hSuite;
  int                 ret;
  unsigned            i;

  // parse cmdline options
  for(i = 1; i < argc; ++i)
  {
    if(strcmp(argv[i], "--help") == 0)
    {
      printf("%s %s\n", argv[0], szHelp);
      return 0;
    }
  }

  FlyTestInit(argc, argv);
  hSuite = FlyTestNew("FlyTestSock", NumElements(aTestCases), aTestCases);
  FlyTestRun(hSuite);
  ret = FlyTestSummary(hSuite);
  FlyTestFree(hSuite);

  return ret;
}
