/*!************************************************************************************************
  @file FlyKey.h

  @ingroup util_keyboard

  @brief  Keyboard input API with idle for other processing

  Copyright 2022 Drew Gislason

  API to get keyboard input while allowing idle processing. It associates key names and keys. It
  converts key sequences into a single key value. For example, left arrow key sequence is 27,91,68
  and is converted to FLY_KEY_LEFT.

*///***********************************************************************************************
#ifndef FLY_KEY_PROMPT_H
#define FLY_KEY_PROMPT_H
#include "FlyKey.h"

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

typedef void * hFlyKeyPrompt_t;

hFlyKeyPrompt_t   FlyKeyPromptNew       (unsigned size, const char *sz);
bool_t            FlyKeyPromptIsPrompt  (hFlyKeyPrompt_t hPrompt);
void              FlyKeyPromptFree      (hFlyKeyPrompt_t hPrompt);
int               FlyKeyPromptFeed      (hFlyKeyPrompt_t hPrompt, flyKey_t c);
char *            FlyKeyPromptGets      (hFlyKeyPrompt_t hPrompt);
unsigned          FlyKeyPromptSize      (hFlyKeyPrompt_t hPrompt);
unsigned          FlyKeyPromptLen       (hFlyKeyPrompt_t hPrompt);
void              FlyKeyPromptClear     (hFlyKeyPrompt_t hPrompt);
void              FlyKeyPromptRedraw    (hFlyKeyPrompt_t hPrompt);

#ifdef __cplusplus
  }
#endif

#endif // FLY_KEY_PROMPT_H
