/*!************************************************************************************************
  @file     flycmd.c
  @ingroup  flychat

  @brief common command handling across both server and client

  Copyright 2022 Drew Gislason
*///***********************************************************************************************
#include "flychat.h"
#include "FlyUtilStr.h"

static flyChatCmd_t _aChatCmd[] =
{
  // user commands
  { ":login",     ChatCmdLogin,     "username pwd",               "logs user into the server" },
  { ":msg",       ChatCmdMsg,       "{#topic} message",           "send message" },
  { ":whoami",    ChatCmdWhoAmI,    "",                           "describes logged in user" },
  { ":setpwd",    ChatCmdSetPwd,    "oldPwd newPwd",              "sets a new password" },
  { ":setdesc",   ChatCmdSetDesc,   "description",                "set a new description for user" },
  { ":newtopic",  ChatCmdNewTopic,  "#topic {:pwd} description",  "create a #topic, with optional password" },
  { ":following", ChatCmdFollowing, "",                           "list #topics you are following" },
  { ":follow",    ChatCmdFollow,    "#topic {pwd}",               "follow a #topic, may need password" },
  { ":unfollow",  ChatCmdUnfollow,  "#topic",                     "stop following a #topic" },
  { ":topics",    ChatCmdTopics,    "{filter}",                   "find #topics you might want to follow" },
  { ":users",     ChatCmdUsers,     "{filter}",                   "find @users you might want to chat with" },

  // admin commands
  { ":create",    ChatCmdCreate,    "username pwd {:a} description", "creates a user" },
  { ":remove",    ChatCmdRemove,    "username",                   "removes a user" },
  { ":killtopic", ChatCmdKillTopic, "#topic",                     "deletes a topic" },
  { ":save",      ChatCmdSave,      "",                           "saves user and topic YAML files" }
};

/*!------------------------------------------------------------------------------------------------
  Returns TRUE if this is a valid name or not

  @param  szName      asciiz name
  @returns  TRUE if valid, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatCmdIsValidName(const char *szName)
{
  return ((strlen(szName) < CHAT_NAME_SIZE) && (strchr(szName, ' ') == NULL) && strchr(szName, ',') == NULL) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Process the incoming packet. May update state.

  @param  len         length of packet
  @param  szReceive   received packet
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatCmdPrint(bool_t fAdmin)
{
  flyChatCmd_t   *pChatCmd;
  unsigned        i;
  unsigned        w1, w2, w3;

  // determine column widths
  w1 = w2 = w3 = 0;
  pChatCmd = &_aChatCmd[0];
  for(i = 0; i < NumElements(_aChatCmd); ++i)
  {
    // this and the rest are all admin commands. Don't print unless we want to
    if(!fAdmin && FlyChatCmdIsAdmin(pChatCmd->szCmd))
      break;

    if(strlen(pChatCmd->szCmd) > w1)
      w1 = strlen(pChatCmd->szCmd);
    if(strlen(pChatCmd->szParms) > w2)
      w2 = strlen(pChatCmd->szParms);
    if(strlen(pChatCmd->szDescription) > w3)
      w3 = strlen(pChatCmd->szDescription);
    ++pChatCmd;
  }

  // print the columns
  pChatCmd = &_aChatCmd[0];
  for(i = 0; i < NumElements(_aChatCmd); ++i)
  {
    // this and the rest are all admin commands. Don't print unless we want to
    if(!fAdmin && FlyChatCmdIsAdmin(pChatCmd->szCmd))
      break;

    printf("%-*s %-*s %-*s\n", w1, pChatCmd->szCmd, w2, pChatCmd->szParms, w3, pChatCmd->szDescription);
    ++pChatCmd;
  }
}

/*!------------------------------------------------------------------------------------------------
  Is there a matching command? Note that szCmd can be part of a long string.

  @param  szCmd    examples: ":login" or ":login username pwd"
  @returns  NULL if not found, otherwise chat cmd function
*///-----------------------------------------------------------------------------------------------
pfnFlyChatCmd_t FlyChatCmdGetFn(const char *szCmd)
{
  unsigned          i;
  pfnFlyChatCmd_t   pfnCmd = NULL;
  flyChatCmd_t     *pChatCmd;

  pChatCmd = &_aChatCmd[0];
  for(i = 0; i < NumElements(_aChatCmd); ++i)
  {
    if(strcmp(pChatCmd->szCmd, szCmd) == 0)
    {
      pfnCmd = pChatCmd->pfnCmd;
      break;
    }
    ++pChatCmd;
  }

  return pfnCmd;
}

/*!------------------------------------------------------------------------------------------------
  does this command require admin priveleges?

  @param  szCmd
  @returns  TRUE if need admin, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatCmdIsAdmin(const char *szCmd)
{
  unsigned          i;
  flyChatCmd_t     *pChatCmd;
  bool_t            fAdmin = FALSE;
  bool_t            fFound = FALSE;

  pChatCmd = &_aChatCmd[0];
  for(i = 0; i < NumElements(_aChatCmd); ++i)
  {
    if(strcmp(pChatCmd->szCmd, ":create") == 0)
      fAdmin = TRUE;
    if(strcmp(pChatCmd->szCmd, szCmd) == 0)
    {
      fFound = TRUE;
      break;
    }
    ++pChatCmd;
  }

  return (fFound && fAdmin) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Process the incoming packet. May update state.

  @param  len         length of packet
  @param  szReceive   received packet
  @returns  none
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatCmdIsCmd(const char *szCmd)
{
  return (FlyChatCmdGetFn(szCmd) != NULL) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Parse user,:cmd,content from incoming packet into separate fields

  @param  szUser      must be CHAT_NAME_SIZE
  @param  szCmd       must be CHAT_CMD_SIZE
  @param  szPacket    incoming packet
  @returns  ptr to content, or NULL if malformed packet
*///-----------------------------------------------------------------------------------------------
const char * FlyChatUserCmdParse(char *szName, char *szCmd, const char *szPacket)
{
  const char   *psz;
  const char   *pszEnd;
  const char   *pszContent = NULL;
  unsigned      n;

  // get the username
  szName[0] = szCmd[0]= '\0';
  psz = strchr(szPacket, ',');
  if(psz)
  {
    n = (unsigned)(psz - szPacket);
    if(n >= CHAT_NAME_SIZE)
      n = CHAT_NAME_SIZE - 1;
    strncpy(szName, szPacket, n);
    szName[n] = '\0';
    psz += 1;
  }

  // get the command (only if valid user)
  if(psz)
  {
    // look for comma after :cmd
    pszEnd = strchr(psz, ',');
    if(pszEnd)
    {
      n = (unsigned)(pszEnd - psz);
      if(n >= CHAT_CMD_SIZE)
        n = CHAT_CMD_SIZE - 1;
      strncpy(szCmd, psz, n);
      szCmd[n] = '\0';
      pszContent = pszEnd + 1;
    }
  }  

  return pszContent;
}

/*!------------------------------------------------------------------------------------------------
  Copies #topic or @username from content, and returns the next arg after that. Does not affect
  szTopic if pszContent doesn't start with a #topic or @username.

  @param  szTopic       must be CHAT_NAME_SIZE, filled in with topic, if any
  @param  pszContent    points to content part of message.
  @returns ptr to content, or NULL if malformed packet
*///-----------------------------------------------------------------------------------------------
const char * FlyChatTopicGet(char *szTopic, const char *pszContent)
{
  // @username or #topic
  if(*pszContent == '@' || *pszContent == '#')
    pszContent = FlyStrArgCpy(szTopic, pszContent, CHAT_NAME_SIZE);

  return pszContent;
}
