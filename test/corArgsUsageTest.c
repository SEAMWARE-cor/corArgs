//
// FILE            corArgsUsageTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corArgs/corArgsGlobals.h"     // corArgsProgName

#include "testArgs.h"


static bool                b;
static float               f;
static char*               s;
static char*               none;
static char*               empty;
static signed char         c;
static unsigned char       uc;
static short               sh;
static unsigned short      us;
static int                 i;
static int                 d;
static unsigned int        ui;
static long long           l;
static unsigned long long  ul;
static char*               pwd;
static char*               noPwd;
static char*               hidden;
static char*               off;

static CorArg vec[] =
{
  { "--bool",   "-b",  CorArgBool,     &b,      CorArgOpt, _vp true,      NULL,       NULL,       "a switch" },
  { "--float",  "-f",  CorArgFloat,    &f,      CorArgReq, _vp -2,        CORARGS_NL, CORARGS_NL, "a float" },
  CORARGS_SEPARATOR("Strings"),
  { "--string", "-s",  CorArgString,   &s,      CorArgOpt, _vp "text",    NULL,       NULL,       "a string" },
  { "--none",   "",    CorArgString,   &none,   CorArgOpt, NULL,          NULL,       NULL,       "no default" },
  { NULL,       "-e",  CorArgString,   &empty,  CorArgOpt, _vp "",        NULL,       NULL,       "an empty default" },
  CORARGS_SEPARATOR("Numbers"),
  { "--char",   NULL,  CorArgChar,     &c,      CorArgOpt, _vp -5,        CORARGS_NL, CORARGS_NL, "int8" },
  { "--uchar",  NULL,  CorArgUChar,    &uc,     CorArgOpt, _vp 255,       CORARGS_NL, CORARGS_NL, "uint8" },
  { "--short",  NULL,  CorArgShort,    &sh,     CorArgOpt, _vp -300,      CORARGS_NL, CORARGS_NL, "int16" },
  { "--ushort", NULL,  CorArgUShort,   &us,     CorArgOpt, _vp 65535,     CORARGS_NL, CORARGS_NL, "uint16" },
  { "--int",    NULL,  CorArgInt,      &i,      CorArgOpt, _vp -70000,    CORARGS_NL, CORARGS_NL, "int32" },
  { "--uint",   NULL,  CorArgUInt,     &ui,     CorArgOpt, _vp 4294967295, CORARGS_NL, CORARGS_NL, "uint32" },
  { "--long",   NULL,  CorArgLong,     &l,      CorArgOpt, _vp -5000000000, CORARGS_NL, CORARGS_NL, "int64" },
  { "--ulong",  NULL,  CorArgULong,    &ul,     CorArgOpt, _vp -1,        CORARGS_NL, CORARGS_NL, "uint64" },
  { "--time",   "-ti", CorArgDuration, &d,      CorArgOpt, _vp 5400,      _vp 0,      CORARGS_NL, "a duration" },
  { "--pwd",    NULL,  CorArgString,   &pwd,    CorArgOpt, _vp "s3cret",  NULL,       NULL,       "a secret" },
  { "--noPwd",  NULL,  CorArgString,   &noPwd,  CorArgOpt, NULL,          NULL,       NULL,       "a secret, no default" },
  { "--hidden", NULL,  CorArgString,   &hidden, CorArgHid, NULL,          NULL,       NULL,       "never listed" },
  { "--off",    NULL,  CorArgString,   &off,    CorArgOpt, NULL,          NULL,       NULL,       "disabled" },
  CORARGS_END
};

static void init(void)
{
  COR_CHECK_INT(testInit(vec), CorArgsOk);
  COR_CHECK_INT(corArgsSecret("--pwd"), true);
  COR_CHECK_INT(corArgsSecret("--noPwd"), true);

  for (int ix = 0; corArgInfoV[ix].type != CorArgEnd; ix++)
  {
    if (corArgInfoV[ix].valueP == &off)
      corArgInfoV[ix].disabled = true;
  }
}


