/*!************************************************************************************************
  @ingroup  flychat
  @file     flyserver.c

  @brief flyserver - A simple chat server that can run on macOs, Linux, Windows WSL

  Copyright 2022 Drew Gislason

  ## TODO

  1. Add timeout to close inactive connections
  2. Create ChatServer object to hold all "global" info

*///***********************************************************************************************
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include "FlyUtilStr.h"
#include "FlyTime.h"
#include "FlyKey.h"
#include "flychat.h"

// connects a user to an accepted incoming socket addr
typedef struct
{
  flyChatUser_t    *pUser;
  void             *hChatSec;
  hFlySockAddr_t    hAddr;
} servConnection_t;

typedef struct
{
  char                szHost[FLY_SOCK_ADDRSTRLEN];
  char                szPort[CHAT_PORT_SIZE];
  servConnection_t    aConnections[CHAT_CONNECTION_MAX];
  flyChatTopic_t      aChatTopics[CHAT_TOPICS_MAX];
  flyChatUser_t       aChatUsers[CHAT_USER_MAX];
  unsigned            activeConnection;
  hFlySock_t          hSock;
  flySockType_t       type;
  void               *hChatSec;
} flyChatServer_t;

static const char m_szFlyChatHelp[] =
  "flyserver [host] [-p#]\n"
  "\n"
  "host   e.g. 192.168.4.20 or ::1\n"
  "-p#    port e.g. -p4242\n"
  "-v     verbose\n"
  "\n";

static flyChatServer_t * m_pServer;

/*------------------------------------------------------------------------------------------------
  Create a server object

  @return memory to store all things server
-------------------------------------------------------------------------------------------------*/
flyChatServer_t *ChatServerNew(void)
{
  flyChatServer_t *pServer = malloc(sizeof(flyChatServer_t));
  if(pServer)
    memset(pServer, 0, sizeof(flyChatServer_t));
  return pServer;
}

/*------------------------------------------------------------------------------------------------
  Some functions like INThandler (SIGNAL), need a global server
-------------------------------------------------------------------------------------------------*/
void ChatServerSet(flyChatServer_t *pServer)
{
  m_pServer = pServer;
}

/*------------------------------------------------------------------------------------------------
  Some functions like INThandler (SIGNAL), need a global server
-------------------------------------------------------------------------------------------------*/
flyChatServer_t * ChatServerGet(void)
{
  return m_pServer;
}

/*------------------------------------------------------------------------------------------------
  Usage = flychat [host] [-pPort] [-s]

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
  int       i;
  bool_t    fParsed = TRUE;

  // parse cmdline
  for(i = 1; i < argc; ++i)
  {
    if(argv[i][0] == '-')
    {
      if(strcmp(argv[i], "--help") == 0)
      {
        printf(m_szFlyChatHelp);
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

/*!------------------------------------------------------------------------------------------------
  Debugging: Print host and port
*///-----------------------------------------------------------------------------------------------
static void PrintHostPort(hFlySockAddr_t hAddr)
{
  char      szHost[FLY_SOCK_ADDRSTRLEN];
  unsigned  port = 0;

  strcpy(szHost, "???");  // in case FlySockAddrHostGet() fails
  FlySockAddrHostGet(hAddr, szHost, &port);
  printf("%s port %u", szHost, port);
}

/*!------------------------------------------------------------------------------------------------
  Save all YAML files
  @returns  TRUE if worked, FALSE if failed
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatServerSaveYaml(void)
{
  flyChatServer_t  *pServer;
  flyChatUser_t    *aUsers;
  flyChatTopic_t   *aTopics;
  unsigned          maxUsers;
  unsigned          maxTopics;
  bool_t            fSavedTopics;
  bool_t            fSavedUsers;
  bool_t            fSavedMain;

  // get things
  aTopics = FlyChatTopicArray(&maxTopics);
  aUsers  = FlyChatUserArray(&maxUsers);
  pServer = ChatServerGet();

  // save them to YAML
  fSavedTopics  = FlyYamlTopicSave(FLY_CHAT_YAML_SZ_TOPICS_FILE, aTopics, maxTopics);
  fSavedUsers   = FlyYamlUserSave(FLY_CHAT_YAML_SZ_USERS_FILE, aUsers, maxUsers);
  fSavedMain    = FlyYamlChatSave(FLY_CHAT_YAML_SZ_CHAT_FILE, pServer->szHost, pServer->szPort);

  // return TRUE if ALL are saved
  return fSavedTopics && fSavedUsers && fSavedMain;
}

/*!------------------------------------------------------------------------------------------------
  Trap Ctrl-C. Allows clean exit.
*///-----------------------------------------------------------------------------------------------
void INThandler(int sig)
{
  char              c;

  signal(sig, SIG_IGN);
  printf("\nDetected Ctrl-C. Do you really want to quit? [y/n] ");
  c = getchar();
  if(c == 'y' || c == 'Y')
  {
    printf("\n");
    FlyChatServerSaveYaml();
    exit(0);
  }
  else
    signal(SIGINT, INThandler);
  getchar(); // Get new line character
}

