//
// FILE            corArgInfoPopulateTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corArgs/corArgInfoPopulate.h"

#include "testArgs.h"


static int value;

static const char* envVar(const char* prefix, const char* longName, const char* shortName)
{
  static CorArgInfo infoV[2];
  CorArg            vec[] = { { longName, shortName, CorArgInt, &value, CorArgOpt, NULL, NULL, NULL, "x" }, CORARGS_END };
  int               ix    = 0;

  corArgsPrefix = (char*) prefix;
  corArgInfoPopulate(infoV, vec, false, &ix);
  COR_CHECK_INT(ix, 1);

  return infoV[0].envVar;
}


COR_TEST(environmentVariables)
{
  COR_CHECK_STR(envVar("APP",  "--port",       "-p"), "APP_PORT");
  COR_CHECK_STR(envVar("APP_", "--port",       "-p"), "APP_PORT");
  COR_CHECK_STR(envVar("APP_", "--no-browser", NULL), "APP_NO_BROWSER");
  COR_CHECK_STR(envVar("APP",  "--No2.Way",    NULL), "APP_NO2_WAY");
  COR_CHECK_STR(envVar("APP",  "--a_b",        NULL), "APP_A_B");
  COR_CHECK_STR(envVar("APP",  NULL,           "-p"), "APP_P");         // no long name: the short one
  COR_CHECK_STR(envVar("APP",  "",             "-p"), "APP_P");
  COR_CHECK_STR(envVar("APP_", "+x",           NULL), "APP__X");
  COR_CHECK_STR(envVar("",     "--port",       NULL), "_PORT");
  COR_CHECK_STR(envVar(NULL,   "--port",       NULL), "_PORT");
  COR_CHECK_STR(envVar(NULL,   "1st",          NULL), "_ST");           // no digit first
  COR_CHECK_STR(envVar("A",    "1st",          NULL), "A1ST");
}


COR_TEST(actionOptions)                                                 // no variable
{
  COR_CHECK_INT(corArgsActionOption("--usage"),   true);
  COR_CHECK_INT(corArgsActionOption("--Usage"),   true);
  COR_CHECK_INT(corArgsActionOption("--version"), true);
  COR_CHECK_INT(corArgsActionOption("--verbose"), false);
  COR_CHECK_INT(corArgsActionOption(NULL),        false);
  COR_CHECK_STR(envVar("APP", "--version", NULL), "");
}


COR_TEST(longNames)                                                     // cut at the variable's 59 bytes, prefix included
{
  char  name[100];
  char  prefix[100];

  memset(name,   'a', sizeof(name));
  memset(prefix, 'P', sizeof(prefix));
  name[0] = name[1] = '-';
  name[99] = prefix[99] = 0;

  const char* var = envVar("P", name, NULL);

  COR_CHECK_INT(strlen(var), 59);
  COR_CHECK_INT(strncmp(var, "P_AAAA", 6), 0);

  for (int len = 1; len < 100; len++)
  {
    prefix[len] = 0;
    var = envVar(prefix, "--port", NULL);
    COR_CHECK_INT(strlen(var), (len + 5 < 59) ? len + 5 : 59);
    COR_CHECK_INT(strncmp(var, prefix, (len < 59) ? len : 59), 0);
    prefix[len] = 'P';
  }
}


COR_TEST(theFields)
{
  CorArgInfo infoV[4];
  CorArg     vec[] = { CORARGS_SEPARATOR("Heading"), { "--one", "-o", CorArgLong, &value, CorArgHid, _vp 5, _vp 1, _vp 9, "an option" }, CORARGS_END };
  int        ix    = 1;

  memset(infoV, 0xEE, sizeof(infoV));
  corArgInfoPopulate(infoV, vec, true, &ix);

  COR_CHECK_INT(ix, 3);
  COR_CHECK_INT(infoV[1].type, CorArgSeparator);
  COR_CHECK_STR(infoV[1].description, "Heading");
  COR_CHECK_STR(infoV[1].longName, NULL);
  COR_CHECK_STR(infoV[1].envVar, "");

  COR_CHECK_STR(infoV[2].longName, "--one");
  COR_CHECK_STR(infoV[2].shortName, "-o");
  COR_CHECK_INT(infoV[2].type, CorArgLong);
  COR_CHECK(infoV[2].valueP == &value);
  COR_CHECK_INT(infoV[2].sort, CorArgHid);
  COR_CHECK(infoV[2].def == _vp 5);
  COR_CHECK(infoV[2].min == _vp 1);
  COR_CHECK(infoV[2].max == _vp 9);
  COR_CHECK_STR(infoV[2].description, "an option");
  COR_CHECK_INT(infoV[2].builtin, true);
  COR_CHECK_INT(infoV[2].disabled, false);
  COR_CHECK_INT(infoV[2].from, CorArgFromDefaultValue);
}
