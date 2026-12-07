/*!************************************************************************************************
  @ingroup  flychat
  @file     flychatsec.c

  @brief Security functions for flyserver and flychat

  Copyright 2022 Drew Gislason

  See flychat.md for description of security packets.

*///***********************************************************************************************
#include "FlySec.h"
#include "FlyUtilStr.h"
#include "flychat.h"

#define FLYCHATSEC_SANCHK   236
typedef struct
{
  unsigned            sanchk;
  hSec_t              hSec;       // handle to secure stream
  char                szName[CHAT_NAME_SIZE];
  bool_t              fNeedPwd;
} flyChatSec_t;

hFlySock_t          m_hSock;
pfnChatSecPwdGet_t  m_pfnPwdGet;
bool_t              m_fVerbose;

/*!------------------------------------------------------------------------------------------------
  Some system wide variables

  @param    hSock         handle to socket to send/receive
  @param    pfnProcHdr    function to process header for incoming packets
  @returns  handle to flyChatSec_t structure
*///-----------------------------------------------------------------------------------------------
void FlyChatSecInit(hFlySock_t hSock, pfnChatSecPwdGet_t pfnPwdGet)
{
  m_hSock     = hSock;
  m_pfnPwdGet = pfnPwdGet;
}

/*!------------------------------------------------------------------------------------------------
  Create a security structure to make sending/receiving secure packets easier

  @param    hSock         handle to socket to send/receive
  @param    pfnProcHdr    function to process header for incoming packets
  @returns  handle to flyChatSec_t structure
*///-----------------------------------------------------------------------------------------------
void * FlyChatSecNew(void)
{
  flyChatSec_t  *pChatSec = NULL;

  pChatSec = malloc(sizeof(*pChatSec));
  if(pChatSec)
  {
    memset(pChatSec, 0, sizeof(*pChatSec));
    pChatSec->sanchk      = FLYCHATSEC_SANCHK;
    pChatSec->hSec        = FlySecNew(CHAT_SEC_PACKET_SIZE);
    pChatSec->fNeedPwd    = TRUE;
  }

  return pChatSec;
}

/*!------------------------------------------------------------------------------------------------
  Note: uses FlySec() under the hood. Could use something else.

  @param    hChatSec      handle to struct created by FlyChatSecNew()
  @param    pfnProcHdr    function to process header for incoming packets
  @returns  handle to flyChatSec_t structure
*///-----------------------------------------------------------------------------------------------
bool_t FlyChatSecIsSec(const void *hChatSec)
{
  const flyChatSec_t  *pChatSec = hChatSec;
  return (pChatSec && pChatSec->sanchk == FLYCHATSEC_SANCHK) ? TRUE : FALSE;
}

/*!------------------------------------------------------------------------------------------------
  Free the chat sec object

  @param    hChatSec      handle to struct created by FlyChatSecNew()
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatSecFree(void *hChatSec)
{
  flyChatSec_t  *pChatSec = hChatSec;

  if(FlyChatSecIsSec(hChatSec))
  {
    FlySecFree(pChatSec->hSec);
    memset(pChatSec, 0, sizeof(*pChatSec));
    free(pChatSec);
  }  
}

/*!------------------------------------------------------------------------------------------------
  Set username into the object created by FlyChatSecNew()

  @param    hChatSec      handle to struct created by FlyChatSecNew()
  @param    szName        asciiz name
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatSecUserSet(void *hChatSec, const char *szName)
{
  flyChatSec_t  *pChatSec = hChatSec;

  if(FlyChatSecIsSec(hChatSec))
    FlyStrCpy(pChatSec->szName, szName, sizeof(pChatSec->szName));
}

/*!------------------------------------------------------------------------------------------------
  Set key from password

  @param    hChatSec     handle to struct created by FlyChatSecNew()
  @param    szPwd        asciiz pwd
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatSecPwdSet(void *hChatSec, const char *szPwd)
{
  flyChatSec_t  *pChatSec = hChatSec;

  if(FlyChatSecIsSec(hChatSec))
    FlySecKeySet(pChatSec->hSec, szPwd, strlen(szPwd) + 1);
}

/*!------------------------------------------------------------------------------------------------
  Make nonce a random new #

  @param    hChatSec     handle to struct created by FlyChatSecNew()
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatSecNonceNew(void *hChatSec)
{
  flyChatSec_t   *pChatSec = hChatSec;

  if(FlyChatSecIsSec(hChatSec))
    FlySecNonceNew(pChatSec->hSec);
}

/*!------------------------------------------------------------------------------------------------
  Set the nonce to the received value

  @param    hChatSec     handle to struct created by FlyChatSecNew()
  @param    szNonce      nonce
  @returns  none
*///-----------------------------------------------------------------------------------------------
void FlyChatSecNonceSet(void *hChatSec, const char *szNonce)
{
  flyChatSec_t   *pChatSec = hChatSec;
  long            nonce;

  if(FlyChatSecIsSec(hChatSec))
  {
    sscanf(szNonce, "%ld", &nonce);
    FlySecNonceSet(pChatSec->hSec, nonce);
  }
}