/*-------------------------------------------------------------------------------------------------
  Handles Asserts 
-------------------------------------------------------------------------------------------------*/
void FlyError(const char *szExpr, const char *szFile, const char *szFunc, unsigned line)
{
  static bool_t fInAssert = FALSE;

  if(!fInAssert)
  {
    ++fInAssert;
    printf("\nAssert: (%s), file: %s, func: %s(), line: %u\n", szExpr, szFile, szFunc, line);
    FlyChatServerSaveYaml();
  }
}

/*-------------------------------------------------------------------------------------------------
  Return a pointer to the connection array, along with max in the array
-------------------------------------------------------------------------------------------------*/
static servConnection_t * ConnectionArray(unsigned *pMaxConnections)
{
  flyChatServer_t  *pServer = ChatServerGet();
  *pMaxConnections = NumElements(pServer->aConnections);
  return pServer->aConnections;
}

/*!------------------------------------------------------------------------------------------------
  Print all open connections
*///-----------------------------------------------------------------------------------------------
static void ConnectionPrintAll(void)
{
  servConnection_t   *pConnection;
  unsigned            maxConnections;
  unsigned            i;

  pConnection = ConnectionArray(&maxConnections);
  for(i = 0; i < maxConnections; ++i)
  {
    if(pConnection->hAddr)
    {
      printf("%u: ", i);
      PrintHostPort(pConnection->hAddr);
      printf(" user %s\n", pConnection->pUser ? pConnection->pUser->szName : "???");
    }
    ++pConnection;
  }
}

static void ConnectionPrint(hFlySockAddr_t hAddr)
{
  unsigned  port;
  char      szHost[FLY_SOCK_ADDRSTRLEN];
  if(!FlySockAddrHostGet(hAddr, szHost, &port))
  {
    strcpy(szHost, "???");
    port = 0;
  }
  printf("%s:%u\n", szHost, port);
}

/*-------------------------------------------------------------------------------------------------
  Add the connection to the (sparse) list

  @param    hAddr          handle to socket address (connection)
  @returns  TRUE if added, FALSE if no more room for connections
-------------------------------------------------------------------------------------------------*/
static bool_t ConnectionAdd(hFlySockAddr_t hAddr)
{
  servConnection_t   *pConnection;
  unsigned            maxConnections  = 0;
  unsigned            i;
  bool_t              fWorked         = FALSE;

  pConnection = ConnectionArray(&maxConnections);
  for(i = 0; i < maxConnections; ++i)
  {
    if(pConnection->hAddr == NULL)
    {
      printf("accepted connection from ");
      ConnectionPrint(hAddr);
      pConnection->hAddr    = hAddr;
      pConnection->hChatSec = FlyChatSecNew();
      fWorked = TRUE;
      break;
    }
    ++pConnection;
  }

  return fWorked;
}

/*-------------------------------------------------------------------------------------------------
  Uses round-robin approach to fairly service all connections. Returns both hAddr and hChatSec.

  pServer   the server
  phSec     ptr to security info for this hAddr
  returns   hAddr and hSec, or NULL if completed going through connection list
-------------------------------------------------------------------------------------------------*/
hFlySockAddr_t ConnectionNextActive(flyChatServer_t *pServer, void **phChatSec)
{
  servConnection_t   *aConnection;
  unsigned            maxConnections  = 0;
  hFlySockAddr_t      hAddr = NULL;

  aConnection = ConnectionArray(&maxConnections);
  while(pServer->activeConnection < maxConnections)
  {
    hAddr = aConnection[pServer->activeConnection].hAddr;
    if(hAddr)
      break;
    ++pServer->activeConnection;
  }

  // went through entire list, return NULL to indicate done
  if(pServer->activeConnection >= maxConnections)
  {
    pServer->activeConnection = 0;
    hAddr = NULL;
  }
  else if(hAddr)
  {
    *phChatSec = aConnection[pServer->activeConnection].hChatSec;
    ++pServer->activeConnection;
  }

  return hAddr;
}

/*-------------------------------------------------------------------------------------------------
  Return the connection address for this user, along with the chat security info

  @param    pUser   ptr to user
  @returns  hAddr for user
-------------------------------------------------------------------------------------------------*/
hFlySockAddr_t FlyChatConnectionGetAddr(const flyChatUser_t *pUser, void **phChatSec)
{
  unsigned            i;
  hFlySockAddr_t      hAddr           = NULL;
  unsigned            maxConnections  = 0;
  servConnection_t   *pConnection;

  if(pUser)
  {
    pConnection = ConnectionArray(&maxConnections);
    for(i = 0; i < maxConnections; ++i)
    {
      if(pConnection->pUser == pUser)
      {
        hAddr = pConnection->hAddr;
        *phChatSec = pConnection->hChatSec;
        break;
      }
      ++pConnection;
    }
  }

  return hAddr;
}

/*-------------------------------------------------------------------------------------------------
  Close an incomming connection, making it free for a new user

  @param    hAddr          handle to socket address (connection)
  @returns  none
-------------------------------------------------------------------------------------------------*/
static void ConnectionClose(hFlySockAddr_t hAddr)
{
  servConnection_t   *pConnection;
  unsigned            maxConnections  = 0;
  unsigned            i;

  if(hAddr)
  {
    pConnection = ConnectionArray(&maxConnections);
    for(i = 0; i < maxConnections; ++i)
    {
      if(pConnection->hAddr == hAddr)
      {
        FlySockAddrFree(hAddr);
        FlyChatSecFree(pConnection->hChatSec);
        memset(pConnection, 0, sizeof(*pConnection));
        break;
      }
      ++pConnection;
    }
  }
}

