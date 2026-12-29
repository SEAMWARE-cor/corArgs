//
// FILE            envFileTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// <PREFIX><OPTION>_FILE: an option's value read from a file (a Docker or Kubernetes secret). The program parses
// its options - from the environment and the command line - and prints them (--pin, a secret, is never printed); test/scripts/envFileTest.sh sets the variables and files.
//
//   envFileTest
//
// Exit code 0 and "pwd=<v> port=<v> flag=<v>" when the options parsed, 1 when they did not (the reason said).
//
#include <stdio.h>                               // printf
#include <stdbool.h>                             // bool

#include "corArgs/corArgs.h"                     // corArgsInit, corArgsParse
#include "corArgs/CorArg.h"                      // CorArg
#include "corArgs/corArgsSecret.h"               // corArgsSecret



static char*          pwd;
static unsigned short port;
static bool           flag;
static int            pin;

static CorArg options[] =
{
  { "--pwd",  "-pwd",  CorArgString, &pwd,  CorArgOpt, NULL,          NULL,      NULL,          "a password" },
  { "--port", "-port", CorArgUShort, &port, CorArgOpt, (void*) 7900,  (void*) 1, (void*) 65535, "port" },
  { "--flag", "-flag", CorArgBool,   &flag, CorArgOpt, (void*) false, NULL,      NULL,          "a flag" },
  { "--pin",  "-pin",  CorArgInt,    &pin,  CorArgOpt, (void*) 0,     NULL,      NULL,          "a secret number" },
  CORARGS_END
};



// -----------------------------------------------------------------------------
//
// main -
//
int main(int argC, char* argV[])
{
  if (corArgsInit("envFileTest", options, "EFT_") != CorArgsOk)
    return 1;

  corArgsSecret("--pin");

  if (corArgsParse(argC, argV) != CorArgsOk)
    return 1;

  printf("pwd=%s port=%u flag=%s\n", (pwd != NULL) ? pwd : "(null)", port, flag ? "true" : "false");
  return 0;
}
