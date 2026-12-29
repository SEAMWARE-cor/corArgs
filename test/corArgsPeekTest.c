//
// FILE            corArgsPeekTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "testArgs.h"


static int   port;
static bool  flag;
static char* name;

static CorArg vec[] =
{
  { "--port", "-p", CorArgInt,    &port, CorArgOpt, _vp 1, CORARGS_NL, CORARGS_NL, "port" },
  CORARGS_SEPARATOR("Heading"),
  { "--flag", NULL, CorArgBool,   &flag, CorArgOpt, NULL,  NULL,       NULL,       "flag" },
  { NULL,     "-n", CorArgString, &name, CorArgOpt, NULL,  NULL,       NULL,       "only a short name" },
  CORARGS_END
};

#define PEEK(option, ...)                                                                          \
  corArgsPeek(sizeof((char*[]) { "prog", __VA_ARGS__ }) / sizeof(char*), (char*[]) { "prog", __VA_ARGS__ }, vec, option)


COR_TEST(aValue)
{
  COR_CHECK_STR(PEEK("--port", "--port", "7"), "7");
  COR_CHECK_STR(PEEK("--port", "-p", "7"),     "7");
  COR_CHECK_STR(PEEK("-p", "--port", "7"),     "7");
  COR_CHECK_STR(PEEK("-p", "--flag", "-p", "8"), "8");
  COR_CHECK_STR(PEEK("--port", "--flag"),      NULL);
  COR_CHECK(corArgsErrorGet() == NULL);
}


COR_TEST(aBool)
{
  COR_CHECK_STR(PEEK("--flag", "-p", "1", "--flag"), "SET");
  COR_CHECK_STR(PEEK("--flag", "-p", "1"),           NULL);
}


COR_TEST(aBuiltin)
{
  COR_CHECK_STR(PEEK("--usage",   "-u"),        "SET");
  COR_CHECK_STR(PEEK("-u",        "--usage"),   "SET");
  COR_CHECK_STR(PEEK("-v",        "--verbose"), "SET");
  COR_CHECK_STR(PEEK("--verbose", "-u"),        NULL);
}


COR_TEST(onlyAShortName)
{
  COR_CHECK_STR(PEEK("-n", "--port", "1", "-n", "x"), "x");
  COR_CHECK_STR(PEEK("-n", "--port", "1"),            NULL);
  COR_CHECK(corArgsErrorGet() == NULL);
  COR_CHECK_STR(PEEK("-n", "-n"),                     NULL);
  COR_CHECK_STR(corArgsErrorGet()->optionName, "-n");
}


COR_TEST(noValue)
{
  COR_CHECK_STR(PEEK("--port", "--port"), NULL);
  COR_CHECK_STR(corArgsErrorGet()->optionName,  "--port");
  COR_CHECK_STR(corArgsErrorGet()->description, "no value for non-bool option");
}


COR_TEST(noSuchOption)
{
  COR_CHECK_STR(PEEK("--nope", "--nope"), NULL);
  COR_CHECK_STR(corArgsErrorGet()->optionName,  "--nope");
  COR_CHECK_STR(corArgsErrorGet()->description, "no such option");
}


COR_TEST(nullParameters)
{
  char* argV[] = { (char*) "prog", NULL };

  COR_CHECK_STR(corArgsPeek(1, NULL, vec, "--port"), NULL);
  COR_CHECK_STR(corArgsErrorGet()->description, "NULL parameter");
  COR_CHECK_STR(corArgsPeek(1, argV, NULL, "--port"), NULL);
  COR_CHECK_STR(corArgsPeek(1, argV, vec, NULL), NULL);
}