/*-------------------------------------------------------------------------------------------------
  Close all connections

  returns none
-------------------------------------------------------------------------------------------------*/
static void ConnectionCloseAll(void)
{
  unsigned          i;
  unsigned          maxConnections;
  servConnection_t  *pConnection;

  pConnection = ConnectionArray(&maxConnections);
  for(i = 0; i < maxConnections; ++i)
  {
    ConnectionClose(pConnection);
    ++pConnection;
  }
}


/*-------------------------------------------------------------------------------------------------
  Associate this user with this hAddr. Only used by :login

  @param    hAddr   handle to socket address (connection)
  @param    pUser   ptr to user
  @returns  none
-------------------------------------------------------------------------------------------------*/
void ConnectionSetUser(hFlySockAddr_t hAddr, flyChatUser_t *pUser)
{
  servConnection_t   *pConnection;
  unsigned            maxConnections  = 0;
  unsigned            i;

  FlyAssert(hAddr);
  FlyAssert(pUser);

  pConnection = ConnectionArray(&maxConnections);
  for(i = 0; i < maxConnections; ++i)
  {
    if(pConnection->hAddr == hAddr)
    {
      pConnection->pUser = pUser;
      break;
    }
    ++pConnection;
  }
}

/*-------------------------------------------------------------------------------------------------
  Send the user a :logout response if user is online, and removes the user from the connection.
  Otherwise does nothing.

  @param    pUser   ptr to user
  @returns  none
-------------------------------------------------------------------------------------------------*/
static void ConnectionRemoveUser(flyChatUser_t *pUser)
{
  servConnection_t   *pConnection;
  unsigned            maxConnections  = 0;
  unsigned            i;
  unsigned            lenLeft;
  char                szOut[CHAT_PACKET_SIZE];

  FlyAssert(pUser);
  pConnection = ConnectionArray(&maxConnections);
  for(i = 0; i < maxConnections; ++i)
  {
    if(pConnection->hAddr && (pConnection->pUser == pUser))
    {
      printf("FlyChatConnectionRemoveUser %s, connection %u \n", pUser->szName, i);
      pConnection->pUser = NULL;

      // send out username,:logout,Admin Removed username
      lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
      lenLeft = FlyStrCat(szOut, ",:logout,", lenLeft);
      snprintf(&szOut[strlen(szOut)], lenLeft, "Admin logged out %s\n", pUser->szName);
      printf("%s\n", szOut);
      FlyChatSecSend(pConnection->hChatSec, pConnection->hAddr, szOut, strlen(szOut) + 1);
    }
    ++pConnection;
  }
}

/*!------------------------------------------------------------------------------------------------
  Return ptr to array of users, and the count in the array.

  @param    szName   The username, case insensitive
  returns ptr to user array
*///------------------------------------------------------------------------------------------------
flyChatUser_t * FlyChatUserArray(unsigned *pSize)
{
  flyChatServer_t *pServer = ChatServerGet();

  *pSize = NumElements(pServer->aChatUsers);
  return pServer->aChatUsers;
}

/*!------------------------------------------------------------------------------------------------
  Return ptr to the given user

  @param    szName   The username, case insensitive
  returns ptr to user if found, NULL if not
*///------------------------------------------------------------------------------------------------
flyChatUser_t * FlyChatUserFind(const char *szName)
{
  flyChatUser_t  *pUserFound  = NULL;
  flyChatUser_t  *pUser;
  unsigned        maxUsers    = 0;
  unsigned        i;

  pUser = FlyChatUserArray(&maxUsers);
  for(i = 0; i < maxUsers; ++i)
  {
    if(FlyStrICmp(pUser->szName, szName) == 0)
    {
      pUserFound = pUser;
      break;
    }
    ++pUser;
  }

  return pUserFound;
}

/*!------------------------------------------------------------------------------------------------
  Add a new user to the userlist. Don't add if user already exists. Also can't create if userlist
  is full.

  @param    szName          The username, case insensitive
  @param    szPwd           password, case sensitive
  @param    fAdmin          Admin or not
  @param    szDescription   Any string user wants
  @returns  ptr to newly created user, or NULL if couldn't create
*///------------------------------------------------------------------------------------------------
flyChatUser_t * FlyChatUserCreate(const char *szName, const char *szPwd, bool_t fAdmin, const char *szDescription)
{
  flyChatTopic_t   *pTopic;
  flyChatUser_t    *pUser = NULL;
  unsigned          maxUsers;
  unsigned          i;

  // don't create if user already exists
  if(FlyChatUserFind(szName) == NULL)
  {
    pUser = FlyChatUserArray(&maxUsers);
    for(i = 0; i < maxUsers; ++i)
    {
      if(strlen(pUser->szName) == 0)
      {
        printf("found empty user slot %u\n", i);
        FlyStrCpy(pUser->szName, szName, CHAT_NAME_SIZE);
        FlyStrCpy(pUser->szPwd, szPwd, CHAT_PWD_SIZE);
        pUser->fAdmin = fAdmin;
        FlyStrCpy(pUser->szDescription, szDescription, CHAT_MSG_SIZE);

        // set up following. All users follow #all, admins follow #admin
        pUser->nFollowing = 0;
        pTopic = FlyChatTopicFind("#all");
        pUser->ppFollowing[pUser->nFollowing] = pTopic;
        ++pUser->nFollowing;
        if(fAdmin)
        {
          pTopic = FlyChatTopicFind("#admin");
          pUser->ppFollowing[pUser->nFollowing] = pTopic;
          ++pUser->nFollowing;
        }
        break;
      }
      ++pUser;
    }

    // array is full, never found a slot
    if(i >= maxUsers)
      pUser = NULL;
  }

  return pUser;
}

