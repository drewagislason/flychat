/*!************************************************************************************************
  @ingroup  flychat
  @file     flychat.c

  @brief flychat client. See also flyserver.c

  Copyright 2022 Drew Gislason

*///***********************************************************************************************
#include  <signal.h>
#include "FlyUtilStr.h"
#include "FlyTime.h"
#include "FlyKeyPrompt.h"
#include "flychat.h"

typedef struct
{
  char              szName[CHAT_NAME_SIZE];         // e.g. drew, alicia
  char              szPwd[CHAT_NAME_SIZE];
  char              szTopic[CHAT_NAME_SIZE];        // e.g. #birds, @elanor
  char              szLastLine[CHAT_PACKET_SIZE];   // previous line (up arrow)
  char              szHost[FLY_SOCK_ADDRSTRLEN];
  char              szPort[CHAT_PORT_SIZE];
  flySockType_t     type;
  hFlyKeyPrompt_t   hPrompt;
  hFlySock_t        hSock;
  hFlySockAddr_t    hAddr;
  bool_t            fLoggingIn;
  bool_t            fRspExpected;
  void             *hChatSec;
  bool_t            fAdmin;                         // prevent normal users from seeing admin commands
} flyChatState_t;

static const char m_szHelp[] =
  "%s [host] [-p#]\n"
  "\n"
  "host   e.g. ::1 or 172.16.14.214\n"
  "-p#    e.g. -p4242\n"
  "-v     verbose\n"
  "\n";

/*------------------------------------------------------------------------------------------------
  Usage = flychat [host] [-pPort]

  @param  argc          from main()
  @param  argv          from main()
  @param  ppszHost      returned host, e.g. "localhost" or "192.168.1.149" or "::1"
  @param  ppszPort      returned port, e.g. "5000" [-p#]
  @param  pType         returned type, e.g. FLY_SOCK_TYPE_IPV6_TCP
  @return TRUE if parsed, FALSE if error or help
-------------------------------------------------------------------------------------------------*/
static bool_t ParseCmdline(
  int             argc,
  const char     *argv[],
  char          **ppszHost,
  char          **ppszPort)
{
  int                 i;
  bool_t    fParsed = TRUE;

  // parse cmdline
  for(i = 1; i < argc; ++i)
  {
    if(argv[i][0] == '-')
    {
      if(strcmp(argv[i], "--help") == 0)
      {
        printf(m_szHelp, argv[0]);
        fParsed = FALSE;
        break;
      }

      else if(strncmp(argv[i], "-p", 2) == 0)
        *ppszPort = (char *)(&argv[i][2]);

      else if(strcmp(argv[i], "-v") == 0)
        m_fVerbose = TRUE;

      else
      {
        printf("bad parameter '%s'\n", argv[i]);
        fParsed = FALSE;
        break;
      }
    }
    else
      *ppszHost = (char *)(argv[i]);
  }

  return fParsed;
}

