//
// FILE            corArgsInitTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <fcntl.h>                      // open
#include <sys/stat.h>                   // chmod

#include "corArgs/corArgsGlobals.h"     // corArgsEnvStatus

#include "testArgs.h"
#if defined(__linux__)
#include "mocks.h"                      // mallocMock, callocMock, reallocMock
#endif


static long long  value;                // room for a value of any type
static bool       b;
static char*      s;
static int        port;

#define NL  CORARGS_NL
#define VEC(...)  (CorArg[]) { __VA_ARGS__, CORARGS_END }


//
// refused - corArgsInit refuses the vector: with the status, naming the option and why
//
static void refused(int line, CorArg* kargV, CorArgsStatus status, const char* option, const char* why)
{
  bool ok = true;

  ok = COR_CHECK_INT(testInit(kargV), status) && ok;

  CorArgsError* eP = corArgsErrorGet();

  if ((eP == NULL) || (eP->next == NULL))
  {
    COR_CHECK(eP != NULL);
    printf("  ... the vector of line %d\n", line);
    return;
  }

  ok = COR_CHECK_STR(eP->description, "corArgVectorCheck error") && ok;
  ok = COR_CHECK_STR(eP->next->optionName, option) && ok;
  ok = COR_CHECK_STR(eP->next->description, why) && ok;
  ok = COR_CHECK_INT(eP->next->status, status) && ok;

  if (ok == false)
    printf("  ... the vector of line %d\n", line);
}

#define REFUSED(status, option, why, ...) refused(__LINE__, VEC(__VA_ARGS__), status, option, why)


COR_TEST(noVector)
{
  COR_CHECK_INT(corArgsInit("prog", NULL, "T_"), CorArgsBadParam);
  COR_CHECK_STR(corArgsErrorGet()->description, "NULL argument vector");
}


COR_TEST(names)
{
  REFUSED(CorArgsBadParam, "No Name", "Option without name", { NULL, NULL, CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsBadParam, "No Name", "Option without name", { "",   "",   CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });

  REFUSED(CorArgsNameTaken, "--usage", "Option long-name already in use (by builtin long-name)",   { "--usage", "-x",      CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "-U",      "Option long-name already in use (by builtin short-name)",  { "-U",      "-x",      CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "--Usage", "Option short-name already in use (by builtin long-name)",  { "--x",     "--Usage", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "-v",      "Option short-name already in use (by builtin short-name)", { "--x",     "-v",      CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });

  REFUSED(CorArgsNameTaken, "--a", "Option long-name already in use (by other options long-name)",
          { "--a", NULL, CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" }, CORARGS_SEPARATOR("x"), { "--a", "-b", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "-b", "Option long-name already in use (by other options short-name)",
          { "-b", "-a", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" }, { "--b", "-b", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "-b", "Option short-name already in use (by other options long-name)",
          { "--a", "-b", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" }, { "-b", "-c", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsNameTaken, "-b", "Option short-name already in use (by other options short-name)",
          { "--a", "-b", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" }, { "--b", "-b", CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" });
}


COR_TEST(emptyNamesAreNone)                                             // "" is no name: two options may have none
{
  CorArg vec[] =
  {
    { "--a", "",   CorArgInt, &value, CorArgOpt, NULL, NL, NL, "x" },
    { "--b", "",   CorArgInt, &port,  CorArgOpt, NULL, NL, NL, "x" },
    { "",    "-c", CorArgBool, &b,    CorArgOpt, NULL, NL, NL, "x" },
    { "",    "-d", CorArgString, &s,  CorArgOpt, NULL, NL, NL, "x" },
    CORARGS_END
  };

  COR_CHECK_INT(testInit(vec), CorArgsOk);
  if (corArgInfoV == NULL)
    return;

  COR_CHECK_INT(testParse("--b", "3", "-c", "-d", "x", NULL), CorArgsOk);
  COR_CHECK_INT(port, 3);
  COR_CHECK_INT(b, true);
  COR_CHECK_STR(s, "x");

  COR_CHECK_INT(testParseExit("", "7", NULL), 1);
  COR_CHECK_INT(strncmp(testOut, "prog: unrecognized option: \n", 28), 0);
}


COR_TEST(beyondTheType)
{
  const struct { CorArgType type; long long below; long long above; } typeV[] =
  {
    { CorArgChar,     -129,         128        },
    { CorArgUChar,    -1,           256        },
    { CorArgShort,    -32769,       32768      },
    { CorArgUShort,   -1,           65536      },
    { CorArgInt,      -2147483649,  2147483648 },
    { CorArgDuration, -2147483649,  2147483648 },
    { CorArgUInt,     -1,           4294967296 }
  };

  for (unsigned int ix = 0; ix < sizeof(typeV) / sizeof(typeV[0]); ix++)
  {
    CorArgType  type  = typeV[ix].type;
    void*       below = _vp typeV[ix].below;
    void*       above = _vp typeV[ix].above;
    const char* low   = "lower than minimum value for type";
    const char* high  = "higher than maximum value for type";

    REFUSED(CorArgsBadParam, "--x", low,  { "--x", NULL, type, &value, CorArgOpt, _vp 1, below, NL,    "x" });
    REFUSED(CorArgsBadParam, "--x", low,  { "--x", NULL, type, &value, CorArgOpt, _vp 1, NL,    below, "x" });
    REFUSED(CorArgsBadParam, "--x", low,  { "--x", NULL, type, &value, CorArgOpt, below, NL,    NL,    "x" });
    REFUSED(CorArgsBadParam, "-x",  high, { NULL,  "-x", type, &value, CorArgOpt, _vp 1, above, NL,    "x" });
    REFUSED(CorArgsBadParam, "-x",  high, { NULL,  "-x", type, &value, CorArgOpt, _vp 1, NL,    above, "x" });
    REFUSED(CorArgsBadParam, "-x",  high, { NULL,  "-x", type, &value, CorArgOpt, above, NL,    NL,    "x" });

    void* min = _vp (typeV[ix].below + 1);                              // the type's own range is allowed, all of it
    void* max = _vp (typeV[ix].above - 1);

    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, min, min, max, "x" })), CorArgsOk);
    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, max, min, max, "x" })), CorArgsOk);
  }
}