/*!------------------------------------------------------------------------------------------------
  Remove the user. It will also send a :logout command to the user if online.

  @param    szName   The username, case insensitive
  returns ptr to the now cleared user, or NULL if not found
*///------------------------------------------------------------------------------------------------
flyChatUser_t * FlyChatUserRemove(const char *szName)
{
  flyChatUser_t    *pUser;

  pUser = FlyChatUserFind(szName);
  if(pUser)
  {
    // if online, log out the user
    ConnectionRemoveUser(pUser);

    // "free" user entry
    memset(pUser, 0, sizeof(*pUser));
  }

  return pUser;
}

/*!------------------------------------------------------------------------------------------------
  Follow the topic

  Returns FLY_CHAT_STATUS_OK if worked
  Returns FLY_CHAT_STATUS_NOT_FOUND if topic is not found or password is bad
  Returns FLY_CHAT_STATUS_FULL if user's topic list is full

  @param    pUser       S valid user
  @param    szTopic     The topic to follow
  @param    szPwd       password, may be NULL or ""
  @return   status
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t FlyChatUserFollow(flyChatUser_t *pUser, const char *szTopic, const char *szPwd)
{
  flyChatTopic_t   *pTopic;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  bool_t            fPwdOk = FALSE;

  pTopic = FlyChatTopicFind(szTopic);
  if(pTopic)
  {
    if(strlen(pTopic->szPwd) == 0)
      fPwdOk = TRUE;
    else if(strcmp(pTopic->szPwd, szPwd) == 0)
      fPwdOk = TRUE;
    if(fPwdOk)
    {
      if(pUser->nFollowing < CHAT_TOPICS_MAX)
      {
        pUser->ppFollowing[pUser->nFollowing] = pTopic;
        ++pUser->nFollowing;
        status = FLY_CHAT_STATUS_OK;
      }
      else
        status = FLY_CHAT_STATUS_FULL;
    }
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  Returns TRUE if user is online

  @param    pUser       ptr to valid user or NULL for all users
  @return   none
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatUserIsOnline(const flyChatUser_t *pUser)
{
  void     *hChatSec;
  return (FlyChatConnectionGetAddr(pUser, &hChatSec) != NULL) ? TRUE : FALSE;
}


/*!------------------------------------------------------------------------------------------------
  Print all users to screen

  @param    pUser       ptr to valid user or NULL for all users
  @return   none
*///-----------------------------------------------------------------------------------------------
void FlyChatUserPrintAll(void)
{
  flyChatUser_t  *pUser;
  unsigned        i;
  unsigned        maxUsers = 0;

  pUser = FlyChatUserArray(&maxUsers);
  for(i = 0; i < maxUsers; ++i)
  {
    if(strlen(pUser->szName))
      FlyChatUserPrint(pUser);
    ++pUser;
  }
}

/*!------------------------------------------------------------------------------------------------
  Print out user to screen

  @param    pUser       ptr to valid user
  @return   none
*///-----------------------------------------------------------------------------------------------
void FlyChatUserPrint(flyChatUser_t *pUser)
{
  unsigned  i;

  printf("%s%s %s - following: ", pUser->szName, pUser->fAdmin ? "(a)" : "", pUser->szDescription);
  for(i = 0; i < pUser->nFollowing; ++i)
    printf("%s%s", i > 0 ? ", " : "", pUser->ppFollowing[i]->szTopic);
  printf("\n");
}

/*!------------------------------------------------------------------------------------------------
  Is this user following this topic?

  @param    pUser       S valid user
  @param    szTopic     The topic to check
  returns ptr to user if found, NULL if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatUserIsFollowing(flyChatUser_t *pUser, const char *szTopic)
{
  unsigned    i;
  bool_t      fFollowing = FALSE;

  for(i = 0; i < pUser->nFollowing; ++i)
  {
    if(FlyStrICmp(pUser->ppFollowing[i]->szTopic, szTopic) == 0)
    {
      fFollowing = TRUE;
      break;
    }
  }

  return fFollowing;
}

/*!-------------------------------------------------------------------------------------------------
  This user will stop following the given topic

  @param  szTopic   ptr to "#topic"
  @return TRUE if removed, FALSE if not found
*///------------------------------------------------------------------------------------------------
bool_t FlyChatUserUnfollow(flyChatUser_t *pUser, const char *szTopic)
{
  unsigned    i;
  bool_t      fRemoved = FALSE;

  for(i = 0; i < pUser->nFollowing; ++i)
  {
    if(FlyStrICmp(pUser->ppFollowing[i]->szTopic, szTopic) == 0)
    {
      --pUser->nFollowing;
      if(pUser->nFollowing > i)
      {
        memmove(&(pUser->ppFollowing[i]), &(pUser->ppFollowing[i + 1]),
            (pUser->nFollowing - i) * sizeof(flyChatTopic_t *));
      }
      pUser->ppFollowing[pUser->nFollowing] = NULL;
      fRemoved = TRUE;
      break;
    }
  }

  return fRemoved;
}

