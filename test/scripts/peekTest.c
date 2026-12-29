//
// FILE            peekTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// corArgsPeek on a table with section headings (CORARGS_SEPARATOR): a heading has no name, and the peek
// must pass over it - the option asked for may come after one.
//
// Prints "<option> <value>" or "<option> unset" for each option given on the command line after "--", e.g.
//   peekTest --sinks kafka -- --sinks --port -v
//
#include <stdio.h>                               // printf
#include <string.h>                              // strcmp

#include "corArgs/corArgs.h"                     // corArgsInit
#include "corArgs/corArgsPeek.h"                 // corArgsPeek
#include "corArgs/CorArg.h"                      // CorArg



static char* sinks;
static int   port;

static CorArg options[] =
{
  CORARGS_SEPARATOR("The listener"),
  { "--port",  "-p",  CorArgInt,    &port,  CorArgOpt, (void*) 8668, (void*) 1, (void*) 65535, "the port" },
  CORARGS_SEPARATOR("The sinks"),
  { "--sinks", "-s",  CorArgString, &sinks, CorArgOpt, NULL,         NULL,      NULL,          "the sinks" },
  CORARGS_END
};



int main(int argC, char* argV[])
{
  int dashes = 1;

  while ((dashes < argC) && (strcmp(argV[dashes], "--") != 0))
    ++dashes;

  if (corArgsInit("peekTest", options, "PEEKTEST") != CorArgsOk)
  {
    printf("corArgsInit failed\n");
    return 2;
  }

  for (int ix = dashes + 1; ix < argC; ix++)
  {
    char* value = corArgsPeek(dashes, argV, options, argV[ix]);
    printf("%s %s\n", argV[ix], (value != NULL) ? value : "unset");
  }

  return 0;
}