COR_TEST(beyondTheLimits)
{
  CorArgType typeV[] = { CorArgChar, CorArgUChar, CorArgShort, CorArgUShort, CorArgInt, CorArgUInt, CorArgLong, CorArgULong, CorArgDuration };

  for (unsigned int ix = 0; ix < sizeof(typeV) / sizeof(typeV[0]); ix++)
  {
    CorArgType  type = typeV[ix];
    const char* low  = "Default value is lower than the minimum limit for option";
    const char* high = "Default value is higher than the maximum limit for option";

    REFUSED(CorArgsBadParam, "--x", low,  { "--x", NULL, type, &value, CorArgOpt, _vp 4,  _vp 5, _vp 10, "x" });
    REFUSED(CorArgsBadParam, "--x", low,  { "--x", NULL, type, &value, CorArgOpt, _vp 4,  _vp 5, NL,     "x" });
    REFUSED(CorArgsBadParam, "--x", high, { "--x", NULL, type, &value, CorArgOpt, _vp 11, _vp 5, _vp 10, "x" });
    REFUSED(CorArgsBadParam, "--x", high, { "--x", NULL, type, &value, CorArgOpt, _vp 11, NL,    _vp 10, "x" });
    REFUSED(CorArgsBadParam, "-x", "Minimum limit is higher than the maximum limit for option",
            { NULL, "-x", type, &value, CorArgOpt, NL, _vp 6, _vp 5, "x" });
    REFUSED(CorArgsBadParam, "--x", "Minimum limit is higher than the maximum limit for option",   // not the default's fault
            { "--x", NULL, type, &value, CorArgOpt, _vp 5, _vp 6, _vp 5, "x" });

    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, _vp 5,  _vp 5, _vp 10, "x" })), CorArgsOk);
    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, _vp 10, _vp 5, _vp 10, "x" })), CorArgsOk);
    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, NL,     _vp 5, _vp 10, "x" })), CorArgsOk);  // no default
    COR_CHECK_INT(testInit(VEC({ "--x", NULL, type, &value, CorArgOpt, NL,     NL,    _vp 10, "x" })), CorArgsOk);
  }
}


