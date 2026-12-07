/*!************************************************************************************************
  @file FlyUtils.h

  @brief  General Utilities for file handling.

  Copyright 2022 Drew Gislason

  @defgroup ned_utils Fly Utils - An API for various utilities that aren't Fly specific.

*///***********************************************************************************************
#ifndef FLY_UTIL_FILE_H
#define FLY_UTIL_FILE_H

#include <stdio.h>
#include <limits.h>
#include <time.h>
#include "Fly.h"

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

// used for navigating files and folders
typedef struct
{
  unsigned              sanchk;
  bool_t                fIsDir;
  bool_t                fIsModified;    // modified outside editor
  bool_t                fRdOnly;
  time_t                modTime;
  char                  szFullPath[PATH_MAX];
} sFlyFileInfo_t;

// for dealing with files (see also getenv() and getcwd()
char *        FlyFileRead           (const char *szFilename);
bool_t        FlyLibFileFullPath    (char *szFullPath, const char *szPartialPath);
bool_t        FlyLibParentPath      (char *szPath);
bool_t        FlyFileExists         (const char *szPath);
bool_t        FlyFileInfoGet        (sFlyFileInfo_t *pInfo, const char *szPath);
bool_t        FlyFileFindInPath     (char *szPath, unsigned maxSize, const char *szBaseName, bool_t cwdFirst);
bool_t        FlyFileFindInFolder   (char *szPath, unsigned maxSize, const char *szBaseName, const char *szBaseFolder);
void          FlyFileGetHomeFolder  (char *szPath, unsigned maxSize);
bool_t        FlyFileExpandHome     (char *szPath, unsigned maxSize);
bool_t        FlyFileReduceHome     (char *szPath);
void          FlyFileGetCwd         (char *szPath, unsigned maxSize);

// for iterating through a file/folder trees/lists
void *        FlyFileListNew        (const char *pszWildPath);
bool_t        FlyFileIsList         (void *hList);
void          FlyFileListFree       (void *hList);
unsigned      FlyFileListLen        (void *hList);
const char *  FlyFileListGetName    (void *hList, unsigned i);
unsigned      FlyFileListLenEx      (void *hList);
const char *  FlyFileListGetNameEx  (void *hList, unsigned i);

// for iterating through tabbed complete of a partial file/pathname like "Doc" tab -> "Documents/" or "
void *        FlyTabCompleteNew     (unsigned maxSize);
bool_t        FlyTabComplete        (char *szPath, void *hTabComplete);
bool_t        FlyTabCompleteRewind  (void *hTabComplete);
void          FlyTabCompleteFree    (void *hTabComplete);

#ifdef __cplusplus
  }
#endif

#endif // FLY_UTIL_FILE_H