/*!-------------------------------------------------------------------------------------------------
  Return max width of all user names
  @return max width of all user names
*///------------------------------------------------------------------------------------------------
unsigned FlyChatUserWidth(void)
{
  flyChatUser_t  *pUser;
  unsigned        maxUsers = 0;
  unsigned        i, n, w = 0;
  
  pUser = FlyChatUserArray(&maxUsers);
  for(i = 0; i < maxUsers; ++i)
  {
    n = strlen(pUser->szName);
    if(n > w)
      w = n;
    ++pUser;
  }

  return w;
}

/*!------------------------------------------------------------------------------------------------
  Return ptr to array of topics, and size of the array

  @param    pMaxTopics   maximum # of topics
  returns ptr to topic array
*///------------------------------------------------------------------------------------------------
flyChatTopic_t * FlyChatTopicArray(unsigned *pMaxTopics)
{
  flyChatServer_t *pServer = ChatServerGet();
  *pMaxTopics = NumElements(pServer->aChatTopics);
  return pServer->aChatTopics;
}

/*!-------------------------------------------------------------------------------------------------
  Remove the topic. MUST be removed from users first.

  @param      szTopic   ptr to "#topic"
  @returns    TRUE if found and removed, FALSE if not
*///------------------------------------------------------------------------------------------------
static bool_t TopicRemove(const char *szTopic)
{
  flyChatTopic_t   *pTopic  = NULL;
  bool_t            fWorked = FALSE;

  pTopic = FlyChatTopicFind(szTopic);
  if(pTopic)
  {
    memset(pTopic, 0, sizeof(*pTopic));
    fWorked = TRUE;
  }

  return fWorked;
}

/*!-------------------------------------------------------------------------------------------------
  Remove the topic from all users and the topic list

  @param    szTopic   ptr to "#topic"
  @returns  TRUE if found and removed, FALSE if not
*///------------------------------------------------------------------------------------------------
bool_t FlyChatUserKillTopic(const char *szTopic)
{
  flyChatUser_t    *pUser;
  unsigned          maxUsers = 0;
  unsigned          i;
  bool_t            fRemoved = FALSE;

  // if valid topic, go through all 
  if((*szTopic == '#') && (strlen(szTopic) >= 2))
  {
    pUser = FlyChatUserArray(&maxUsers);
    for(i = 0; i < maxUsers; ++i)
    {
      if(strlen(pUser->szName))
        FlyChatUserUnfollow(pUser, szTopic);
      ++pUser;
    }

    fRemoved = TopicRemove(szTopic);
  }

  return fRemoved;
}

/*!------------------------------------------------------------------------------------------------
  Get the largest width of all topics

  @ereturns max width
*///------------------------------------------------------------------------------------------------
unsigned FlyChatTopicWidth(void)
{
  flyChatTopic_t *pTopic;
  unsigned        maxTopics;
  unsigned        i, n, w = 0;

  pTopic = FlyChatTopicArray(&maxTopics);
  for(i = 0; i < maxTopics; ++i)
  {
    n = strlen(pTopic->szTopic);
    if(n > w)
      w = n;
    ++pTopic;
  }

  return w;
}

/*!-------------------------------------------------------------------------------------------------
  Does this topic exist? Case insensitive. #Topic, #TOPIC and #topic are all the same.

  @param  szTopic   ptr to "#topic"
  @return ptr to topic if found, NULL if not
*///------------------------------------------------------------------------------------------------
flyChatTopic_t * FlyChatTopicFind(const char *szTopic)
{
  flyChatTopic_t *pTopicFound = NULL;
  flyChatTopic_t *pTopic;
  unsigned        maxTopics;
  unsigned        i;

  pTopic = FlyChatTopicArray(&maxTopics);
  for(i = 0; i < maxTopics; ++i)
  {
    if(FlyStrICmp(pTopic->szTopic, szTopic) == 0)
    {
      pTopicFound = pTopic;
      break;
    }
    ++pTopic;
  }

  return pTopicFound;
}