COR_TEST(theRest)
{
  REFUSED(CorArgsBadParam, "--x", "Invalid 'type' for option", { "--x", NULL, (CorArgType) 77, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsBadParam, "-x",  "Invalid 'type' for option", { NULL, "-x",  (CorArgType) -1, &value, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsBadParam, "--x", "NULL value pointer for option", { "--x", NULL, CorArgInt, NULL, CorArgOpt, NULL, NL, NL, "x" });
  REFUSED(CorArgsBadParam, "--x", "Invalid 'sort' for option", { "--x", NULL, CorArgInt, &value, (CorArgSort) 3, NULL, NL, NL, "x" });
  REFUSED(CorArgsBadParam, "--x", "NULL description pointer for option", { "--x", NULL, CorArgInt, &value, CorArgOpt, NULL, NL, NL, NULL });

  // Limits of a Bool, a Float and a String are not compared as integers
  COR_CHECK_INT(testInit(VEC({ "--b", NULL, CorArgBool,   &b, CorArgOpt, NULL, _vp 5, _vp 1, "x" },
                             { "--s", NULL, CorArgString, &s, CorArgOpt, _vp "b", _vp "a", _vp "c", "x" },
                             { "--f", NULL, CorArgFloat,  &value, CorArgOpt, _vp 2, _vp 1, _vp 3, "x" })), CorArgsOk);
}


COR_TEST(theTable)                                                      // the builtins, the program's own, the end
{
  COR_CHECK_INT(testInit(VEC({ "--port", "-p", CorArgInt, &port, CorArgOpt, _vp 7, NL, NL, "x" })), CorArgsOk);

  COR_CHECK_STR(corArgsProgName, "prog");
  COR_CHECK_STR(corArgInfoV[0].longName, "--usage");
  COR_CHECK_STR(corArgInfoV[1].longName, "--Usage");
  COR_CHECK_STR(corArgInfoV[2].longName, "--verbose");
  COR_CHECK_INT(corArgInfoV[2].builtin, true);
  COR_CHECK_STR(corArgInfoV[3].longName, "--port");
  COR_CHECK_INT(corArgInfoV[3].builtin, false);
  COR_CHECK_INT(corArgInfoV[4].type, CorArgEnd);
  COR_CHECK_INT(port, 7);
}


COR_TEST(twice)                                                         // the second is a new start: no error, no value of the first
{
  setenv("T_PORT", "x", 1);
  testInit(VEC({ "--port", "-p", CorArgInt, &port, CorArgOpt, _vp 7, NL, NL, "x" }));
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);

  setenv("T_PORT", "8", 1);
  testInit(VEC({ "--port", "-p", CorArgInt, &port, CorArgOpt, _vp 7, NL, NL, "x" }));
  COR_CHECK_INT(testParse(NULL), CorArgsOk);
  COR_CHECK_STR(testOut, "");
  COR_CHECK_INT(port, 8);
}


// -----------------------------------------------------------------------------
//
// The environment
//
static CorArg envV[] =
{
  { "--port",  "-p", CorArgInt,    &port,  CorArgOpt, _vp 1, _vp 1, _vp 9999, "port" },
  { "--flag",  NULL, CorArgBool,   &b,     CorArgOpt, NULL,  NULL,  NULL,     "flag" },
  { "--name",  NULL, CorArgString, &s,     CorArgOpt, NULL,  NULL,  NULL,     "name" },
  CORARGS_END
};

static char dir[] = "/tmp/corArgsInitTest-XXXXXX";

static const char* file(const char* content, int len)                   // the path of a new file with that content
{
  static char path[64];
  static int  files = 0;

  if (files == 0)
    COR_CHECK(mkdtemp(dir) != NULL);

  snprintf(path, sizeof(path), "%s/%d", dir, files++);

  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);

  COR_CHECK_INT(write(fd, content, len), len);
  close(fd);

  return path;
}

static void filesRemove(void)
{
  char path[64];

  for (int ix = 0; ix < 20; ix++)
  {
    snprintf(path, sizeof(path), "%s/%d", dir, ix);
    unlink(path);
  }
  COR_CHECK_INT(rmdir(dir), 0);
}