/*-------------------------------------------------------------------------------------------------
  Internal function processes header "name,nonce,". Example "drew,1392142,". Sets security material
  based on username and nonce. Name might need to be looked up

  param    hSec       handle to struct created by FlySecNew()
  param    pHdr       ptr to header
  param    hdrLen     length of header
  param    pAuxData   pChatSec
  returns  TRUE if header OK (and security
-------------------------------------------------------------------------------------------------*/
bool_t ChatSecProcessHdr(hSec_t hSec, const void *pHdr, unsigned hdrLen, void *pAuxData)
{
  flyChatSec_t   *pChatSec    = pAuxData;
  bool_t          fHdrOk      = FALSE;
  char            szNonce[CHAT_SEC_NONCE_SIZE];
  const char     *psz;
  const char     *pszName     = NULL;
  const char     *pszNonce    = NULL;
  const char     *pszPwd      = NULL;
  long            nonce       = 0;
  unsigned        nameLen;
  unsigned        nonceLen;

  // pattern "username,nonce,"
  pszName = pHdr;
  if(hdrLen > 1 && pszName && *pszName != ',' && *pszName > ' ' && *pszName <= '~')
    pszNonce = memchr(pszName, ',', hdrLen);
  if(pszNonce)
  {
    // name too long? invalid
    nameLen = (unsigned)(pszNonce - pszName);
    if(nameLen >= sizeof(pChatSec->szName))
      pszNonce = NULL;

    // name looks OK
    else
    {
      if(strncmp(pChatSec->szName, pHdr, nameLen) != 0)
      {
        memcpy(pChatSec->szName, pHdr, nameLen);
        pChatSec->szName[nameLen] = '\0';
        pChatSec->fNeedPwd = TRUE;
      }
      hdrLen -= (nameLen + 1);
      ++pszNonce;
    }
  }

  // verify nonce is OK
  if(pszNonce && hdrLen > 1)
  {
    psz = memchr(pszNonce, ',', hdrLen);
    nonceLen = (unsigned)(psz - pszNonce);
    if(psz && isdigit(*pszNonce) && nonceLen < sizeof(szNonce))
    {
      // set nonce variable from string
      memcpy(szNonce, pszNonce, nonceLen);
      szNonce[nonceLen] = '\0';
      sscanf(szNonce, "%ld", &nonce);
      fHdrOk = TRUE;
    }
  }

  // header is "name,nonce,", now use it to set security material
  // only set name if user needs to lookup password from name
  // otherwise, password is fixed
  if(fHdrOk && pChatSec->fNeedPwd && m_pfnPwdGet)
  {
    pszPwd = m_pfnPwdGet(pChatSec->szName);
    if(pszPwd)
    {
      FlySecKeySet(hSec, pszPwd, strlen(pszPwd) + 1);
      pChatSec->fNeedPwd = FALSE;
    }
    else
      fHdrOk = FALSE;
  }

  if(fHdrOk)
    FlySecNonceSet(hSec, nonce);

  return fHdrOk;
}

/*-------------------------------------------------------------------------------------------------
  Check that string is asciiz, and at least 1 char in length

  param    psz      presumably asciiz string
  param    maxLen   maximum length string can be
  param    hdrLen    length of header
  returns  TRUE if header OK (and security
-------------------------------------------------------------------------------------------------*/
static bool_t ChatSecIsAsciiz(const uint8_t *psz, unsigned maxLen)
{
  unsigned  i;
  bool_t    fIsAscii = TRUE;

  for(i = 0; i < maxLen; ++i)
  {
    if(i && *psz == '\0')
      break;
    else if(*psz < ' ' || *psz > '~')
    {
      fIsAscii = FALSE;
      break;
    }
  }

  return fIsAscii;
}

