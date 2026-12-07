/*!************************************************************************************************
  @file     flychat.h
  @defgroup  flychat - A simple chat text-only that works with flyserver

  Copyright 2022 Drew Gislason

  # flychat

  See flychat.md

  This command-line app is a simple text-only chat client. It works with flyserver, which must be
  run either on a local network or exposed to the internet with a URL or fixed IP address. By
  default the port used is 4242, but this can be selected by the server.

  flychat was written to test out a C network framework. Someday, it may be written in Rust, Go
  Javascript, Python or some other more web-worthy language, and include more features and better
  security.

  It has not been tested on large scale (and probably won't work at scale). However, a few hundred
  or even thousand users should work fine.

  * Secure Sign-in with username, password
  * Allows any number of clients (usernames) or topics
  * All packets are encrypted
  * Supports TCP with either IPv6 or IPv4
  * Supports concept of an administor vs a normal user
  * For now, all messages are limited to ascii and 128 bytes
  * Compiles for macOs, Linux, Windows WSL for command-line terminal

  ## Overview and Commands

  Messages are sent to the last topic you chose. By default, this is the #all topic, which goes to
  all users. For now, messages are ephemeral: they only send out to those logged-in at the time,
  and there is no history.

  Topics determine who the chat text goes to. A user can follow any number of topics. Creating a topic is simple: 
  Create
  any topics you like. Topics are case insensitive.

  All commands begin with ':' and have no spaces after the colon.

  If you want a private topic then include a password when creating the topic. This ensures only
  those with the password can read the messages.

  Command    | Priv  | Parameter(s)              | Description
  ---------- | ----- | ------------------------- | -----------
  :login     | all   | username pwd              | logs in
  :msg       | all   | [#topic] message          | send message. Implied if no command
  :whoami    | all   | n/a                       | Returns username, privelege
  :setpwd    | all   | oldPwd newPwd             | Sets the password to a new password
  :newtopic  | all   | #topic description [:pwd] | create a topic, with optional private password
  :topic     | all   | #topic                    | set topic as default
  :following | all   |                           | list topics you are following
  :follow    | all   | #topic [:pwd]             | follow a topic
  :unfollow  | all   | #topic                    | stop following a topic
  :topics    | all   | [filter]                  | find topics you might want to follow
  :uisers    | all   | [filter]                  | find user to chat with

  ## Advanced Topics

  The administrator is the 1st user to sign in. By changing the YAML file on the server's system,
  others can be assigned admin status. This means flychat is only as secure as your server.

  Only admins can add users. Without modification, this is not suitable for a self-signup chat.

  Admin commands are:

  Command    | Priv  | Parameter(s)              | Description
  ---------- | ----- | ------------------------- | -----------
  :create    | admin | username pwd priv         | creates a client with password and privelege
  :remove    | admin | username                  | removes a client
  :killtopic | admin | topic                     | deletes a topic

  ## Packet Format

  The over-the-air packet uses AES-256-bit encryption and looks like the following. The encryption
  key is compiled into flychat

  packet format user,command,message

*///***********************************************************************************************
#ifndef FLY_CHAT_H
#define FLY_CHAT_H

#include "FlySocket.h"

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

#ifndef CHAT_HOST
  #define CHAT_HOST             "127.0.0.1"
#endif

#ifndef CHAT_PORT
  #define CHAT_PORT             "4242"
#endif

#define CHAT_PORT_SIZE          6   // 45452

#ifndef CHAT_MSG_SIZE
  #define CHAT_MSG_SIZE         142 // max user message size
#endif

#ifndef CHAT_CMD_SIZE
  #define CHAT_CMD_SIZE         12  // max :cmd size, (11 chars + NUL)
#endif

#ifndef CHAT_NAME_SIZE
  #define CHAT_NAME_SIZE        32  // for both usernames and topic names
#endif

#ifndef CHAT_PWD_SIZE
  #define CHAT_PWD_SIZE         32  // max password szie
#endif

#ifndef CHAT_CMD_SIZE
  #define CHAT_CMD_SIZE         16
#endif

#define CHAT_PACKET_SIZE        (CHAT_NAME_SIZE + CHAT_CMD_SIZE + CHAT_MSG_SIZE)

#define CHAT_SEC_NONCE_SIZE     16  // 4294967295,\0
#define CHAT_SEC_HDR_SIZE       (CHAT_NAME_SIZE + CHAT_SEC_NONCE_SIZE)
#define CHAT_SEC_PACKET_SIZE    (24 + CHAT_SEC_HDR_SIZE + CHAT_PACKET_SIZE)

#ifndef CHAT_TOPICS_MAX
 #define CHAT_TOPICS_MAX        32
#endif

#ifndef CHAT_USER_MAX
 #define CHAT_USER_MAX          32
#endif

#ifndef CHAT_CONNECTION_MAX
 #define CHAT_CONNECTION_MAX    32
#endif

#define CHAT_SZ_STATUS_OK           "200 OK"
#define CHAT_SZ_STATUS_NOT_FOUND    "404 NOT FOUND"
#define CHAT_SZ_STATUS_FULL         "507 INSUFFICIENT STORAGE"

typedef struct
{
  char      szTopic[CHAT_NAME_SIZE];
  char      szPwd[CHAT_PWD_SIZE];
  char      szDescription[CHAT_MSG_SIZE];
} flyChatTopic_t;

typedef struct
{
  char              szName[CHAT_NAME_SIZE];
  char              szPwd[CHAT_PWD_SIZE];
  char              szDescription[CHAT_MSG_SIZE];
  char              szLastMsg[CHAT_PACKET_SIZE];
  bool_t            fAdmin;
  unsigned          nFollowing;
  flyChatTopic_t   *ppFollowing[CHAT_TOPICS_MAX];
} flyChatUser_t;