COR_TEST(environmentValues)
{
  setenv("T_PORT", "2", 1);
  setenv("T_NAME", "x y", 1);
  setenv("T_USAGE", "true", 1);                                         // an action option has no variable
  testInit(envV);
  COR_CHECK_INT(port, 2);
  COR_CHECK_STR(s, "x y");
  COR_CHECK_INT(corArgsBuiltinUsage, false);
  COR_CHECK_INT(corArgInfoV[3].from, CorArgFromEnvVar);
  COR_CHECK_INT(corArgInfoV[4].from, CorArgFromDefaultValue);

  COR_CHECK_INT(testParse("--port", "3", NULL), CorArgsOk);             // the command line wins
  COR_CHECK_INT(port, 3);
  COR_CHECK_INT(corArgInfoV[3].from, CorArgFromLongOption);
}


COR_TEST(environmentBools)
{
  const char* onV[]  = { "true",  "True",  "TRUE",  "on",  "On",  "ON"  };
  const char* offV[] = { "false", "False", "FALSE", "off", "Off", "OFF" };
  const char* badV[] = { "yes", "1", "tRuE", "", "true " };

  for (int ix = 0; ix < 6; ix++)
  {
    b = false;
    setenv("T_FLAG", onV[ix], 1);
    testInit(envV);
    COR_CHECK_INT(b, true);

    setenv("T_FLAG", offV[ix], 1);
    testInit(envV);
    COR_CHECK_INT(b, false);
    COR_CHECK_INT(testParse(NULL), CorArgsOk);
  }

  for (int ix = 0; ix < 5; ix++)
  {
    char expected[256];

    setenv("T_FLAG", badV[ix], 1);
    testInit(envV);
    snprintf(expected, sizeof(expected), "prog: T_FLAG=%s: not a Bool - on: true, True, TRUE, on, On, ON; off: false, False, FALSE, off, Off, OFF\n", badV[ix]);
    COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
    COR_CHECK_STR(testOut, expected);
  }
}


