//
// FILE            CorArgsErrorTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "testArgs.h"
#if defined(__linux__)
#include "mocks.h"                      // callocMock
#endif


COR_TEST(theLastFirst)
{
  COR_CHECK(corArgsErrorGet() == NULL);

  corArgsErrorPush("a.c", 7, "f", "--one", 2, CorArgsBadParam, "first");
  corArgsErrorPush("b.c", 8, "g", "--two", 0, CorArgsNameTaken, "second");

  CorArgsError* eP = corArgsErrorGet();

  COR_CHECK_STR(eP->fileName, "b.c");
  COR_CHECK_INT(eP->lineNo, 8);
  COR_CHECK_STR(eP->funcName, "g");
  COR_CHECK_STR(eP->optionName, "--two");
  COR_CHECK_INT(eP->errNo, 0);
  COR_CHECK_INT(eP->status, CorArgsNameTaken);
  COR_CHECK_STR(eP->description, "second");

  eP = eP->next;
  COR_CHECK_STR(eP->fileName, "a.c");
  COR_CHECK_INT(eP->errNo, 2);
  COR_CHECK_STR(eP->description, "first");
  COR_CHECK(eP->next == NULL);
}


COR_TEST(theMacro)
{
  corLibLogFunction = testLog;                                          // this file's: its testLast
  errno             = 5;
  CORARGS_ERROR_PUSH("--x", CorArgsInvalidValue, "why");

  COR_CHECK_STR(testLast, "CorArgs Error invalid value for option '--x': why");
  COR_CHECK_STR(corArgsErrorGet()->funcName, "theMacro");
  COR_CHECK_INT(corArgsErrorGet()->errNo, 5);
  COR_CHECK_INT(corArgsErrorGet()->status, CorArgsInvalidValue);
}


#if defined(__linux__)
static void* noMemory(size_t n, size_t size)
{
  (void) n; (void) size;
  return NULL;
}

#if defined(__linux__)    // mocks
COR_TEST(outOfMemory)
{
  corLibLogFunction = testLog;
  callocMock        = noMemory;
  corArgsErrorPush("a.c", 7, "f", "--one", 2, CorArgsBadParam, "first");
  COR_CHECK(corArgsErrorGet() == NULL);
  COR_CHECK_STR(testLast, "Out Of Memory");
}
#endif
#endif  // mocks