/*!-------------------------------------------------------------------------------------------------
  Add the topic to the topic list

  @param    szTopic         ptr to "#topic"
  @param    szPwd           may be "" for no password
  @param    szDescription   a description of the topic
  returns ptr to topic if added, NULL if not
*///------------------------------------------------------------------------------------------------
flyChatStatus_t FlyChatTopicAdd(const char *szTopic, const char *szPwd, const char *szDescription)
{
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  flyChatTopic_t   *pTopic;
  unsigned          maxTopics = 0;
  unsigned          i;

  // NULL or empty topic is invalid
  if((strlen(szTopic) >= 2) && (*szTopic == '#'))
  {
    // don't allow topic to be added twice
    pTopic = FlyChatTopicFind(szTopic);
    if(pTopic == NULL)
    {
      // add topic if there is room
#if 1 // FLY_DEBUG
      printf("adding new topic %s\n", szTopic);
#endif
      pTopic = FlyChatTopicArray(&maxTopics);
      for(i = 0; i < maxTopics; ++i)
      {
        // found empty topic slot, use it
        if(strlen(pTopic->szTopic) == 0)
        {
#if 1 // FLY_DEBUG
          printf("found empty topic slot %u\n", i);
#endif
          FlyStrCpy(pTopic->szTopic, szTopic, CHAT_NAME_SIZE);
          pTopic->szPwd[0] = '\0';
          if(strlen(szPwd))
            FlyStrCpy(pTopic->szPwd, szPwd, CHAT_PWD_SIZE);
          strcpy(pTopic->szDescription, szDescription);
          break;
        }
        ++pTopic;
      }

      if(pTopic == NULL)
        status = FLY_CHAT_STATUS_FULL;
      else
        status = FLY_CHAT_STATUS_OK;
    }
    ++pTopic;
  }

  return status;
}

/*!-------------------------------------------------------------------------------------------------
  Print all the topics

  @returns  none
*///------------------------------------------------------------------------------------------------
void FlyChatTopicPrintAll(void)
{
  flyChatTopic_t   *pTopic;
  unsigned          maxTopics = 0;
  unsigned          i;

  pTopic = FlyChatTopicArray(&maxTopics);
  for(i = 0; i < maxTopics; ++i)
  {
    if(strlen(pTopic->szTopic))
    {
      printf("%s ", pTopic->szTopic);
      if(strlen(pTopic->szPwd))
        printf("(%s)", pTopic->szPwd);
      printf("%s\n", pTopic->szDescription);
    }
    ++pTopic;
  }
}

/*-------------------------------------------------------------------------------------------------
  Used to send the :msg to 0-n users who are following the topic.

  param   pFromUser   The user that send the packet
  param   hSock       socket of the server
  param   szMsg       user,:msg,content
  Return FALSE if problem with communications or packet format
-------------------------------------------------------------------------------------------------*/
static bool_t ChatServSendMsg(flyChatUser_t *pFromUser, const char *szMsg)
{
  char              szName[CHAT_NAME_SIZE];
  char              szCmd[CHAT_CMD_SIZE];
  char              szTopic[CHAT_NAME_SIZE];
  const char       *pszContent;
  flyChatUser_t    *pUserTo;
  hFlySockAddr_t    hAddr;
  void             *hChatSec = NULL;
  int               len;
  unsigned          i;
  unsigned          nSent = 0;
  servConnection_t *pConnection;
  unsigned          maxConnections = 0;
  bool_t            fWorked = TRUE;

  if(m_fVerbose)
    printf("ChatServSendMsg(FromUser:%s, szMsg:%s)\n", pFromUser->szName, szMsg);

  // copy the #topic or @user into a local variable
  pszContent = FlyChatUserCmdParse(szName, szCmd, szMsg);
  FlyStrArgCpy(szTopic, pszContent, sizeof(szTopic));
  if(m_fVerbose)
    printf("szTopic %s, pszContent %s\n", szTopic, pszContent);

  // sending direct to another user
  if(szTopic[0] == '@')
  {
    pUserTo = FlyChatUserFind(&szTopic[1]);
    hAddr = FlyChatConnectionGetAddr(pUserTo, &hChatSec);
    if(hAddr)
    {
      len = FlyChatSecSend(hChatSec, hAddr, (void *)szMsg, strlen(szMsg) + 1);
      if(len < 0)
      {
        if(m_fVerbose)
          printf("FlyChatSecSend() Failed\n");
        fWorked = FALSE;
      }
      else
      {
        ++nSent;
        if(m_fVerbose)
          printf("Sent %s to %s\n", szMsg, pUserTo->szName);
      }
    }

    // destination user is off-line
    else
    {
      if(pUserTo)
      {
        strcpy(pUserTo->szLastMsg, szMsg);
        if(m_fVerbose)
          printf("user %s offline, saving: %s\n", pUserTo->szName, pUserTo->szLastMsg);
      }
      else
      {
        fWorked = FALSE;
        if(m_fVerbose)
          printf("user not found");
      }
    }
  }

  // sending to a topic for any online users that are following the topic (0-n messages)
  // doesn't send to user who sent the message
  else if(szTopic[0] == '#')
  {
    pConnection = ConnectionArray(&maxConnections);
    for(i = 0; i < maxConnections; ++i)
    {
      if(pConnection->hAddr && pConnection->pUser)
      {
        hAddr = FlyChatConnectionGetAddr(pConnection->pUser, &hChatSec);
        if((pFromUser != pConnection->pUser) && FlyChatUserIsFollowing(pConnection->pUser, szTopic))
        {
          len = FlyChatSecSend(hChatSec, hAddr, (void *)szMsg, strlen(szMsg) + 1);
          if(len < 0)
          {
            if(m_fVerbose)
              printf("FlyChatSecSend() Failed\n");
            fWorked = FALSE;
          }
          else
          {
            ++nSent;
            if(m_fVerbose)
              printf("Sent '%s' to %s\n", szMsg, pConnection->pUser->szName);
          }
        }
      }
      ++pConnection;
    }
  }

  // no #topic or @username to send to
  else
    fWorked = FALSE;

  printf("Sent %u messages\n", nSent);

  return fWorked;
}