COR_TEST(environmentRefused)                                            // the first one is said, those after it are not read
{
  setenv("T_PORT", "10000", 1);
  setenv("T_NAME", "x", 1);
  testInit(envV);
  COR_CHECK_INT(port, 1);
  COR_CHECK_STR(s, NULL);
  COR_CHECK_INT(testParse("--port", "3", NULL), CorArgsIntOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value 10000 for option '--port' exceeds its upper limit. Allowed range: 1-9999\nprog: (from the environment variable T_PORT)\n");
}


COR_TEST(environmentErrorTooLong)                                       // cut, not written past
{
  char* text = (char*) malloc(5000);

  memset(text, 'x', 4999);
  text[4999] = 0;
  setenv("T_PORT", text, 1);
  testInit(envV);
  COR_CHECK_INT(strlen(corArgsEnvError), sizeof(corArgsEnvError) - 1);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  free(text);
}


COR_TEST(files)
{
  setenv("T_NAME_FILE", file("s3cret\n", 7), 1);
  setenv("T_PORT_FILE", file("7\r\n\r\n", 5), 1);
  setenv("T_FLAG_FILE", file("on", 2), 1);
  testInit(envV);
  COR_CHECK_STR(s, "s3cret");
  COR_CHECK_INT(port, 7);
  COR_CHECK_INT(b, true);
  COR_CHECK_INT(testParse(NULL), CorArgsOk);

  setenv("T_NAME_FILE", file("a\nb\n", 4), 1);                          // only the newlines at the end
  setenv("T_PORT_FILE", file("8", 1), 1);
  testInit(envV);
  COR_CHECK_STR(s, "a\nb");
  COR_CHECK_INT(port, 8);

  setenv("T_NAME_FILE", file("\n", 1), 1);
  testInit(envV);
  COR_CHECK_STR(s, "");
  filesRemove();
}


COR_TEST(filesRefused)
{
  setenv("T_PORT_FILE", file("s3cret\n", 7), 1);
  testInit(envV);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: option '--port': invalid value - the value is not shown\nprog: (from the file the environment variable T_PORT_FILE names)\n");
  corArgsSecret("--port");                                              // the same, still naming the file's variable
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: option '--port': invalid value - the value is not shown\nprog: (from the file the environment variable T_PORT_FILE names)\n");
  unsetenv("T_PORT_FILE");

  setenv("T_FLAG_FILE", file("s3cret\n", 7), 1);
  testInit(envV);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: T_FLAG_FILE's file: not a Bool - on: true, True, TRUE, on, On, ON; off: false, False, FALSE, off, Off, OFF (the value is not shown)\n");
  unsetenv("T_FLAG_FILE");

  setenv("T_NAME", "x", 1);
  setenv("T_NAME_FILE", file("y", 1), 1);
  testInit(envV);
  COR_CHECK_STR(s, NULL);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: T_NAME and T_NAME_FILE are both set - one of them only\n");
  unsetenv("T_NAME");

  setenv("T_NAME_FILE", dir, 1);
  testInit(envV);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK(strstr(testOut, ": Is a directory\n") != NULL);
  filesRemove();
}


COR_TEST(fileSizes)                                                     // up to 64 KiB
{
  int   max = 64 * 1024;
  char* big = (char*) malloc(max + 2);

  memset(big, 'x', max + 2);

  setenv("T_NAME_FILE", file(big, max), 1);
  testInit(envV);
  COR_CHECK_INT(testParse(NULL), CorArgsOk);
  COR_CHECK_INT(strlen(s), max);

  for (int more = 1; more <= 2; more++)
  {
    setenv("T_NAME_FILE", file(big, max + more), 1);
    testInit(envV);
    COR_CHECK_STR(s, NULL);
    COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
    COR_CHECK(strstr(testOut, ": larger than 64 KiB - not an option's value\n") != NULL);
  }

  free(big);
  filesRemove();
}


COR_TEST(anotherOptionsVariable)                                        // T_LOG_FILE is --log-file's: not the file of --log
{
  static char*  log;
  static char*  logFile;
  static CorArg vec[] =
  {
    { "--log",      NULL, CorArgString, &log,     CorArgOpt, "stdout", NULL, NULL, "log" },
    { "--log-file", NULL, CorArgString, &logFile, CorArgOpt, NULL,     NULL, NULL, "log file" },
    CORARGS_END
  };

  setenv("T_LOG_FILE", "/nonexistent/app.log", 1);
  testInit(vec);
  COR_CHECK_INT(testParse(NULL), CorArgsOk);
  COR_CHECK_STR(testOut, "");
  COR_CHECK_STR(log, "stdout");
  COR_CHECK_STR(logFile, "/nonexistent/app.log");
}


#if defined(__linux__)
static int left;                                                        // allocations until there is no more memory

#if defined(__linux__)    // mocks
static void* mallocUntil(size_t size)            { return (left-- > 0) ? __real_malloc(size)     : NULL; }
static void* callocUntil(size_t n, size_t size)  { return (left-- > 0) ? __real_calloc(n, size)  : NULL; }
static void* reallocUntil(void* p, size_t size)  { return (left-- > 0) ? __real_realloc(p, size) : NULL; }


COR_TEST(outOfMemoryForTheTable)
{
  callocMock = callocUntil;
  left       = 0;
  COR_CHECK_INT(testInit(envV), CorArgsOutOfMemory);
}


COR_TEST(outOfMemoryForAFile)                                           // at every allocation in turn: said, and the program does not start
{
  setenv("T_VERBOSE", "off", 1);
  setenv("T_NAME_FILE", file("s3cret", 6), 1);

  int           allocations = 0;
  CorArgsStatus status;

  do
  {
    s           = NULL;
    mallocMock  = mallocUntil;
    left        = 3 + allocations;                                      // the names <variable>_FILE of --verbose, --port and --flag; and more
    testInit(envV);
    mallocMock  = NULL;
    status      = testParse(NULL);

    if (status != CorArgsOk)
    {
      COR_CHECK_INT(status, CorArgsOutOfMemory);
      COR_CHECK_STR(testOut, "prog: option '--name': out of memory\n");
    }
  } while ((status != CorArgsOk) && (++allocations < 20));

  COR_CHECK_INT(allocations, 2);
  COR_CHECK_STR(s, "s3cret");
  filesRemove();
}


COR_TEST(outOfMemoryKeepingAFilesValue)
{
  setenv("T_NAME_FILE", file("s3cret", 6), 1);

  for (int reallocs = 0; reallocs < 2; reallocs++)                      // neither shrunk nor kept; only shrunk
  {
    reallocMock = reallocUntil;
    left        = reallocs;
    testInit(envV);
    reallocMock = NULL;
    COR_CHECK_STR(s, NULL);
    COR_CHECK_INT(testParse(NULL), CorArgsOutOfMemory);
    COR_CHECK_STR(testOut, "prog: option '--name': out of memory\n");
  }
  filesRemove();
}
#endif
#endif  // mocks
