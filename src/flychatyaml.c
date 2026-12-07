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

    printf("szLine `%s`\n", szLine);
    fWorked = TRUE;
  }

  return fWorked;
}

/*!------------------------------------------------------------------------------------------------
  Save chat server info from a YAML file

    ChatServer:
      host: 192.168.1.102
      port: 4242

  @param    szFilename    a filename to save to
  @param    pszHost       a pointer to a buffer to recieve host (FLY_SOCK_ADDRSTRLEN in size)
  @param    pszPort       a pointer to a buffer to receive port (CHAT_PORT_SIZE bytes in size)
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlChatLoad(const char *szFilename, char *pszHost, char *pszPort)
{
  FILE             *fp;
  char              szLine[CHAT_PACKET_SIZE];
  unsigned          n;
  bool_t            fWorked     = FALSE;
  const char        szHost[]    = "  host: ";
  const char        szPort[]    = "  port: ";

  // can't write to file, give up
  fp = fopen(szFilename, "r");
  if(fp)
  {
    // verify it's a ChatServer: YAML file
    if(_YamlGetLine(szLine, sizeof(szLine), fp) && (strcmp(szLine, "ChatServer:") == 0))
    {
      while(_YamlGetLine(szLine, sizeof(szLine), fp))
      {
        // addr
        if(strncmp(szLine, szHost, strlen(szHost)) == 0)
        {
          n = strlen(szHost);
          FlyStrCpy(pszHost, &szLine[n], FLY_SOCK_ADDRSTRLEN);
          fWorked = TRUE;
        }

        // port
        else if(strncmp(szLine, szPort, strlen(szPort)) == 0)
        {
          n = strlen(szPort);
          FlyStrCpy(pszPort, &szLine[n], CHAT_PORT_SIZE);
          fWorked = TRUE;
        }
      }
    }
  }

  fclose(fp);
  return fWorked;
}


/*!------------------------------------------------------------------------------------------------
  Save chat server info to a YAML file

    ChatServer:
      host: 192.168.1.102
      port: 4242

  @param    szFilename    a filename to save to
  @param    pszHost       a pointer to a buffer to recieve host (FLY_SOCK_ADDRSTRLEN in size)
  @param    pszPort       a pointer to a buffer to receive port (6 bytes in size)
  @returns  TRUE if worked, FALSE if not
*///-----------------------------------------------------------------------------------------------
bool_t FlyYamlChatSave(const char *szFilename, const char *pszHost, const char *pszPort)
{
  FILE             *fp;

  // can't write to file, give up
  fp = fopen(szFilename, "w");
  if(!fp)
    return FALSE;

  fprintf(fp, "ChatServer:\n");
  fprintf(fp, "  host: %s\n", pszHost);
  fprintf(fp, "  port: %s\n", pszPort);

  fclose(fp);
  return TRUE;
}