/*-------------------------------------------------------------------------------------------------
  Command stubs (not used)
-------------------------------------------------------------------------------------------------*/
flyChatStatus_t ChatCmdLogin      (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdMsg        (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdWhoAmI     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdSetPwd     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdSetDesc    (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdNewTopic   (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdFollowing  (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdFollow     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdUnfollow   (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdTopics     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdUsers      (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdCreate     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdRemove     (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdKillTopic  (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }
flyChatStatus_t ChatCmdSave       (flyChatUser_t *pUser, char *szOut, const char *szContent) { (void)pUser; (void)szOut; (void)szContent; return FLY_CHAT_STATUS_SILENT; }

/*-------------------------------------------------------------------------------------------------
  Reset the state for new login
-------------------------------------------------------------------------------------------------*/
static void ChatStateReset(flyChatState_t *pState)
{
  memset(pState->szName, 0, sizeof(pState->szName));
  memset(pState->szPwd, 0, sizeof(pState->szPwd));
  strcpy(pState->szTopic, "#all");
  if(pState->hPrompt)
    FlyKeyPromptClear(pState->hPrompt);
  pState->fAdmin = FALSE;
}

/*-------------------------------------------------------------------------------------------------
  Create a flychat packet from the user command-line

  returns message to send, or NULL if not message to send
-------------------------------------------------------------------------------------------------*/
static void PacketFree(void *szPacket)
{
  free(szPacket);
}

/*!-------------------------------------------------------------------------------------------------
  Create a flychat packet from the user command-line in the form of `user,:cmd,content` The content
  part varies by command.

  example output packets:

  ```
  user,:msg,@alicia hello!        (sends hello! to user alicia)
  user,:msg,#birds cheep cheep    (sends cheep cheep to all users following #birds)
  user,:login,user pwd
  ```

  @param    pState   current username, topic
  @param    psz      string user typed in
  @returns  packet allocated or NULL if invalid command or parameter
*///------------------------------------------------------------------------------------------------
static char * PacketNew(flyChatState_t *pState, const char *psz)
{
  char         *szPacket  = NULL;
  const char   *pszPwd;
  bool_t        fLogin    = FALSE;
  bool_t        fValidCmd = TRUE;
  char          szCmd[CHAT_CMD_SIZE];
  unsigned      lenLeft;

  // if content doesn't start with a command, assume cmd :msg
  if(*psz != ':')
    strcpy(szCmd, ":msg");
  else
    psz = FlyStrArgCpy(szCmd, psz, sizeof(szCmd));

  // login is the ONLY command which can handle a state with no pState->szName (no user)
  if(strcmp(szCmd, ":login") == 0)
  {
    fLogin = TRUE;
    pState->fLoggingIn = TRUE;
  }

  // remember password until we get reponse
  else if(strcmp(szCmd, ":setpwd") == 0)
  {
    // get new password (2nd arg)
    pszPwd = FlyStrArgCpy(szPacket, psz, CHAT_NAME_SIZE);
    if(*pszPwd)
      FlyStrCpy(pState->szPwd, pszPwd, sizeof(pState->szPwd));
  }

  // must have username for all commands except :login
  // NOTE: the only way to get a username is from a response to a :login command
  if((strlen(pState->szName) == 0) && !fLogin)
    fValidCmd = FALSE;
  else
    fValidCmd = FlyChatCmdIsCmd(szCmd);

  // create space for the packet whos form has been validated (server will validate content)
  if(fValidCmd)
    szPacket = malloc(CHAT_PACKET_SIZE);

  // username,:cmd,content
  if(szPacket)
  {
    // auto populate topic from msg
    if(strcmp(szCmd, ":msg") == 0)
      psz = FlyChatTopicGet(pState->szTopic, psz);

    // logging in: set up security material for outgoing packets
    if(fLogin)
    {
      // :login username password
      pszPwd = FlyStrArgCpy(szPacket, psz, CHAT_NAME_SIZE);
      if(!FlyChatCmdIsValidName(szPacket))
      {
        printf("Invalid username! Don't use commas or spaces\n");
        free(szPacket);
        szPacket = NULL;
      }
      else if(*pszPwd == '\0')
      {
        printf("Missing name or password\n");
        free(szPacket);
        szPacket = NULL;
      }

      if(szPacket)
      {
        pState->szName[0] = '\0';
        FlyChatSecUserSet(pState->hChatSec, szPacket);
        FlyChatSecPwdSet(pState->hChatSec, pszPwd);
        FlyChatSecNonceNew(pState->hChatSec);
      }
    }

    // all commands except :login
    else
      strcpy(szPacket, pState->szName);

    if(szPacket)
    {
      lenLeft = CHAT_PACKET_SIZE - strlen(szPacket);
      lenLeft = FlyStrCat(szPacket, ",", lenLeft);
      lenLeft = FlyStrCat(szPacket, szCmd, lenLeft);
      lenLeft = FlyStrCat(szPacket, ",", lenLeft);
      if(strcmp(szCmd, ":msg") == 0)
      {
        lenLeft = FlyStrCat(szPacket, pState->szTopic, lenLeft);
        lenLeft = FlyStrCat(szPacket, " ", lenLeft);
      }
      lenLeft = FlyStrCat(szPacket, psz, lenLeft);
    }
  }

  return szPacket;
}

/*-------------------------------------------------------------------------------------------------
  Handles when keys are idle
-------------------------------------------------------------------------------------------------*/
static bool_t ChatIdle(void *pData)
{
  (void)pData;
  return TRUE;
}

/*
  backspace so we can draw the line
*/
static void FlyChatPromptUndraw(flyChatState_t *pState)
{
  unsigned  i;
  unsigned  n;

  n = FlyKeyPromptLen(pState->hPrompt);
  if(strcmp(pState->szTopic, "#all") != 0)
    n += strlen(pState->szTopic);
  n += 2;

  // backspace to clear the line
  for(i = 0; i < n; ++i)
  {
    fputc('\010', stdout);
    fputc(' ', stdout);
    fputc('\010', stdout);
  }
}

/*!------------------------------------------------------------------------------------------------
  Process the incoming packet. May update state.

  Only returns TRUE if one of the HTML responses is received (e.g. 404 NOT FOUND, or 200 OK

  @param  len         length of packet
  @param  szReceive   received packet
  @returns  TRUE if need to redraw prompt
*///-----------------------------------------------------------------------------------------------
static bool_t ProcessReceive(flyChatState_t *pState, int len, const char *szPacket)
{
  char          szName[CHAT_NAME_SIZE];
  char          szCmd[CHAT_CMD_SIZE];
  char          szLine[CHAT_MSG_SIZE];
  const char   *pszContent;
  bool_t        fNeedPrompt   = FALSE;
  bool_t        fAdmin        = FALSE;
  bool_t        fOk           = FALSE;
  bool_t        fHtmlCode     = FALSE;

  if(m_fVerbose)
    printf("\nreceived len %d: `%s`\n", len, szPacket);

  szLine[0] = '\0';
  pszContent = FlyChatUserCmdParse(szName, szCmd, szPacket);
  if(strcmp(pszContent, CHAT_SZ_STATUS_OK) == 0)
    fOk = TRUE;
  if(fOk || (strcmp(pszContent, CHAT_SZ_STATUS_NOT_FOUND) == 0))
    fHtmlCode = TRUE;

  if(pszContent)
  {
    // :login cmd results, includes :admin indicating logged in as admin
    if(strcmp(szCmd, ":admin") == 0)
      fAdmin = TRUE;

    // logged out by self or admin
    if(strcmp(szCmd, ":logout") == 0)
    {
      ChatStateReset(pState);
      snprintf(szLine, sizeof(szLine), "Logged out");
      fNeedPrompt = TRUE;
    }

    else if(fOk && strcmp(szCmd, ":setpwd") == 0)
    {
      // set password, then remove unencrypted password from memory (not needed anymore)
      FlyChatSecPwdSet(pState->hChatSec, pState->szPwd);
      memset(pState->szPwd, 0, sizeof(pState->szPwd));
      strcpy(szLine, "password changed");
      fNeedPrompt = TRUE;
    }

    // process successful :login results
    else if((fAdmin || (strcmp(szCmd, ":login") == 0)) && fOk)
    {
      strcpy(pState->szName, szName);
      pState->fAdmin = fAdmin;
      strcpy(pState->szTopic, "#all");

      snprintf(szLine, sizeof(szLine), "logged in as %s%s", pState->szName, fAdmin ? "(admin)" : "");
      pState->fLoggingIn = FALSE;
      fNeedPrompt = TRUE;
    }

    // anything else
    else
    {
      // if msg from someone else, display it with their name
      if(strcmp(pState->szName, szName) != 0)
      {
        snprintf(szLine, sizeof(szLine), "@%s: %s", szName, pszContent);
        fNeedPrompt = TRUE;
      }

      // receipt from a command (either 200 OK or 404 NOT FOUND)
      else if(fHtmlCode)
      {
        if(!fOk)
          snprintf(szLine, sizeof(szLine), "%s", pszContent);
        fNeedPrompt = TRUE;
      }

      // could be a list of things, like users or #topics
      else
        snprintf(szLine, sizeof(szLine), "%s", pszContent);
    }
  }

  if(*szLine)
  {
    FlyChatPromptUndraw(pState);
    printf("%s\n", szLine);
  }

  return fNeedPrompt;
}

/*!------------------------------------------------------------------------------------------------
  For Asserts. Exits program

  @param    szExpr    expression that failed
  @param    szFile    file name
  @param    szFunc    function name
  @param    line      line in file
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyError(const char *szExpr, const char *szFile, const char *szFunc, unsigned line)
{
  printf("\nAssert(%s): %s:%u %s\n", szExpr, szFile, line, szFunc);
  exit(1);
}

/*!------------------------------------------------------------------------------------------------
  This is the chat client main loop

  @param  pState    Contains all "global" things needed by state of chat client
  @returns  0 on success, 1 if failed
*///-----------------------------------------------------------------------------------------------
static int ChatClient(flyChatState_t *pState)
{
  const char        szPrompt[]  = "%s> ";
  bool_t            fNeedPrompt = TRUE;
  long              rspTime;
  int               ret         = 1;
  int               promptLen   = 0;
  int               len;
  int               i;
  char              szReceive[CHAT_PACKET_SIZE];
  char             *pszPacket;
  flyKey_t          c;
  bool_t            fDone = FALSE;

  printf("\nWelcome to flychat. Log-in by typing `:login user pwd`\n");
  printf("Server ip %s, port %s, %s\n", pState->szHost, pState->szPort,
                                    FlySockIsIpv6(pState->type) ? "IPv6" : "IPv4");
  printf("Enter ? for help, Ctrl+C to exit\n\n"); 

  // TODO: allow server to disconnect. Socket will try to reconnect
  pState->hSock = FlySockNew(pState->szHost, pState->szPort, pState->type, FLY_SOCK_CLIENT);
  if(!pState->hSock)
    printf("Cannot connect to host `%s`, port %s Failed\n", pState->szHost, pState->szPort);
  else
  {
    FlySockSetNonBlock(pState->hSock, TRUE);
    pState->hAddr = FlySockAddrNew(pState->hSock);
    if(!pState->hAddr)
      printf("Couldn't allocate memory for address\n");
  }

  // get a prompt
  pState->hPrompt = FlyKeyPromptNew(CHAT_MSG_SIZE, NULL);
  if(!pState->hPrompt)
    printf("Cannot allocate memory for messages\n");
  else
    FlyKeySetIdle(ChatIdle, NULL);

  // initialize security info
  // note: password won't be set until login
  FlyChatSecInit(pState->hSock, NULL);
  pState->hChatSec = FlyChatSecNew();
  if(!pState->hChatSec)
    printf("Couldn't allocated security material\n");

  // only start up if everything worked
  if(pState->hSock && pState->hAddr && pState->hPrompt && pState->hChatSec)
  {
    // Initialize state
    strcpy(pState->szTopic, "#all");
    ret = 0;

    while(!fDone)
    {
      // login failed... let user know
      if(pState->fRspExpected && FlyTimeMsDiff(rspTime) > 1500)
      {
        if(pState->fLoggingIn)
          printf("Failed to login\n");
        else
          printf("Server not responding\n");

        pState->fLoggingIn = FALSE;
        pState->fRspExpected = FALSE;
        fNeedPrompt = TRUE;
      }

      // don't print the prompt right away. Give server time to respond
      if(fNeedPrompt)
      {
        printf(szPrompt, (strcmp(pState->szTopic, "#all") == 0) ? "" : pState->szTopic);
        FlyKeyPromptRedraw(pState->hPrompt);
        pState->fRspExpected = FALSE;
        fNeedPrompt = FALSE;
      }

      c = FlyKeyGetKey();
      if(c != FLY_KEY_IDLE)
      {
        if(c == FLY_KEY_CTRL_C)
        {
          printf("\n");
          break;
        }

        // recall previous line
        if(c == FLY_KEY_UP)
        {
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_A);
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_K);
          len = strlen(pState->szLastLine);
          for(i = 0; i < len; ++i)
            FlyKeyPromptFeed(pState->hPrompt, pState->szLastLine[i]);
          promptLen = -1;
        }
        else if(c == FLY_KEY_DOWN)
        {
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_A);
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_K);
          promptLen = -1;
        }
        else
        {
          promptLen = FlyKeyPromptFeed(pState->hPrompt, c);
        }

        // ESC clears the line
        if(promptLen == -2)
        {
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_A);
          FlyKeyPromptFeed(pState->hPrompt, FLY_KEY_CTRL_K);
        }

        // ENTER pressed, we'll need a new prompt
        // If string is empty, this is the only action
        if(promptLen >= 0)
        {
          printf("\n");
        }

        if(promptLen == 0)
          fNeedPrompt = TRUE;

        // ENTER pressed, and something is in the string
        else if(promptLen > 0)
        {
          // copy the line
          FlyStrCpy(pState->szLastLine, FlyKeyPromptGets(pState->hPrompt), sizeof(pState->szLastLine));

          // display help
          if((promptLen == 1) && (strcmp(FlyKeyPromptGets(pState->hPrompt), "?") == 0))
          {
            FlyKeyPromptClear(pState->hPrompt);
            FlyChatCmdPrint(pState->fAdmin);
            printf("\nEnter ? for help, Ctrl+C to exit\n"); 
            promptLen = -2; // ESC
            fNeedPrompt = TRUE;
          }

          // handle the various commands
          else
          {
            pszPacket = PacketNew(pState, FlyKeyPromptGets(pState->hPrompt));
            FlyKeyPromptClear(pState->hPrompt);

            // printf("name %s, topic %s\nsending %s\n", state.szName, state.szTopic, pszPacket ? pszPacket : "");
            if(!pszPacket)
            {
              if(!strlen(pState->szName))
                printf("you are not logged in. try :login username pwd\n");
              else
                printf("invalid command or parameter\n");
              fNeedPrompt = TRUE;
            }
            else
            {
              pState->fRspExpected = TRUE;
              rspTime = FlyTimeMsGet();
              len = FlyChatSecSend(pState->hChatSec, pState->hAddr, (void *)pszPacket, strlen(pszPacket) + 1);
              if(len < 0)
                printf("send failed\n");
              PacketFree(pszPacket);
            }
          }
        }
      }

      do
      {
        len = FlyChatSecReceive(pState->hChatSec, pState->hAddr, szReceive, sizeof(szReceive));
        if(len == 0)
        {
          fDone = TRUE;
          printf("\nServer Disconnected\n");
        }
        else if(len > 0)
        {
          fNeedPrompt = ProcessReceive(pState, len, szReceive);
        }
      } while(len > 0);
    }
  }

  // free up resources
  if(pState->hPrompt)
    FlyKeyPromptFree(pState->hPrompt);
  if(pState->hAddr)
    FlySockAddrFree(pState->hAddr);
  if(pState->hSock)
    FlySockFree(pState->hSock);
  if(pState->hChatSec)
    FlyChatSecFree(pState->hChatSec);

  return ret;
}

/*-------------------------------------------------------------------------------------------------
  main entry to flychat
//-----------------------------------------------------------------------------------------------*/
int main(int argc, const char *argv[])
{
  flyChatState_t    state;
  char             *pszHost   = NULL;
  char             *pszPort   = NULL;
  int               ret       = 1;

  memset(&state, 0, sizeof(state));
  FlyStrCpy(state.szHost, CHAT_HOST, sizeof(state.szHost));
  FlyStrCpy(state.szPort, CHAT_PORT, sizeof(state.szPort));

  // make sure we have good random #s
  srandom(time(NULL));

  // load config data from the YAML file
  FlyYamlChatLoad(FLY_CHAT_YAML_SZ_CHAT_FILE, state.szHost, state.szPort);

  // parse cmdline and display results
  if(ParseCmdline(argc, argv, &pszHost, &pszPort))
  {
    if(pszHost != NULL)
      FlyStrCpy(state.szHost, pszHost, sizeof(state.szHost));
    if(pszPort != NULL)
      FlyStrCpy(state.szPort, pszPort, sizeof(state.szPort));

    state.type = strchr(state.szHost, ':') ? FLY_SOCK_TYPE_IPV6_TCP : FLY_SOCK_TYPE_IPV4_TCP;
    printf("\nHost %s, port %s, type %u\n", state.szHost, state.szPort, state.type);
    ret = ChatClient(&state);
  }

  // save config data to the YAML file (but only if we connected to server)
  if(ret == 0)
    FlyYamlChatSave(FLY_CHAT_YAML_SZ_CHAT_FILE, state.szHost, state.szPort);

  return ret;
}