COR_TEST(theUsage)
{
  init();
  testCapture(true);
  corArgsUsage();
  testCapture(false);

  COR_CHECK_STR(testOut,
                "Usage: prog  [--usage/-u (usage)]\n"
                "             [--Usage/-U (extended usage)]\n"
                "             [--verbose/-v (verbose mode)]\n"
                "             [--bool/-b (a switch)]\n"
                "             --float/-f <a float>\n"
                "\n"
                "             Strings\n"
                "             [--string/-s <a string>]\n"
                "             [--none <no default>]\n"
                "             [-e <an empty default>]\n"
                "\n"
                "             Numbers\n"
                "             [--char <int8>]\n"
                "             [--uchar <uint8>]\n"
                "             [--short <int16>]\n"
                "             [--ushort <uint16>]\n"
                "             [--int <int32>]\n"
                "             [--uint <uint32>]\n"
                "             [--long <int64>]\n"
                "             [--ulong <uint64>]\n"
                "             [--time/-ti <a duration>]\n"
                "             [--pwd <a secret>]\n"
                "             [--noPwd <a secret, no default>]\n");
}


COR_TEST(theExtendedUsage)
{
  init();
  testCapture(true);
  corArgsExtUsage();
  testCapture(false);

  COR_CHECK_STR(testOut,
                "  --usage   (-u)            Optional   Bool     false\n"
                "  --Usage   (-U)            Optional   Bool     false\n"
                "  --verbose (-v)  T_VERBOSE Optional   Bool     false\n"
                "  --bool    (-b)  T_BOOL    Optional   Bool     true\n"
                "  --float   (-f)  T_FLOAT   Required   Float    -2\n"
                "  --string  (-s)  T_STRING  Optional   String   text\n"
                "  --none          T_NONE    Optional   String   -\n"
                "  -         (-e)  T_E       Optional   String   \"\"\n"
                "  --char          T_CHAR    Optional   Char     -5\n"
                "  --uchar         T_UCHAR   Optional   UChar    255\n"
                "  --short         T_SHORT   Optional   Short    -300\n"
                "  --ushort        T_USHORT  Optional   UShort   65535\n"
                "  --int           T_INT     Optional   Int      -70000\n"
                "  --uint          T_UINT    Optional   UInt     4294967295\n"
                "  --long          T_LONG    Optional   Long     -5000000000\n"
                "  --ulong         T_ULONG   Optional   ULong    18446744073709551615\n"
                "  --time    (-ti) T_TIME    Optional   Duration PT1H30M\n"
                "  --pwd           T_PWD     Optional   String   (secret)\n"
                "  --noPwd         T_NOPWD   Optional   String   -\n");
}


COR_TEST(aLongProgramName)                                              // the options after the first: two blanks in
{
  static CorArg noOptions[] = { CORARGS_END };
  char          name[200];

  memset(name, 'p', sizeof(name));

  for (int len = 100; len < 200; len++)
  {
    name[len] = 0;
    corArgsInit(name, noOptions, "T_");
    testCapture(true);
    corArgsUsage();
    corArgsExtUsage();
    testCapture(false);

    char* lineP = strchr(testOut, '\n') + 1;

    COR_CHECK_INT(strspn(lineP, " "), (7 + len + 2 < 128) ? 7 + len + 2 : 2);
    name[len] = 'p';
  }
}


COR_TEST(typesAndSortsUnknown)                                          // corArgsInit refuses them; corArgsAdd takes them as they are
{
  static CorArg noOptions[] = { CORARGS_END };
  static CorArg odd[]       = { { "--odd", NULL, (CorArgType) 77, &i, (CorArgSort) 7, NULL, NULL, NULL, "odd" }, CORARGS_END };

  testInit(noOptions);
  COR_CHECK_INT(corArgsAdd(odd), CorArgsOk);
  testCapture(true);
  corArgsExtUsage();
  testCapture(false);
  COR_CHECK(strstr(testOut, "  --odd          T_ODD     No Sort    No Type  -\n") != NULL);
}
