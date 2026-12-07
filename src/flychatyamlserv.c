/*!************************************************************************************************
  @file     flychatyamlserv.c
  @ingroup  flychat

  @brief Server YAML needs.

  Copyright 2022 Drew Gislason
*///***********************************************************************************************
#include "flychat.h"

unsigned FlyStrCpy(char *szDst, const char *szSrc, unsigned lenLeft);

static bool_t _YamlGetLine(char *szLine, unsigned size, FILE *fp)
{
  bool_t    fWorked = FALSE;
  char     *psz;

  if(fgets(szLine, size, fp))
  {
    szLine[size - 1] = '\0';
    psz = strchr(szLine, '\n');
    if(psz)
      *psz = '\0';

    // printf("szLine `%s`\n", szLine);
    fWorked = TRUE;
  }

  return fWorked;
}

/*!------------------------------------------------------------------------------------------------
  Save users to a YAML file

  @param    szFilename    a filename to save to
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlUserSave(const char *szFilename, const flyChatUser_t *pUser, unsigned size)
{
  unsigned          i, j;
  FILE             *fp;

  // can't write to file, give up
  fp = fopen(szFilename, "w");
  if(!fp)
    return FALSE;

  fprintf(fp, "ChatUsers:\n");

  for(i = 0; i < size; ++i)
  {
    if(strlen(pUser->szName))
    {
      fprintf(fp, "  %s:\n", pUser->szName);
      if(strlen(pUser->szPwd))
        fprintf(fp, "    pwd: %s\n", pUser->szPwd);
      if(strlen(pUser->szDescription))
        fprintf(fp, "    description: %s\n", pUser->szDescription);
      fprintf(fp, "    admin: %s\n", pUser->fAdmin ? "TRUE" : "FALSE");
      if(pUser->nFollowing)
      {
        fprintf(fp, "    following:\n");
        for(j = 0; j < pUser->nFollowing; ++j)
          fprintf(fp, "      - %s\n", &pUser->ppFollowing[j]->szTopic[1]);
      }
    }
    ++pUser;
  }

  fclose(fp);
  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Save topics to a YAML file

  @param    szFilename    a filename to save to
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlTopicSave(const char *szFilename, const flyChatTopic_t *pTopic, unsigned size)
{
  unsigned          i;
  FILE             *fp;

  // can't write to file, give up
  fp = fopen(szFilename, "w");
  if(!fp)
    return FALSE;

  fprintf(fp, "ChatTopics:\n");

  for(i = 0; i < size; ++i)
  {
    if(strlen(pTopic->szTopic))
    {
      fprintf(fp, "  %s:\n", &pTopic->szTopic[1]);
      if(strlen(pTopic->szPwd))
        fprintf(fp, "    pwd: %s\n", pTopic->szPwd);
      if(strlen(pTopic->szDescription))
        fprintf(fp, "    description: %s\n", pTopic->szDescription);
    }
    ++pTopic;
  }

  fclose(fp);
  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Save topics to a YAML file

  @param    szFilename    a filename to load from
  @param    pUsers        pointer to array of users to fill in
  @param    size          number of elements in array
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlUserLoad(const char *szFilename, flyChatUser_t *aUsers, unsigned size)
{
  flyChatUser_t    *pUser = NULL;
  flyChatTopic_t   *pTopic;
  FILE             *fp;
  char              szLine[CHAT_PACKET_SIZE];
  char              szTopic[CHAT_NAME_SIZE];
  char             *psz;
  unsigned          n;
  unsigned          i = 0;
  bool_t            fWorked   = TRUE;
  bool_t            fFirstTime = TRUE;
  char              szTrue[]  = "TRUE";
  char              szPwd[]           = "    pwd: ";
  char              szDescription[]   = "    description: ";
  char              szAdmin[]         = "    admin: ";
  char              szFollowingItem[] = "      - ";

  // can't write to file, give up
  fp = fopen(szFilename, "r");
  if(!fp)
    fWorked = FALSE;

  // clear out array for loading
  memset(aUsers, 0, size * sizeof(flyChatUser_t));

  // verify it's a ChatUsers: YAML file
  if(!_YamlGetLine(szLine, sizeof(szLine), fp) || (strcmp(szLine, "ChatUsers:") != 0))
    fWorked = FALSE;

  pUser = aUsers;
  while(fWorked && _YamlGetLine(szLine, sizeof(szLine), fp))
  {
    // topic items
    if(strncmp(szLine, szFollowingItem, strlen(szFollowingItem)) == 0)
    {
      szTopic[0] = '#';
      n = strlen(szFollowingItem);
      FlyStrCpy(&szTopic[1], &szLine[n], sizeof(szTopic) - 1);

      pTopic = FlyChatTopicFind(szTopic);
      if(pTopic)
      {
        pUser->ppFollowing[pUser->nFollowing] = pTopic;
        ++pUser->nFollowing;
      }
    }

    // admin or not
    else if(pUser && strncmp(szLine, szAdmin, strlen(szAdmin)) == 0)
    {
      n = strlen(szAdmin);
      if(strncmp(&szLine[n], szTrue, strlen(szTrue)) == 0)
        pUser->fAdmin = TRUE;
    }

    // description
    else if(pUser && strncmp(szLine, szDescription, strlen(szDescription)) == 0)
    {
      n = strlen(szDescription);
      FlyStrCpy(pUser->szDescription, &szLine[n], sizeof(pUser->szDescription) - n);
    }

    // pwd
    else if(pUser && strncmp(szLine, szPwd, strlen(szPwd)) == 0)
    {
      n = strlen(szPwd);
      FlyStrCpy(pUser->szPwd, &szLine[n], sizeof(pUser->szPwd) - n);
    }

    // new user
    else
    {
      psz = strchr(szLine, ':');
      if(psz && (szLine[0] == ' ') && (szLine[1] == ' ') && (szLine[2] > ' ' && szLine[2] <= '~'))
      {
        if(i >= size)
          break;

        if(!fFirstTime)
          ++pUser;
        fFirstTime = FALSE;

        ++i;

        n = (unsigned)(psz - &szLine[2]);
        // printf("n %u, %s\n", n, &szLine[2]);
        strncpy(pUser->szName, &szLine[2], n);
        // printf("i %u, pUser->szName %s\n", i, pUser->szName);
      }
    }
  }

  fclose(fp);
  return TRUE;
}

/*!------------------------------------------------------------------------------------------------
  Load topics from a YAML file

  ```
  ChatTopics:
  admin:
    description: administrators
  all:
    description: everyone
  birds:
    description: anything to do with birds
  hidden:
    pwd: pwd
    description: password protected
  ```

  @param    szFilename    a filename to save to
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlTopicLoad(const char *szFilename, flyChatTopic_t *aTopics, unsigned size)
{
  flyChatTopic_t   *pTopic;
  FILE             *fp;
  char              szLine[CHAT_PACKET_SIZE];
  char             *psz;
  unsigned          n;
  bool_t            fWorked   = TRUE;
  bool_t            fFirstTime = TRUE;
  char              szTopic[]        = "  ";
  char              szPwd[]           = "    pwd: ";
  char              szDescription[]   = "    description: ";

  // can't write to file, give up
  fp = fopen(szFilename, "r");
  if(!fp)
    fWorked = FALSE;

  // printf("FlyYamlTopicLoad(%s, %p, %u)\n", szFilename, aTopics, size);

  // clear out array for loading
  memset(aTopics, 0, size * sizeof(flyChatTopic_t));

  // veriofy it's a ChatUsers: YAML file
  if(!_YamlGetLine(szLine, sizeof(szLine), fp) || (strcmp(szLine, "ChatTopics:") != 0))
    fWorked = FALSE;

  pTopic = aTopics;
  while(fWorked && _YamlGetLine(szLine, sizeof(szLine), fp))
  {
    // description
    if(strncmp(szLine, szDescription, strlen(szDescription)) == 0)
    {
      n = strlen(szDescription);
      FlyStrCpy(pTopic->szDescription, &szLine[n], sizeof(pTopic->szDescription) - n);
    }

    // pwd
    else if(strncmp(szLine, szPwd, strlen(szPwd)) == 0)
    {
      n = strlen(szPwd);
      FlyStrCpy(pTopic->szPwd, &szLine[n], sizeof(pTopic->szPwd) - n);
    }

    // new topic
    else if(strncmp(szLine, szTopic, strlen(szTopic)) == 0)
    {
      psz = strchr(szLine, ':');
      if(psz)
      {
        if(!fFirstTime)
          ++pTopic;
        fFirstTime = FALSE;
        n = strlen(szTopic);
        pTopic->szTopic[0] = '#';
        strncpy(&pTopic->szTopic[1], &szLine[n], (unsigned)(psz - &szLine[n]));
      }
    }
  }

  fclose(fp);
  return TRUE;
}

#if 0  // UNIT TEST

static flyChatTopic_t     _aChatTopics[5];
static flyChatUser_t      _aChatUsers[4];

// simulating reading a YAML file
static flyChatTopic_t   _aInitTopics[] =
{
  { "#admin",  "",    "administrators" },
  { "#all",    "",    "everyone" },
  { "#birds",  "",    "anything to do with birds" },
  { "#hidden", "pwd", "password protected" }
};
static flyChatTopic_t * _aInitFollowingA[] = { &_aChatTopics[0], &_aChatTopics[1], &_aChatTopics[2], &_aChatTopics[3] };
static flyChatTopic_t * _aInitFollowingB[] = { &_aChatTopics[1], &_aChatTopics[2], &_aChatTopics[3] };
static flyChatTopic_t * _aInitFollowingC[] = { &_aChatTopics[1] };
static flyChatUser_t    _aInitUsers[] =
{
  { "drew",   "portimer", "a really cool guy", TRUE, },
  { "alicia", "cats", "an excellent wife, who can find?", FALSE, },
  { "elanor", "dogs", "daughter extraordinaire", FALSE, }
};

void _InitThings(void)
{
  unsigned          i, j, n;
  flyChatUser_t    *pUser;
  flyChatTopic_t  **ppTopic;

  // initialize topics
  memcpy(_aChatTopics, _aInitTopics, sizeof(_aInitTopics));

  // initialize users
  pUser = _aChatUsers;
  for(i = 0; i < NumElements(_aInitUsers); ++i)
  {
    memcpy(pUser, &_aInitUsers[i], sizeof(flyChatUser_t));
    if(i == 0)
    {
      n = NumElements(_aInitFollowingA);
      ppTopic = _aInitFollowingA;
    }
    else if(i == 1)
    {
      n = NumElements(_aInitFollowingB);
      ppTopic = _aInitFollowingB;
    }
    else if(i == 2)
    {
      n = NumElements(_aInitFollowingC);
      ppTopic = _aInitFollowingC;
    }

    pUser->nFollowing = n;
    for(j = 0; j < n; ++j)
      pUser->ppFollowing[j] = ppTopic[j];
    ++pUser;
  }
}

flyChatUser_t * FlyChatUserArray(unsigned *pSize)
{
  *pSize = NumElements(_aChatUsers);
  return _aChatUsers;
}

flyChatTopic_t * FlyChatTopicArray(unsigned *pSize)
{
  *pSize = NumElements(_aChatTopics);
  return _aChatTopics;
}

flyChatTopic_t * FlyChatTopicFind(const char *szTopic)
{
  flyChatTopic_t *pTopic = NULL;
  unsigned        i;

  for(i = 0; i < NumElements(_aChatTopics); ++i)
  {
    if(strcmp(_aChatTopics[i].szTopic, szTopic) == 0)
    {
      pTopic = &_aChatTopics[i];
      break;
    }
  }

  return pTopic;
}

unsigned FlyStrCpy(char *szDst, const char *szSrc, unsigned lenLeft)
{
  unsigned  len;

  // copy as much of the source string as we can into dst
  if(lenLeft)
  {
    // adjust len so the '\0' will stay within sizeof(szDst[])
    len = strlen(szSrc);
    if(len > lenLeft -1)
    {
      len = lenLeft - 1;
      lenLeft = 0;
    }
    else
      lenLeft -= len;

    if(len)
      strncpy(szDst, szSrc, len);
    szDst[len] = '\0';
  }

  return lenLeft;
}

void FlyChatTopicPrint(void)
{
  unsigned    i;

  for(i = 0; i < NumElements(_aChatTopics); ++i)
  {
    if(strlen(_aChatTopics[i].szTopic))
    {
      printf("%s ", _aChatTopics[i].szTopic);
      if(strlen(_aChatTopics[i].szPwd))
        printf("(%s)", _aChatTopics[i].szPwd);
      printf("%s\n", _aChatTopics[i].szDescription);
    }
  }
}

void FlyChatUserPrint(flyChatUser_t *pUser)
{
  unsigned    i;
  
  if(pUser == NULL)
  {
    for(i = 0; i < NumElements(_aChatUsers); ++i)
    {
      pUser = &_aChatUsers[i];
      if(strlen(pUser->szName))
        FlyChatUserPrint(pUser);
    }
  }

  // print a single user
  else
  {
    printf("%s%s %s - following: ", pUser->szName, pUser->fAdmin ? "(a)" : "", pUser->szDescription);
    for(i = 0; i < pUser->nFollowing; ++i)
      printf("%s%s", i > 0 ? ", " : "", pUser->ppFollowing[i]->szTopic);
    printf("\n");
  }
}

int main(void)
{
  bool_t  fWorked = TRUE;

  _InitThings();

  printf("\nTopics:\n");
  FlyChatTopicPrint();
  printf("\nUsers:\n");
  FlyChatUserPrint(NULL);

  printf("\n ------- saving YAML files ------- \n");

  if(!FlyYamlUserSave("flyusers.yaml"))
  {
    printf("Failed to write flyusers.yaml\n");
    fWorked = FALSE;
  }

  if(!FlyYamlTopicSave("flytopics.yaml"))
  {
    printf("Failed to write flytopics.yaml\n");
    fWorked = FALSE;
  }

  printf("%s\n", fWorked ? "saved" : "failed");

  printf("\n ------ Loading YAML Files ------ \n");

  memset(_aChatTopics, 0, sizeof(_aChatTopics));
  memset(_aChatUsers, 0, sizeof(_aChatUsers));

  if(!FlyYamlTopicLoad("flytopics.yaml", _aChatTopics, NumElements(_aChatTopics)))
  {
    printf("Failed to load flytopics.yaml\n");
    fWorked = FALSE;
  }

  printf("\nTopics:\n");
  FlyChatTopicPrint();

  printf("\nLoading flyusers.yaml");
  if(!FlyYamlUserLoad("flyusers.yaml", _aChatUsers, NumElements(_aChatUsers)))
  {
    printf("Failed to load flyusers.yaml\n");
    fWorked = FALSE;
  }

  printf("\nUsers:\n");
  FlyChatUserPrint(NULL);

  printf("%s\n", fWorked ? "saved" : "failed");


  return fWorked ? 0 : 1;
}

#endif     // UNIT TEST