typedef enum
{
  FLY_CHAT_STATUS_OK = 0,     // standard user,:cmd,200 OK
  FLY_CHAT_STATUS_NOT_FOUND,  // standard user,:cmd,404 NOT FOUND
  FLY_CHAT_STATUS_FULL,       // standard user,:cmd,404 NOT FOUND
  FLY_CHAT_STATUS_AS_IS,      // command filled out packet
  FLY_CHAT_STATUS_SILENT      // don't reply
} flyChatStatus_t;

typedef flyChatStatus_t (*pfnFlyChatCmd_t)(flyChatUser_t *pUser, char *szOut, const char *szContent);

typedef struct
{
  const char       *szCmd;
  pfnFlyChatCmd_t   pfnCmd;
  const char       *szParms;
  const char       *szDescription;
} flyChatCmd_t;

extern bool_t   m_fVerbose;

// generally useful commands for both client and server
const char       *FlyChatUserCmdParse     (char *szName, char *szCmd, const char *szPacket);
const char       *FlyChatTopicGet         (char *szTopic, const char *pszContent);
void              FlyChatCmdPrint         (bool_t fAdmin);
flyChatCmd_t     *FlyShatCmdGet           (const char *szCmd);
bool_t            FlyChatCmdIsCmd         (const char *szCmd);
bool_t            FlyChatCmdIsAdmin       (const char *szCmd);
pfnFlyChatCmd_t   FlyChatCmdGetFn         (const char *szCmd);

// server only helper functions
flyChatUser_t    *FlyChatUserArray        (unsigned *pMaxUsers);
flyChatUser_t    *FlyChatUserFind         (const char *szName);
flyChatUser_t    *FlyChatUserCreate       (const char *szName, const char *szPwd, bool_t fAdmin, const char *szDescription);
flyChatUser_t    *FlyChatUserRemove       (const char *szName);
bool_t            FlyChatUserFollow       (flyChatUser_t *pUser, const char *szTopic, const char *szPwd);
bool_t            FlyChatUserIsFollowing  (flyChatUser_t *pUser, const char *szTopic);
bool_t            FlyChatUserUnfollow     (flyChatUser_t *pUser, const char *szTopic);
bool_t            FlyChatUserKillTopic    (const char *szTopic);
bool_t            FlyChatUserIsOnline     (const flyChatUser_t *pUser);
void              FlyChatUserPrint        (flyChatUser_t *pUser);
void              FlyChatUserPrintAll     (void);
unsigned          FlyChatUserWidth        (void);

flyChatTopic_t   *FlyChatTopicArray       (unsigned *pMaxTopics);
flyChatTopic_t   *FlyChatTopicFind        (const char *szTopic);
flyChatStatus_t   FlyChatTopicAdd         (const char *szTopic, const char *szPwd, const char *szDescription);
void              FlyChatTopicPrintAll    (void);
unsigned          FlyChatTopicWidth       (void);

hFlySockAddr_t    FlyChatConnectionGetAddr(const flyChatUser_t *pUser, void **phChatSec);
bool_t            FlyChatServerSaveYaml   (void);

typedef const char * (*pfnChatSecPwdGet_t)(const char *szName);
void              FlyChatSecInit          (hFlySock_t hSock, pfnChatSecPwdGet_t pfnPwdGet);
void *            FlyChatSecNew           (void);
bool_t            FlyChatSecIsSec         (const void *hChatSec);
void              FlyChatSecFree          (void *hChatSec);
void              FlyChatSecUserSet       (void *hChatSec, const char *szName);
void              FlyChatSecPwdSet        (void *hChatSec, const char *szPwd);
void              FlyChatSecNonceSet      (void *hChatSec, const char *szNonce);
void              FlyChatSecNonceNew      (void *hChatSec);
int               FlyChatSecSend          (void *hChatSec, hFlySockAddr_t hAddr, const void *pData, int len);
int               FlyChatSecReceive       (void *hChatSec, hFlySockAddr_t hAddr, void *pData, int maxLen);

#define FLY_CHAT_YAML_SZ_TOPICS_FILE  "flytopics.yaml"
#define FLY_CHAT_YAML_SZ_USERS_FILE   "flyusers.yaml"
#define FLY_CHAT_YAML_SZ_CHAT_FILE    "flychat.yaml"

bool_t            FlyYamlTopicLoad        (const char *szFilename, flyChatTopic_t *pTopics, unsigned size);
bool_t            FlyYamlTopicSave        (const char *szFilename, const flyChatTopic_t *pTopics, unsigned size);
bool_t            FlyYamlUserLoad         (const char *szFilename, flyChatUser_t *pUsers, unsigned size);
bool_t            FlyYamlUserSave         (const char *szFilename, const flyChatUser_t *pUsers, unsigned size);
bool_t            FlyYamlChatLoad         (const char *szFilename, char *pszHost, char *pszPort);
bool_t            FlyYamlChatSave         (const char *szFilename, const char *pszHost, const char *pszPort);

// command prototypes
bool_t          FlyChatCmdIsValidName     (const char *szName);
flyChatStatus_t ChatCmdLogin      (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdMsg        (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdWhoAmI     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdSetPwd     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdSetDesc    (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdNewTopic   (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdFollowing  (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdFollow     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdUnfollow   (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdTopics     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdUsers      (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdCreate     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdRemove     (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdKillTopic  (flyChatUser_t *pUser, char *szOut, const char *szContent);
flyChatStatus_t ChatCmdSave       (flyChatUser_t *pUser, char *szOut, const char *szContent);

#ifdef __cplusplus
  }
#endif

#endif // FLY_CHAT_H
