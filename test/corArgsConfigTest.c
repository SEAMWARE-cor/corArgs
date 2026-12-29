//
// FILE            corArgsConfigTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "testArgs.h"
#if defined(__linux__)
#include "mocks.h"                      // strdupMock
#endif


COR_TEST(exitOnUsage)
{
  COR_CHECK_INT(corArgsExitOnUsage, true);

  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, "no"),  CorArgsOk);
  COR_CHECK_INT(corArgsExitOnUsage, false);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, "YES"), CorArgsOk);
  COR_CHECK_INT(corArgsExitOnUsage, true);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, "Off"), CorArgsOk);
  COR_CHECK_INT(corArgsExitOnUsage, false);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, "on"),  CorArgsOk);
  COR_CHECK_INT(corArgsExitOnUsage, true);
  COR_CHECK(corArgsErrorGet() == NULL);

  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, "maybe"), CorArgsInvalidConfigItem);
  COR_CHECK_INT(corArgsExitOnUsage, true);
  COR_CHECK_STR(corArgsErrorGet()->description, "maybe");
}


COR_TEST(exitCode)
{
  COR_CHECK_INT(corArgsExitOnUsageExitCode, 0);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsageExitCode, "17"), CorArgsOk);
  COR_CHECK_INT(corArgsExitOnUsageExitCode, 17);
}


COR_TEST(prefix)
{
  char  text[] = "APP";

  COR_CHECK_STR(corArgsPrefix, "");
  COR_CHECK_INT(corArgsConfig(CorArgsPrefix, text), CorArgsOk);
  text[0] = 'x';
  COR_CHECK_STR(corArgsPrefix, "APP");                  // a copy
}


COR_TEST(noValue)
{
  COR_CHECK_INT(corArgsConfig(CorArgsPrefix, NULL),              CorArgsBadParam);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsage, NULL),         CorArgsBadParam);
  COR_CHECK_INT(corArgsConfig(CorArgsExitOnUsageExitCode, NULL), CorArgsBadParam);
  COR_CHECK_STR(corArgsPrefix, "");
}


COR_TEST(noSuchItem)
{
  COR_CHECK_INT(corArgsConfig((CorArgsConfigItem) 77, "x"), CorArgsInvalidConfigItem);
}


#if defined(__linux__)
static char* noMemory(const char* text)
{
  (void) text;
  return NULL;
}

#if defined(__linux__)    // mocks
COR_TEST(outOfMemory)
{
  strdupMock = noMemory;
  COR_CHECK_INT(corArgsConfig(CorArgsPrefix, "APP"), CorArgsOutOfMemory);
  COR_CHECK_STR(corArgsPrefix, "");
}
#endif
#endif  // mocks
