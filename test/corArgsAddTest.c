//
// FILE            corArgsAddTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corArgs/corArgsGlobals.h"     // corArgsEnvStatus

#include "testArgs.h"
#if defined(__linux__)
#include "mocks.h"                      // reallocMock
#endif


static int                 port;
static bool                b;
static float               f;
static char*               s;
static signed char         c;
static unsigned char       uc;
static short               sh;
static unsigned short      us;
static int                 i;
static int                 d;
static unsigned int        ui;
static long long           l;
static unsigned long long  ul;

static CorArg vec[] =
{
  { "--port", "-p", CorArgInt, &port, CorArgOpt, _vp 1, CORARGS_NL, CORARGS_NL, "port" },
  CORARGS_END
};

static CorArg more[] =
{
  CORARGS_SEPARATOR("More"),
  { "--bool",   NULL, CorArgBool,     &b,  CorArgOpt, _vp true,   NULL,       NULL,       "Bool" },
  { "--float",  NULL, CorArgFloat,    &f,  CorArgOpt, _vp -2,     CORARGS_NL, CORARGS_NL, "Float" },
  { "--string", NULL, CorArgString,   &s,  CorArgOpt, _vp "text", NULL,       NULL,       "String" },
  { "--char",   NULL, CorArgChar,     &c,  CorArgOpt, _vp -5,     CORARGS_NL, CORARGS_NL, "Char" },
  { "--uchar",  NULL, CorArgUChar,    &uc, CorArgOpt, _vp 200,    CORARGS_NL, CORARGS_NL, "UChar" },
  { "--short",  NULL, CorArgShort,    &sh, CorArgOpt, _vp -300,   CORARGS_NL, CORARGS_NL, "Short" },
  { "--ushort", NULL, CorArgUShort,   &us, CorArgOpt, _vp 60000,  CORARGS_NL, CORARGS_NL, "UShort" },
  { "--int",    NULL, CorArgInt,      &i,  CorArgOpt, _vp -70000, CORARGS_NL, CORARGS_NL, "Int" },
  { "--time",   NULL, CorArgDuration, &d,  CorArgOpt, _vp 60,     CORARGS_NL, CORARGS_NL, "Duration" },
  { "--uint",   NULL, CorArgUInt,     &ui, CorArgOpt, _vp 3000000000,  CORARGS_NL, CORARGS_NL, "UInt" },
  { "--long",   NULL, CorArgLong,     &l,  CorArgOpt, _vp -5000000000, CORARGS_NL, CORARGS_NL, "Long" },
  { "--ulong",  NULL, CorArgULong,    &ul, CorArgOpt, _vp -1,     CORARGS_NL, CORARGS_NL, "ULong" },
  CORARGS_END
};


COR_TEST(defaults)
{
  COR_CHECK_INT(testInit(vec), CorArgsOk);
  COR_CHECK_INT(corArgsAdd(more), CorArgsOk);

  COR_CHECK_INT(b, true);
  COR_CHECK(f == -2);
  COR_CHECK_STR(s, "text");
  COR_CHECK_INT(c, -5);
  COR_CHECK_INT(uc, 200);
  COR_CHECK_INT(sh, -300);
  COR_CHECK_INT(us, 60000);
  COR_CHECK_INT(i, -70000);
  COR_CHECK_INT(d, 60);
  COR_CHECK_INT(ui, 3000000000);
  COR_CHECK_INT(l, -5000000000);
  COR_CHECK(ul == 18446744073709551615ULL);
}


COR_TEST(parsedWithTheOthers)
{
  setenv("T_LONG",  "17", 1);
  setenv("T_SHORT", "18", 1);
  testInit(vec);
  COR_CHECK_INT(corArgsAdd(more), CorArgsOk);
  COR_CHECK_INT(l, 17);
  COR_CHECK_INT(sh, 18);

  COR_CHECK_INT(testParse("--short", "19", "--port", "2", "--string", "x", NULL), CorArgsOk);
  COR_CHECK_INT(l, 17);
  COR_CHECK_INT(sh, 19);
  COR_CHECK_INT(port, 2);
  COR_CHECK_STR(s, "x");
}


COR_TEST(theEnvironmentsBadValue)
{
  setenv("T_UINT", "-1", 1);
  testInit(vec);
  COR_CHECK_INT(corArgsAdd(more), CorArgsOk);
  COR_CHECK_INT(ui, 3000000000);
  COR_CHECK_INT(testParse(NULL), CorArgsOutOfBounds);
  COR_CHECK_STR(testOut, "prog: value -1 out of range for a uint32 option (--uint)\nprog: (from the environment variable T_UINT)\n");
}


COR_TEST(afterABadValue)                                                // the first one is said: the new options' are not read
{
  setenv("T_PORT", "x", 1);
  setenv("T_LONG", "17", 1);
  testInit(vec);
  COR_CHECK_INT(corArgsAdd(more), CorArgsOk);
  COR_CHECK_INT(l, -5000000000);
  COR_CHECK_INT(testParse(NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: invalid value 'x' for integer option '--port'\nprog: (from the environment variable T_PORT)\n");
}


COR_TEST(nothingToAdd)
{
  static CorArg none[] = { CORARGS_END };

  COR_CHECK_INT(corArgsAdd(NULL), CorArgsOk);
  COR_CHECK_INT(corArgsAdd(more), CorArgsBadParam);                     // no corArgsInit yet
  COR_CHECK_STR(corArgsErrorGet()->description, "corArgsAdd called before corArgsInit");

  testInit(vec);
  CorArgInfo* before = corArgInfoV;
  COR_CHECK_INT(corArgsAdd(none), CorArgsOk);
  COR_CHECK(corArgInfoV == before);
}


#if defined(__linux__)
static void* noMemory(void* p, size_t size)
{
  (void) p; (void) size;
  return NULL;
}

#if defined(__linux__)    // mocks
COR_TEST(outOfMemory)
{
  testInit(vec);
  reallocMock = noMemory;
  COR_CHECK_INT(corArgsAdd(more), CorArgsOutOfMemory);
  reallocMock = NULL;

  COR_CHECK_INT(testParse("--port", "3", NULL), CorArgsOk);             // the options there were are as they were
  COR_CHECK_INT(port, 3);
}
#endif
#endif  // mocks