/*-------------------------------------------------------------------------------------------------
  Process an incoming message, including sending whatever packets are necessary in response.

  Message should be in form of: `user,:cmd,content`

  hChatSec   chat security material for this user
  hAddr     address message received from
  len       length of szMsg
  szPacket  unencrypted packet `user,:cmd,content`
-------------------------------------------------------------------------------------------------*/
static void PacketProcess(void *hChatSec, hFlySockAddr_t hAddr, const char *szPacket, int len)
{
  char              szName[CHAT_NAME_SIZE];
  char              szTopic[CHAT_NAME_SIZE];
  char              szCmd[CHAT_CMD_SIZE];
  char              szRsp[CHAT_PACKET_SIZE];
  const char        szNotFound[] = CHAT_SZ_STATUS_NOT_FOUND;
  pfnFlyChatCmd_t   pfnCmd      = NULL;
  flyChatUser_t    *pUser       = NULL;
  const char       *pszContent  = NULL;
  unsigned          n;
  flyChatStatus_t   status      = FLY_CHAT_STATUS_NOT_FOUND;

  pszContent  = FlyChatUserCmdParse(szName, szCmd, szPacket);
  pUser       = FlyChatUserFind(szName);
  pfnCmd      = FlyChatCmdGetFn(szCmd);

  if(m_fVerbose)
  {
    char      szHost[FLY_SOCK_ADDRSTRLEN];
    unsigned  port;
    szHost[0] = '\0';
    port      = 0;

    FlySockAddrHostGet(hAddr, szHost, &port);
    printf("received len %d, '%s' from %s, port %u\n", len, szPacket, szHost, port);
    printf("user %s, content %s\n", pUser ? pUser->szName : "(null)", pszContent);
  }

  // found a valid messager form and command. However, user is not yet 
  if(pUser)
  {
    if(pfnCmd == NULL)
      status = FLY_CHAT_STATUS_NOT_FOUND;

    else
    {
      szRsp[0] = '\0';
      status = pfnCmd(pUser, szRsp, pszContent);

      // login handled specially
      if(pfnCmd == ChatCmdLogin)
      {
        if(status == FLY_CHAT_STATUS_AS_IS)
        {
          // indicate successful login
          ConnectionSetUser(hAddr, pUser);
          printf("@%s logged in at ", pUser->szName);
          ConnectionPrint(hAddr);

          // send reponse to user
          FlyChatSecSend(hChatSec, hAddr, (void *)szRsp, strlen(szRsp) + 1);

          // if a last msg is waiting, send that out too (but only once)
          if(*pUser->szLastMsg)
          {
            printf("len szLastMsg %u, '%s'\n", (unsigned)strlen(pUser->szLastMsg), pUser->szLastMsg);
            FlyChatSecSend(hChatSec, hAddr, pUser->szLastMsg, strlen(pUser->szLastMsg) + 1);
            *pUser->szLastMsg = '\0';
          }
        }
        status = FLY_CHAT_STATUS_SILENT;
      }
    }

    // handle standard replies. user,:cmd,200 OK
    if((status != FLY_CHAT_STATUS_SILENT) && (status != FLY_CHAT_STATUS_AS_IS))
    {
      // send command back with 404 NOT FOUND error
      n = (unsigned)(pszContent - szPacket);
      strncpy(szRsp, szPacket, n);
      szRsp[n] = '\0';
      if(status == FLY_CHAT_STATUS_OK)
        strcat(szRsp, CHAT_SZ_STATUS_OK);
      else if(status == FLY_CHAT_STATUS_FULL)
        strcat(szRsp, CHAT_SZ_STATUS_FULL);
      else
        strcat(szRsp, szNotFound);
    }

    if(m_fVerbose)
    {
      printf("status %u, szRsp '%s'\nConnections:\n", status, szRsp);
      ConnectionPrintAll();
    }

    // unicast response goes back to user
    if(status != FLY_CHAT_STATUS_SILENT)
    {
      // send response to user who sent the command
      len = FlyChatSecSend(hChatSec, hAddr, (void *)szRsp, strlen(szRsp) + 1);
      if(len < 0)
        printf("FlySockSend() Failed\n");

      // :msg command also goes to 0-n other users
      if(strcmp(szCmd, ":msg") == 0)
      {
        if(status != FLY_CHAT_STATUS_OK)
        {
          FlyStrArgCpy(szTopic, pszContent, sizeof(szTopic));
          if(strcmp(szTopic, "#admin") == 0)
            status = FLY_CHAT_STATUS_OK;
        }
        if(status == FLY_CHAT_STATUS_OK)
          ChatServSendMsg(pUser, szPacket);
      }
    }
  }
}

/*!------------------------------------------------------------------------------------------------
  Look up the password based on name. Return s NULL or pwd
*///-----------------------------------------------------------------------------------------------
static const char *ServLookupPwd(const char *szName)
{
  flyChatUser_t   *pUser;
  const char      *pszPwd = NULL;

  pUser = FlyChatUserFind(szName);
  if(pUser)
    pszPwd = pUser->szPwd;

  return pszPwd;
}

