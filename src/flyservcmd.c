/*!************************************************************************************************
  @file     flyservcmd.c
  @ingroup  flychat

  @brief commands for the flyserver.

  Copyright 2022 Drew Gislason
*///***********************************************************************************************
#include "flychat.h"
#include "FlyUtilStr.h"
#include "FlyTime.h"

/*!------------------------------------------------------------------------------------------------
  :login  Logs in the user  
  TODO: how to deal with multiple log-ins to same user?

  in:  user2,:login,user2 pwd
  out: user2,:login,200 OK
  out: user2,:login,404 NOT FOUND
  out: user2,:admin,200 OK

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdLogin(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  const char       *psz;
  flyChatUser_t    *pUser2;
  char              szName[CHAT_NAME_SIZE];
  char              szPwd[CHAT_PWD_SIZE];
  unsigned          lenLeft;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  // extract username, pwd from content
  psz = FlyStrArgCpy(szName, szContent, sizeof(szName));
  FlyStrArgCpy(szPwd, psz, sizeof(szPwd));

  // does the user exist and is the pwd OK?
  lenLeft = CHAT_PACKET_SIZE;
  pUser2 = FlyChatUserFind(szName);
  if(pUser2 && (strcmp(pUser2->szPwd, szPwd) == 0))
  {
    // creaete response message
    lenLeft = FlyStrCpy(szOut, pUser2->szName, lenLeft);
    if(pUser2->fAdmin)
      lenLeft = FlyStrCat(szOut, ",:admin,", lenLeft);
    else
      lenLeft = FlyStrCat(szOut, ",:login,", lenLeft);
    lenLeft = FlyStrCat(szOut, CHAT_SZ_STATUS_OK, lenLeft);
    status = FLY_CHAT_STATUS_AS_IS;
  }

  // no response to login with bad username or password
  else
    status = FLY_CHAT_STATUS_SILENT;

  return status;
}

/*!------------------------------------------------------------------------------------------------
  The :msg command verifies the #topic or @user is OK. The string returned is for the sender of
  the message, as the message itself goes to another @user or a #topic. Empty messages are not
  sent.

  in:  user,:msg,{#topic} some text

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdMsg(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  flyChatTopic_t   *pTopic;
  flyChatUser_t    *pUser2;
  char              szTopic[CHAT_NAME_SIZE];
  char              szMsg2[CHAT_PACKET_SIZE];
  const char       *psz;
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  bool_t            fTopicOk  = FALSE;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  unsigned          lenLeft;

  // #topic message: if message part blank, then don't send
  psz = FlyStrArgCpy(szTopic, szContent, sizeof(szTopic));
  if(*psz == '\0')
    status = FLY_CHAT_STATUS_NOT_FOUND;

  // is this topic found and followed by user?
  else if(szTopic[0] == '#')
  {
    pTopic = FlyChatTopicFind(szTopic);
    if(pTopic)
    {
      if((FlyStrICmp(szTopic, "#admin") == 0) || FlyChatUserIsFollowing(pUser, szTopic))
        fTopicOk = TRUE;
    }
  }

  // sending to a user, does that user exist?
  else if(szTopic[0] == '@')
  {
    pUser2 = FlyChatUserFind(&szTopic[1]);
    if(pUser2)
      fTopicOk = TRUE;
  }

  // @user was found or #topic found and followed
  if(fTopicOk)
  {
    // message will be sent. Simply send back a 200 OK to sender
    status = FLY_CHAT_STATUS_OK;

    // send back message to sender that recipient is offline
    if((szTopic[0] == '@') && !FlyChatUserIsOnline(pUser2))
    {
      hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
      if(hAddr)
      {
        lenLeft = FlyStrCpy(szMsg2, pUser->szName, CHAT_PACKET_SIZE);
        lenLeft = FlyStrCat(szMsg2, ",:msg,", lenLeft);
        snprintf(&szMsg2[strlen(szMsg2)], lenLeft, "%s is offline", szTopic);
        FlyChatSecSend(hChatSec, hAddr, (void *)szMsg2, strlen(szMsg2) + 1);
      }
      status = FLY_CHAT_STATUS_OK;
    }
  }
  else
    status = FLY_CHAT_STATUS_NOT_FOUND;

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :whoami command, returns info about user. Example:

  user,:whoami,user(admin) description

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdWhoAmI(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  unsigned          lenLeft;
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
  if(hAddr)
  {
    // create the message with each topic
    lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
    lenLeft = FlyStrCat(szOut, ",:whoami,@", lenLeft);
    lenLeft = FlyStrCat(szOut, pUser->szName, lenLeft);
    lenLeft = FlyStrCat(szOut, ": ", lenLeft);
    FlyStrCat(szOut, pUser->szDescription, lenLeft);

    // send it out (and wait a bit so we don't overwelm receiver
    if(m_fVerbose)
    {
      FlyChatUserPrint(pUser);
      printf("ChatCmdWhoAmI: sending %s\n", szOut);
    }
    FlyChatSecSend(hChatSec, hAddr, (void *)szOut, strlen(szOut) + 1);
    status = FLY_CHAT_STATUS_OK;
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :setpwd

  user,:setpwd,oldpwd newpwd

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdSetPwd(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szOldPwd[CHAT_PWD_SIZE];
  char              szNewPwd[CHAT_PWD_SIZE];
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  const char       *psz;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  unsigned          lenLeft;

  psz = FlyStrArgCpy(szOldPwd, szContent, sizeof(szOldPwd));
  FlyStrArgCpy(szNewPwd, psz, sizeof(szNewPwd));
  if((strcmp(pUser->szPwd, szOldPwd) == 0) && strlen(szNewPwd))
  {
    hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
    if(hAddr)
    {
      // send 200 OK on new pwd
      lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
      lenLeft = FlyStrCat(szOut, ",:setpwd,", lenLeft);
      FlyStrCat(szOut, CHAT_SZ_STATUS_OK, lenLeft);
      FlyChatSecSend(hChatSec, hAddr, (void *)szOut, strlen(szOut) + 1);

      // only adjust password to new one AFTER sending response
      strcpy(pUser->szPwd, szNewPwd);
      FlyChatSecPwdSet(hChatSec, szNewPwd);

      status = FLY_CHAT_STATUS_SILENT;
    }
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :setdesc

  user,:setdesc,description

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdSetDesc(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  FlyStrCpy(pUser->szDescription, szContent, CHAT_MSG_SIZE);
  return FLY_CHAT_STATUS_OK;
}

/*!------------------------------------------------------------------------------------------------
  :newtopic

  user,:newtopic,#topic {:pwd} description

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdNewTopic(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szTopic[CHAT_NAME_SIZE];
  char              szPwd[CHAT_PWD_SIZE];
  const char       *pszDescription;
  flyChatStatus_t   status;

  // get #topic, optional pwd and description
  szPwd[0] = '\0';
  pszDescription = FlyStrArgCpy(szTopic, szContent, sizeof(szTopic));
  if(*pszDescription == ':')
    pszDescription = FlyStrArgCpy(szPwd, pszDescription, sizeof(szPwd));

#if 1 // FLY_DEBUG
  printf(":newtopic #topic: %s, pwd: %s, desccription %s, content %s\n", szTopic, szPwd, pszDescription, szContent);
#endif

  // automatically follow if user created topic
  status = FlyChatTopicAdd(szTopic, szPwd, pszDescription);
  if(status == FLY_CHAT_STATUS_OK)
    status = FlyChatUserFollow(pUser, szTopic, szPwd);

#if FLY_DEBUG
  printf("User:\n");
  FlyChatUserPrint(pUser);
  printf("\nTopics:\n");
  FlyChatTopicPrintAll();
#endif

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :follow

  user,:follow,#topic {pwd}

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdFollow(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szTopic[CHAT_NAME_SIZE];
  char              szPwd[CHAT_PWD_SIZE];
  const char       *psz;
  flyChatStatus_t   status;

  // #topic message: if message part blank, then don't send
  psz = FlyStrArgCpy(szTopic, szContent, sizeof(szTopic));
  FlyStrArgCpy(szPwd, psz, sizeof(szPwd));

  status = FlyChatUserFollow(pUser, szTopic, szPwd);
 
#if FLY_DEBUG
  FlyChatUserPrint(pUser);
#endif

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :unfollow

  user,:unfollow,#topic

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdUnfollow(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szTopic[CHAT_NAME_SIZE];
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  // unfollow the topic
  FlyStrArgCpy(szTopic, szContent, sizeof(szTopic));
  if(FlyChatUserUnfollow(pUser, szTopic))
    status = FLY_CHAT_STATUS_OK;

#if FLY_DEBUG
  FlyChatUserPrint(pUser);
#endif

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :following, list all the topics the user is following, along with their descriptions

  in:  user,:following,{filter}
  out: user,:following,topic1 description 1
       user,:following,topic2 description 2

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdFollowing(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  flyChatTopic_t   *pTopic;
  unsigned          i, w;
  unsigned          lenLeft;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
  if(hAddr)
  {
    w = FlyChatTopicWidth();
    for(i = 0; i < pUser->nFollowing; ++i)
    {
      // create the message with each topic
      lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
      lenLeft = FlyStrCat(szOut, ",:following,", lenLeft);
      pTopic = pUser->ppFollowing[i];
      snprintf(&szOut[strlen(szOut)], lenLeft, "%-*s %s%s", w, pTopic->szTopic,
          *pTopic->szPwd ? "(*)" : "", pTopic->szDescription);

      // send it out (and wait a bit so we don't overwelm receiver
      if(m_fVerbose)
        printf("ChatCmdFollowing: sending %s\n", szOut);
      FlyChatSecSend(hChatSec, hAddr, (void *)szOut, strlen(szOut) + 1);
    }
    status = FLY_CHAT_STATUS_OK;
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :topics, find a topic you may want to follow. Filter is can insensitive and can match anything in
  the topic name or description.

  user,:topics,{filter}

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdTopics(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  flyChatTopic_t   *pTopic;
  char              szFilter[CHAT_MSG_SIZE];
  unsigned          i, w;
  unsigned          maxTopics;
  unsigned          lenLeft;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  bool_t            fFilterMatch;

  hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
  if(hAddr)
  {
    w = FlyChatTopicWidth();
    pTopic = FlyChatTopicArray(&maxTopics);
    FlyStrArgCpy(szFilter, szContent, sizeof(szFilter));

    for(i = 0; i < maxTopics; ++i)
    {
      fFilterMatch = FALSE;

      // only check matching if topic entry is valid
      if(strlen(pTopic->szTopic))
      {
        // always matches if no filter
        if(strlen(szFilter) == 0)
        {
          fFilterMatch = TRUE;
        }
        // filter checks both topic and description
        else
        {
          if(strcasestr(pTopic->szTopic, szFilter) || strcasestr(pTopic->szDescription, szFilter))
            fFilterMatch = TRUE;
        }
      }

       // found a match
      if(fFilterMatch)
      {
        lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
        lenLeft = FlyStrCat(szOut, ",:topics,", lenLeft);
        snprintf(&szOut[strlen(szOut)], lenLeft, "%-*s %s%s", w, pTopic->szTopic,
            *pTopic->szPwd ? "(*)" : "", pTopic->szDescription);
#if FLY_DEBUG
        printf("ChatCmdTopics: sending %s\n", szOut);
#endif
        FlyChatSecSend(hChatSec, hAddr, szOut, strlen(szOut) + 1);
      }

      ++pTopic;
    }

    status = FLY_CHAT_STATUS_OK;
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :users, list all users or users that match the filter

  in:  user,:users,{filter}
  out: 

  @param  pUser       valid user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdUsers(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  hFlySockAddr_t    hAddr;
  void             *hChatSec;
  flyChatUser_t    *pUser2;
  char              szFilter[CHAT_MSG_SIZE];
  unsigned          i, w;
  unsigned          maxUsers = 0;
  unsigned          lenLeft;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  bool_t            fFilterMatch;
  bool_t            fOnline;

  hAddr = FlyChatConnectionGetAddr(pUser, &hChatSec);
  if(hAddr)
  {
    w       = FlyChatUserWidth();
    pUser2  = FlyChatUserArray(&maxUsers);
    FlyStrArgCpy(szFilter, szContent, sizeof(szFilter));

    for(i = 0; i < maxUsers; ++i)
    {
      fFilterMatch = FALSE;

      // only check matching if user entry is valid
      if(strlen(pUser2->szName))
      {
        // always matches if no filter
        if(strlen(szFilter) == 0)
        {
          fFilterMatch = TRUE;
        }
        // filter checks both username and description
        else
        {
          if(strcasestr(pUser2->szName, szFilter) || strcasestr(pUser2->szDescription, szFilter))
            fFilterMatch = TRUE;
        }
      }

      if(fFilterMatch)
      {
        // create the message with each topic
        fOnline = FlyChatUserIsOnline(pUser2);
        lenLeft = FlyStrCpy(szOut, pUser->szName, CHAT_PACKET_SIZE);
        lenLeft = FlyStrCat(szOut, ",:users,", lenLeft);
        snprintf(&szOut[strlen(szOut)], lenLeft, "@%-*s%s - %s", w, pUser2->szName,
          fOnline ? " (online)" : "", pUser2->szDescription);
        szOut[CHAT_PACKET_SIZE - 1] = '\0';

        if(m_fVerbose)
          printf("ChatCmdUsers: sending %s\n", szOut);

        FlyChatSecSend(hChatSec, hAddr, szOut, strlen(szOut) + 1);
      }
      ++pUser2;
    }
    status = FLY_CHAT_STATUS_OK;
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :create, create a user

  user,:create,username pwd {:a} description

  @param  pUser       valid admin user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdCreate(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szName[CHAT_NAME_SIZE];
  char              szPwd[CHAT_PWD_SIZE];
  bool_t            fAdmin = FALSE;
  const char       *pszDescription;
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  if(pUser->fAdmin)
  {
    pszDescription = FlyStrArgCpy(szName, szContent, sizeof(szName));
    pszDescription = FlyStrArgCpy(szPwd, pszDescription, sizeof(szPwd));
    if(*pszDescription == ':' || pszDescription[1] == 'a')
    {
      fAdmin = TRUE;
      pszDescription = FlyStrArgCpy(NULL, pszDescription, CHAT_NAME_SIZE);
    }

    if(FlyChatUserCreate(szName, szPwd, fAdmin, pszDescription))
      status = FLY_CHAT_STATUS_OK;
  }

#if FLY_DEBUG
  printf("\nUsers:\n");
  FlyChatUserPrintAll();
#endif

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :remove, admin command to remove a user. Cannot remove self

  user,:remove,username

  @param  pUser       valid admin user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdRemove(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szName[CHAT_NAME_SIZE];
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;
  flyChatUser_t    *pUser2;

  // must be admin to execute this command
  if(pUser->fAdmin)
  {
    // cannot remove self
    FlyStrArgCpy(szName, szContent, sizeof(szName));
    pUser2 = FlyChatUserFind(szName);
    if(pUser2 && pUser2 != pUser)
    {
      // NOTE: will also send a :logout to the user if online
      pUser2 = FlyChatUserRemove(szName);
      status = FLY_CHAT_STATUS_OK;
    }
  }

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :killtopic

  user,:killtopic,#topic

  @param  pUser       valid admin user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdKillTopic(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  char              szTopic[CHAT_NAME_SIZE];
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  // kill #topic if admin and topic found
  FlyStrArgCpy(szTopic, szContent, sizeof(szTopic));
  if(pUser->fAdmin && FlyChatUserKillTopic(szTopic))
    status = FLY_CHAT_STATUS_OK;

  // BUGBUG:
  printf("\nUsers:\n");
  FlyChatUserPrintAll();
  printf("\nTopics:\n");
  FlyChatTopicPrintAll();

  return status;
}

/*!------------------------------------------------------------------------------------------------
  :save, saves the topics and users to a YAML file, restored upon running flyserver

  user,:save,

  @param  pUser       valid admin user
  @param  szOut       output string (only valid if FLY_CHAT_STATUS_AS_IS)
  @param  szContent   contents of the messager after user,:cmd,
  @returns  status, FLY_CHAT_STATUS_OK, etc...
*///-----------------------------------------------------------------------------------------------
flyChatStatus_t ChatCmdSave(flyChatUser_t *pUser, char *szOut, const char *szContent)
{
  flyChatStatus_t   status = FLY_CHAT_STATUS_NOT_FOUND;

  (void)szOut;
  (void)szContent;

  printf("trying to save yaml files from user %s, admin %u\n", pUser->szName, pUser->fAdmin);

  if(pUser->fAdmin)
  {
    if(FlyChatServerSaveYaml())
      status = FLY_CHAT_STATUS_OK;
  }

  return status;
}