/*!------------------------------------------------------------------------------------------------
  Check to receive a secure packet. Returns only the decrypted data portion. The security material
  is absorbed. Handles stream input.

  Returns:
  1-n                   received a packet with data length 1-n
  FLY_SOCK_DISCONNECT   other side disconnected
  FLY_SOCK_ERR          some kind of socket error
  FLY_SOCK_NO_DATA      a full packet hasn't been received yet

  @param    hChatSec    handle to struct created by FlyChatSecNew()
  @param    hAddr       socket to receive from
  @param    pData       buffer to hold data
  @param    maxLen      maximum length to receive
  @returns  length of received decrypted data
*///-----------------------------------------------------------------------------------------------
int FlyChatSecReceive(void *hChatSec, hFlySockAddr_t hAddr, void *pData, int maxLen)
{
  flyChatSec_t   *pChatSec    = hChatSec;
  int             len         = FLY_SOCK_NO_DATA;
  unsigned        dataLen;
  uint8_t         aBuf[CHAT_SEC_PACKET_SIZE];
  bool_t          fFed;

  if(FlyChatSecIsSec(hChatSec))
  {
    // there may be something in stream (e.g. multiple packets), try to decode 1st
    // code returns 1-n if successfully decoded a packet
    dataLen = FlySecDecode(pChatSec->hSec, pData, ChatSecProcessHdr, pChatSec);
    if(dataLen != FLY_SEC_NO_DATA)
    {
      if(m_fVerbose)
      {
        printf("decoded dataLen %u: `%s`, streamLen %u, pStream %p, pStream %02x\n", dataLen, (char *)pData,
          FlySecStreamLen(pChatSec->hSec), FlySecStreamPtr(pChatSec->hSec), *FlySecStreamPtr(pChatSec->hSec));
      }
      // should never happen, but...
      // verify packet is asciiz. If not, then something went wrong with decryption so throw it out
      if(!ChatSecIsAsciiz(pData, dataLen))
      {
        printf("ALERT! packet failed to decrypt properly (bad key?)\n");
        FlyUtilDump(pData, dataLen);
        len = FLY_SOCK_NO_DATA;
      }
      else
        len = (int)dataLen;
    }

    if(len == FLY_SOCK_NO_DATA)
    {
      maxLen = FlySecStreamLeft(pChatSec->hSec);
      if(maxLen > sizeof(aBuf))
        maxLen = sizeof(aBuf);
      len = FlySockReceive(m_hSock, hAddr, aBuf, maxLen);
      if(len > 0)
      {
        if(m_fVerbose)
        {
          printf("FlySockReceive(len %d, maxLen %d)\n", len, maxLen);
          FlyUtilDump(aBuf, len);
        }
        fFed = FlySecStreamFeed(pChatSec->hSec, aBuf, (unsigned)len);
        if(!fFed)
        {
          printf("ALERT! FlySecStreamFeed failed! %d bytes\n", len);
          FlyUtilDump(FlySecStreamPtr(pChatSec->hSec), FlySecStreamLen(pChatSec->hSec));
        }
        len = FLY_SOCK_NO_DATA;
      }
    }
  }

  return len;
}

/*!------------------------------------------------------------------------------------------------
  Send a secure packet

  @param    hChatSec     handle to struct created by FlyChatSecNew()
  @returns  total # of bytes sent (including security headers), or -1 of error
*///-----------------------------------------------------------------------------------------------
int FlyChatSecSend(void *hChatSec, hFlySockAddr_t hAddr, const void *pData, int len)
{
  uint8_t         aOut[CHAT_SEC_PACKET_SIZE];
  char            szHdr[CHAT_SEC_HDR_SIZE];
  flyChatSec_t   *pChatSec    = hChatSec;
  unsigned        hdrLen;

  if(FlyChatSecIsSec(hChatSec))
  {
    hdrLen = snprintf(szHdr, sizeof(szHdr), "%s,%ld,", pChatSec->szName, FlySecNonceGet(pChatSec->hSec));
    len = (int)FlySecEncode(pChatSec->hSec, aOut, szHdr, hdrLen, pData, (unsigned)len);
    if(len)
    {
      len = FlySockSend(m_hSock, hAddr, aOut, len);
      if(m_fVerbose)
      {
        printf("FlySockSend(len %d)\n", len);
        FlyUtilDump(aOut, len);
      }      
    }
  }
  return len;
}