/*!------------------------------------------------------------------------------------------------
  This is the chat server main loop

  @param  pServer   Contains the entire server state
  @returns  none
*///-----------------------------------------------------------------------------------------------
static int ChatServer(flyChatServer_t *pServer)
{
  char            szPacket[CHAT_PACKET_SIZE];
  void           *hChatSec;
  hFlySockAddr_t  hAddr;
  int             len;
  bool_t          fActivity;
  bool_t          fWorked = TRUE;
  bool_t          fNonBlock;
  int             ret = 1;

  printf("flyserver host %s, port %s, TCP\n", pServer->szHost, pServer->szPort);
  printf("\nWaiting for user commands...\n");

  pServer->hSock = FlySockNew(pServer->szHost, pServer->szPort, pServer->type, FLY_SOCK_SERVER);
  if(pServer->hSock)
    FlySockSetNonBlock(pServer->hSock, TRUE);
  else
  {
    printf("Couldn't listen host %s, port %s\n", pServer->szHost, pServer->szPort);
    fWorked = FALSE;
  }

  if(fWorked)
  {
    FlyChatSecInit(pServer->hSock, ServLookupPwd);
  }

  if(fWorked)
  {
    ret = 0;
    FlyYamlChatSave(FLY_CHAT_YAML_SZ_CHAT_FILE, pServer->szHost, pServer->szPort);

    while(1)
    {
      // look for incoming connections to add
      fActivity = FALSE;
      fNonBlock = TRUE;
      hAddr = FlySockAccept(pServer->hSock, &fNonBlock);
      if(hAddr)
      {
        fActivity = TRUE;
        if(!ConnectionAdd(hAddr))
        {
          printf("Connections full, dropping connection\n");
          FlySockAddrFree(hAddr);
        }
      }

      // process any incoming commands on open connections
      pServer->activeConnection = 0;
      do
      {
        hAddr = ConnectionNextActive(pServer, &hChatSec);
        if(!hAddr)
          len = FLY_SOCK_NO_DATA;
        else
        {
          fActivity = TRUE;
          len = FlyChatSecReceive(hChatSec, hAddr, szPacket, sizeof(szPacket));
        }

        // other end closed connection
        if(len == FLY_SOCK_DISCONNECT)
        {
          printf("connection closed\n");
          ConnectionClose(hAddr);
        }

        else if(len > 0)
          PacketProcess(hChatSec, hAddr, szPacket, len);

      } while(hAddr);

      if(!fActivity)
        FlySleepMs(5);
    }

    ConnectionCloseAll();
    FlySockFree(pServer->hSock);
  }

  return ret;
}

/*-------------------------------------------------------------------------------------------------
  main entry to flychat
//-----------------------------------------------------------------------------------------------*/
int main(int argc, const char *argv[])
{
  flyChatServer_t *pServer;
  char            *pszHost = NULL;
  char            *pszPort = NULL;
  int             ret   = 0;

  // create a server, make it global so it can be accessed by SIGINT
  pServer = ChatServerNew();
  if(!pServer)
  {
    printf("Failed to allocate server\n");
    exit(1);
  }
  ChatServerSet(pServer);

  // make sure we have good random #s
  srandom(time(NULL));

  // load the external .yaml files for initial tlopics and users. Topics MUST be loaded 1st.
  FlyStrCpy(pServer->szHost, CHAT_HOST, sizeof(pServer->szHost));
  FlyStrCpy(pServer->szPort, CHAT_PORT, sizeof(pServer->szPort));
  if(!FlyYamlTopicLoad(FLY_CHAT_YAML_SZ_TOPICS_FILE, pServer->aChatTopics, NumElements(pServer->aChatTopics)))
    ret = 1;
  if(!FlyYamlUserLoad(FLY_CHAT_YAML_SZ_USERS_FILE, pServer->aChatUsers, NumElements(pServer->aChatUsers)))
    ret = 1;
  FlyYamlChatLoad(FLY_CHAT_YAML_SZ_CHAT_FILE, pServer->szHost, pServer->szPort);
  printf("szHost %s, szPort %s\n", pServer->szHost, pServer->szPort);
  printf("\nLoaded Topics:\n");
  FlyChatTopicPrintAll();
  printf("\nLoaded Users:\n");
  FlyChatUserPrintAll();
  if(ret != 0)
    exit(1);

  // parse cmdline and display results, mnust happen AFTER loading YAML files to override them
  if(!ParseCmdline(argc, argv, &pszHost, &pszPort))
    return 1;
  if(pszHost != NULL)
    FlyStrCpy(pServer->szHost, pszHost, sizeof(pServer->szHost));
  if(pszPort != NULL)
    FlyStrCpy(pServer->szPort, pszPort, sizeof(pServer->szPort));

  // handle Ctrl-C
  signal(SIGINT, INThandler);

  pServer->type = strchr(pServer->szHost, ':') ? FLY_SOCK_TYPE_IPV6_TCP : FLY_SOCK_TYPE_IPV4_TCP;
  printf("\nHost %s, port %s, type %u\n", pServer->szHost, pServer->szPort, pServer->type);
  ret = ChatServer(pServer);

  // NOTE: real exit happens on Ctrl-C, which causes SIGINT which goes to INThandler()

  return ret;
}
