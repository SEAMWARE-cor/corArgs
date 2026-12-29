#ifndef CORARGS_TEST_TESTARGS_H_
#define CORARGS_TEST_TESTARGS_H_

//
// FILE            testArgs.h
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
// What the tests of corArgs run it with:
//
//   testInit(vector)                       corArgsInit as program "prog", with prefix "T_"; its status. Nothing is logged
//   testParse("--port", "7", NULL)         corArgsParse of that command line; its status. What it prints: testOut
//   testParseExit("--nope", NULL)          the same for one that ends the program: in a child process; its exit code,
//                                          -1 if corArgsParse returns
//   testCapture(true), testCapture(false)  stdout into testOut from the first to the second
//   testFirstError()                       the option of the first error pushed, NULL for none
//   testLast                               the last error logged
//
#include <fcntl.h>                      // open
#include <stdarg.h>                     // va_list
#include <stdbool.h>                    // bool
#include <stdio.h>                      // tmpfile, vsnprintf
#include <stdlib.h>                     // exit
#include <string.h>                     // memset
#include <sys/wait.h>                   // waitpid
#include <unistd.h>                     // dup, dup2, fork

#include "corBase/corLibLog.h"          // corLibLogFunction
#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corArgs/corArgs.h"            // the library
#include "corArgs/corArgsSecret.h"      // corArgsSecret



static char testOut[64 * 1024];
static char testLast[1024];

static inline void testLog(const char* fileName, int lineNo, const char* functionName, char type, int aux, const char* format, ...)
{
  va_list ap;
  char    text[1024];

  (void) fileName; (void) lineNo; (void) functionName; (void) aux;

  va_start(ap, format);
  vsnprintf(text, sizeof(text), format, ap);
  va_end(ap);

  if (type == 'E')
    memcpy(testLast, text, sizeof(text));
}

static __attribute__((constructor)) void testLogInit(void)
{
  corLibLogFunction = testLog;
}

static inline void testCapture(bool on)
{
  static FILE* fileP;
  static int   stdoutFd;

  fflush(stdout);

  if (on == true)
  {
    fileP    = tmpfile();
    stdoutFd = dup(1);
    dup2(fileno(fileP), 1);
  }
  else
  {
    dup2(stdoutFd, 1);
    close(stdoutFd);
    rewind(fileP);
    testOut[fread(testOut, 1, sizeof(testOut) - 1, fileP)] = 0;
    fclose(fileP);
  }
}

static inline CorArgsStatus testInit(CorArg* kargV)
{
  return corArgsInit("prog", kargV, "T_");
}

static char* testArgV[64];              // static: a String option points into it, and valgrind sees the strings are in use

static inline int testArgs(const char* arg, va_list ap)
{
  int argC = 0;

  testArgV[argC++] = (char*) "prog";
  for (; arg != NULL; arg = va_arg(ap, const char*))
    testArgV[argC++] = (char*) arg;
  testArgV[argC] = NULL;

  return argC;
}

static inline CorArgsStatus testParse(const char* arg, ...)
{
  va_list ap;

  va_start(ap, arg);
  int argC = testArgs(arg, ap);
  va_end(ap);

  testCapture(true);
  CorArgsStatus status = corArgsParse(argC, testArgV);
  testCapture(false);

  return status;
}

static inline int testParseExit(const char* arg, ...)
{
  va_list ap;
  int     status = 0;

  va_start(ap, arg);
  int argC = testArgs(arg, ap);
  va_end(ap);

  testCapture(true);

  pid_t pid = fork();
  if (pid == 0)
  {
    corArgsParse(argC, testArgV);
    exit(99);
  }

  waitpid(pid, &status, 0);
  testCapture(false);

  if (WIFEXITED(status) == false)
    return -2;

  return (WEXITSTATUS(status) == 99) ? -1 : WEXITSTATUS(status);
}

static inline const char* testFirstError(void)
{
  CorArgsError* eP = corArgsErrorGet();

  while ((eP != NULL) && (eP->next != NULL))
    eP = eP->next;

  return (eP != NULL) ? eP->optionName : NULL;
}

#endif  // CORARGS_TEST_TESTARGS_H_
