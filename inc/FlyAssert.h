/*!************************************************************************************************
  @file FlyAssert.h

  Copyright 2022 Drew Gislason

  @brief Assert mechansim

*///***********************************************************************************************
#ifndef FLY_ASSERT_H
#define FLY_ASSERT_H

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  extern "C" {
#endif

#ifndef FLY_DEBUG_LEVEL
 #define FLY_DEBUG_LEVEL   0
#endif

// allow user function to be called upon assert failure
typedef int (*pfnFlyAssert_t)(const char *szExpr, const char *szFile, const char *szFunc, unsigned line);
void FlyAssertSetExit(pfnFlyAssert_t pfnAssert);

// assert and errors
void       FlyError(const char *szExpr, const char *szFile, const char *szFunc, unsigned line);
#define    FlyAssert(expr)          ((expr) ? (void)0 : FlyError(#expr, __FILE__, __func__, __LINE__))
#define    FlyAssertFail(msg)       FlyError(#msg, __FILE__, __func__, __LINE__)
#if FLY_DEBUG_LEVEL >= 1
  #define  FlyAssertDbg(expr)       ((expr) ? (void)0 : FlyError(#expr, __FILE__, __func__, __LINE__))
  #define  FlyAssertDbgFail(msg)    FlyError(#msg, __FILE__, __func__, __LINE__)
#else
  #define  FlyAssertDbg(expr)
  #define  FlyAssertDbgFail(msg)
#endif

// allows source to be compiled with gcc or g++ compilers
#ifdef __cplusplus
  {}
#endif

#endif // FLY_ASSERT_H
