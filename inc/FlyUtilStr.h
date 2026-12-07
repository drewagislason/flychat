/*!************************************************************************************************
  @file FlyUtilStr.h

  @brief  General Fly Utilities for string manipulation and other things.

  Copyright 2022 Drew Gislason

  @defgroup ffly_utils Utils - An API for various utilities that aren't Fly specific.

*///***********************************************************************************************
#ifndef FLY_UTIL_STR_H
#define FLY_UTIL_STR_H

#include <ctype.h>
#include <stdio.h>
#include <limits.h>
#include <time.h>
#include "Fly.h"

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

typedef unsigned char fflyChar_t;
#define FFLY_CHAR_EOF   0xfe   // EOF not in the file buffer, just a return value

typedef enum
{
  IS_ALNUM,     // includes 'a'-'z','A'-'Z','0'-'9' and '_' (C/C++/Python definition)
  IS_SPACE,     // ' ' and '\t'
  IS_LF,        // '\r' and '\n'
  IS_EOF,       // eof
  IS_PUNCT      // anything else
} fflyCharType_t;

fflyCharType_t  FlyCharType(fflyChar_t c);

typedef enum
{
  IS_LOWER_CASE = 0,    // lower
  IS_UPPER_CASE,        // UPPER
  IS_CAMEL_CASE,        // camelCase
  IS_MIXED_CASE,        // MixedCase
  IS_SNAKE_CASE,        // snake_case
  IS_CONSTANT_CASE,     // CONSTANT_CASE
} fflyStrCase_t;

#define FLY_CHAR_DUMP_COLS      16
#define FLY_CHAR_DUMP_LINE_LEN  80 // 00008050  01 02 00 00 00 5f 70 72  69 6e 74 66 00 00 00 00  |....._printf....|

// camelCase, MixedCase, snake_case, UPPER, lower
fflyStrCase_t     FlyStrIsCase      (const char *sz);
size_t            FlyStrToCase      (char *szNew, const char *szOld, size_t maxLen, fflyStrCase_t strCase);

bool_t            FlyIsPrint        (char c);

// various string helper functions
char              FlyStrLastChar    (const char *szStr);
const char       *FlyStrLastCharOf  (const char *szStr, char c);
const char       *FlyStrArgCpy      (char *szDst, const char *szSrc, size_t size);
const char       *FlyStrSkipWhite   (const char *szSrc);
char             *FlyStrTmpBuf      (void);
unsigned          FlyStrTmpBufMaxLen(void);

// ISO 8601 date/time functions
const char       *FlyStrDateTime    (time_t time);
const char       *FlyStrDateTimeCur (void);

// various string filename/path functions
const char       *FlyStrLastSlash   (const char *szFullPath);
const char       *FlyStrPrevSlash   (const char *szFullPath, const char *psz);
bool_t            FlyStrIsFolder    (const char *szPath);
const char       *FlyStrHomeFolder  (void);
const char       *FlyStrHomePath    (const char *szFullPath);
const char       *FlyStrNameOnly    (const char *szFullPath);
const char       *FlyStrNameDirOk   (const char *szFullPath);
const char       *FlyStrExt         (const char *szFilename);
const char       *FlyStrDirOnly     (const char *szFullPath);
const char       *FlyStrDirOnlyHome (const char *szFullPath);
const char       *FlyStrFitName     (const char *szFullPath, unsigned width);
bool_t            FlyStrAppendName  (char *szPath, const char *szName);
const char       *FlyStrExpandTabs  (char *sz, size_t maxLen, unsigned startCol, unsigned tabSize);
size_t            FlyStrWhereDiff   (char *szThis, char *szThat, size_t n);

// mem type things
bool_t            memisfilled       (const void *s, int c, size_t n);
void             *FlyMemRChr        (const void *s, int c, size_t n);
int               FlyMemICmp        (const void *pThis, const void *pThat, size_t len);
size_t            FlyMemRemoveExtraSpaces(char *pData, size_t len);
size_t            FlyMemFindWrap    (const char *pLine, size_t len, size_t wrapWidth);

// str type things
unsigned          FlyStrCpy         (char *szDst, const char *szSrc, unsigned lenLeft);
unsigned          FlyStrCat         (char *szDst, const char *szSrc, unsigned lenLeft);
size_t            FlyStrZCpy        (char *szDst, const char *szSrc, size_t sizeDst);
size_t            FlyStrIns         (char *szDst, size_t offset, size_t sizeDst, const char *szSrc);
int               FlyStrICmp        (const char *sz1, const char *sz2);

// miscellaneous
const char       *FlyWCharToUtf8    (uint16_t c);
unsigned          FlyCharDumpLine   (char *szDst, long addr, const uint8_t *pData, unsigned len);
void              FlyUtilDump       (const void *pData, unsigned len);

// arrays of string pointers
char            **FlyUtilStrArrayCopy   (const char **asz);
void              FlyUtilStrArrayFree   (const char **asz);
int               FlyUtilStrArrayCmp    (const char **aszThis, const char **aszThat);
char            **FlyUtilStrArrayMalloc (size_t numElem, size_t sizeOf);
char             *FlyUtilStrArrayText   (const char **asz);
size_t            FlyUtilStrArrayNumElem(const char **asz);
size_t            FlyUtilStrArraySizeOf (const char **asz);
void              FlyUtilStrArrayPrint  (const char **asz);

#ifdef __cplusplus
  }
#endif

#endif // FLY_UTIL_STR_H
