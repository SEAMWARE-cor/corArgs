//
// FILE            corArgsSecretTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corArgs/corArgsGlobals.h"     // corArgsEnvStatus

#include "testArgs.h"


static int   pin;
static int   port;
static char* pwd;

static CorArg vec[] =
{
  CORARGS_SEPARATOR("Heading"),
  { "--port", "-p", CorArgInt,    &port, CorArgOpt, _vp 1, _vp 1,      _vp 9,      "port" },
  { "--pin",  NULL, CorArgInt,    &pin,  CorArgOpt, _vp 1, _vp 1,      _vp 9999,   "pin" },
  { "--pwd",  NULL, CorArgString, &pwd,  CorArgOpt, NULL,  NULL,       NULL,       "password" },
  CORARGS_END
};


COR_TEST(noSuchOption)
{
  COR_CHECK_INT(corArgsSecret("--pin"), false);                         // no corArgsInit yet
  COR_CHECK_INT(testInit(vec), CorArgsOk);
  COR_CHECK_INT(corArgsSecret(NULL), false);
  COR_CHECK_INT(corArgsSecret("--nope"), false);
  COR_CHECK_INT(corArgsSecret("--pin"), true);
}


COR_TEST(theCommandLine)                                                // a bad value: which option and why, not the value
{
  testInit(vec);
  corArgsSecret("--pin");

  COR_CHECK_INT(testParse("--pin", "s3cret", NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: option '--pin': invalid value - the value is not shown\n");
  COR_CHECK_INT(testParse("--pin", "12345", NULL), CorArgsIntOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: option '--pin': int out of max limit - the value is not shown\n");
  COR_CHECK_INT(pin, 1);
  COR_CHECK_INT(testParse("--pin", "1234", NULL), CorArgsOk);
  COR_CHECK_STR(testOut, "");
  COR_CHECK_INT(pin, 1234);
  COR_CHECK_INT(testParse("--port", "x", NULL), CorArgsInvalidValue);   // another option's is still shown
  COR_CHECK_STR(testOut, "prog: invalid value 'x' for integer option '--port'\n");
}


COR_TEST(theEnvironment)                                                // refused before the option was marked
{
  setenv("T_PIN", "s3cret", 1);
  testInit(vec);
  corArgsSecret("--port");                                              // not the option of the error
  COR_CHECK(strstr(corArgsEnvError, "s3cret") != NULL);
  corArgsSecret("--pin");

  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: option '--pin': invalid value - the value is not shown\nprog: (from the environment variable T_PIN)\n");
}


COR_TEST(whatIsNoValueIsStillSaid)                                      // the error is about the file: its reason stays
{
  setenv("T_PWD_FILE", "/nonexistent/pwd", 1);
  testInit(vec);
  corArgsSecret("--pwd");

  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: T_PWD_FILE=/nonexistent/pwd: No such file or directory\n");
}
