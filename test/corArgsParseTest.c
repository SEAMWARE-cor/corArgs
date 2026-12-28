//
// FILE            corArgsParseTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corArgs/corArgsGlobals.h"     // corArgsEnvStatus

#include "testArgs.h"
#if defined(__linux__)
#include "mocks.h"                      // strdupMock
#endif


static bool                b;
static bool                x;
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

#define NL CORARGS_NL

static CorArg vec[] =                                                   // no limits
{
  { "--bool",   "-b", CorArgBool,     &b,  CorArgOpt, NULL,  NULL, NULL, "Bool" },
  { "--extra",  "-x", CorArgBool,     &x,  CorArgOpt, NULL,  NULL, NULL, "Bool" },
  CORARGS_SEPARATOR("Values"),
  { "--float",  "-f", CorArgFloat,    &f,  CorArgOpt, NULL,  NL,   NL,   "Float" },
  { "--string", "-s", CorArgString,   &s,  CorArgOpt, NULL,  NULL, NULL, "String" },
  { "--char",   "-c", CorArgChar,     &c,  CorArgOpt, NULL,  NL,   NL,   "Char" },
  { "--uchar",  NULL, CorArgUChar,    &uc, CorArgOpt, NULL,  NL,   NL,   "UChar" },
  { "--short",  NULL, CorArgShort,    &sh, CorArgOpt, NULL,  NL,   NL,   "Short" },
  { "--ushort", NULL, CorArgUShort,   &us, CorArgOpt, NULL,  NL,   NL,   "UShort" },
  { "--int",    NULL, CorArgInt,      &i,  CorArgOpt, NULL,  NL,   NL,   "Int" },
  { "--uint",   NULL, CorArgUInt,     &ui, CorArgOpt, NULL,  NL,   NL,   "UInt" },
  { "--long",   NULL, CorArgLong,     &l,  CorArgOpt, NULL,  NL,   NL,   "Long" },
  { "--ulong",  NULL, CorArgULong,    &ul, CorArgOpt, NULL,  NL,   NL,   "ULong" },
  { "--time",   NULL, CorArgDuration, &d,  CorArgOpt, NULL,  NL,   NL,   "Duration" },
  CORARGS_END
};


COR_TEST(everyType)
{
  testInit(vec);
  COR_CHECK_INT(testParse("--bool", "--float", "-2.5e2", "-s", "text", "--char", "-7", "--uchar", "250", "--short", "-3", "--ushort", "4",
                          "--int", "-5", "--uint", "6", "--long", "-7", "--ulong", "8", "--time", "PT1M", NULL), CorArgsOk);
  COR_CHECK_STR(testOut, "");
  COR_CHECK_INT(b, true);
  COR_CHECK_INT(x, false);
  COR_CHECK(f == -250);
  COR_CHECK_STR(s, "text");
  COR_CHECK_INT(c, -7);
  COR_CHECK_INT(uc, 250);
  COR_CHECK_INT(sh, -3);
  COR_CHECK_INT(us, 4);
  COR_CHECK_INT(i, -5);
  COR_CHECK_INT(ui, 6);
  COR_CHECK_INT(l, -7);
  COR_CHECK(ul == 8);
  COR_CHECK_INT(d, 60);
}


static long long integerOf(CorArgType type)
{
  switch (type)
  {
  case CorArgChar:    return c;
  case CorArgUChar:   return uc;
  case CorArgShort:   return sh;
  case CorArgUShort:  return us;
  case CorArgInt:     return i;
  case CorArgUInt:    return ui;
  case CorArgLong:    return l;
  case CorArgULong:   return (long long) ul;
  default:            return d;
  }
}


COR_TEST(theRangeOfEachType)
{
  const struct { CorArgType type; const char* option; const char* name; const char* min; const char* max; const char* below; const char* above; } typeV[] =
  {
    { CorArgChar,   "--char",   "an int8",   "-128",                 "127",                  "-129",        "128"         },
    { CorArgUChar,  "--uchar",  "a uint8",   "0",                    "255",                  "-1",          "256"         },
    { CorArgShort,  "--short",  "an int16",  "-32768",               "32767",                "-32769",      "32768"       },
    { CorArgUShort, "--ushort", "a uint16",  "0",                    "65535",                "-1",          "65536"       },
    { CorArgInt,    "--int",    "an int32",  "-2147483648",          "2147483647",           "-2147483649", "2147483648"  },
    { CorArgUInt,   "--uint",   "a uint32",  "0",                    "4294967295",           "-1",          "4294967296"  },
    { CorArgLong,   "--long",   NULL,        "-9223372036854775808", "9223372036854775807",  "-9223372036854775809", "9223372036854775808" },
    { CorArgULong,  "--ulong",  "a uint64",  "0",                    "18446744073709551615", "-1",          "18446744073709551616" }
  };

  testInit(vec);
  for (unsigned int ix = 0; ix < sizeof(typeV) / sizeof(typeV[0]); ix++)
  {
    const char* option = typeV[ix].option;

    COR_CHECK_INT(testParse(option, typeV[ix].min, NULL), CorArgsOk);
    COR_CHECK_INT(integerOf(typeV[ix].type), strtoll(typeV[ix].min, NULL, 10));

    COR_CHECK_INT(testParse(option, typeV[ix].max, NULL), CorArgsOk);
    COR_CHECK_INT(integerOf(typeV[ix].type), strtoull(typeV[ix].max, NULL, 10));

    for (int out = 0; out < 2; out++)
    {
      const char* value = (out == 0) ? typeV[ix].below : typeV[ix].above;
      char        said[256];

      if ((typeV[ix].type == CorArgLong) || ((typeV[ix].type == CorArgULong) && (out == 1)))
        snprintf(said, sizeof(said), "prog: invalid value (%s) for integer option '%s'\n", value, option);
      else
        snprintf(said, sizeof(said), "prog: value %s out of range for %s option (%s)\n", value, typeV[ix].name, option);

      COR_CHECK_INT(testParse(option, value, NULL), CorArgsOutOfBounds);
      COR_CHECK_STR(testOut, said);
      COR_CHECK_INT(integerOf(typeV[ix].type), strtoull(typeV[ix].max, NULL, 10));   // as it was
    }
  }

  COR_CHECK_INT(testParse("--ulong", "-9999999999999999999", NULL), CorArgsOutOfBounds);
  COR_CHECK_INT(testParse("--ulong", " -1", NULL), CorArgsOutOfBounds);
}


COR_TEST(bases)
{
  const struct { const char* text; int value; } v[] =
  {
    { "0x10", 16 }, { "0Xff", 255 }, { "H'11", 17 }, { "h'12", 18 }, { "O'17", 15 }, { "o'24", 20 }, { "B'101", 5 }, { "b'11", 3 }, { "010", 10 }, { "+3", 3 }
  };

  testInit(vec);
  for (unsigned int ix = 0; ix < sizeof(v) / sizeof(v[0]); ix++)
  {
    COR_CHECK_INT(testParse("--int", v[ix].text, NULL), CorArgsOk);
    COR_CHECK_INT(i, v[ix].value);
  }

  COR_CHECK_INT(testParse("--ulong", "0xFFFFFFFFFFFFFFFF", NULL), CorArgsOk);
  COR_CHECK(ul == 0xFFFFFFFFFFFFFFFFULL);
}


COR_TEST(notANumber)
{
  const char* integerV[] = { "", "abc", "12x", "1.5", "0x", "0xg", "H'", "O'8", "B'2", "-", "1 " };
  const char* floatV[]   = { "", "abc", "1.5x", "1,5", "nan", "-nan" };
  char        said[256];

  testInit(vec);

  for (unsigned int ix = 0; ix < sizeof(integerV) / sizeof(integerV[0]); ix++)
  {
    COR_CHECK_INT(testParse("--int", integerV[ix], NULL), CorArgsInvalidValue);
    snprintf(said, sizeof(said), "prog: invalid value '%s' for integer option '--int'\n", integerV[ix]);
    COR_CHECK_STR(testOut, said);
  }

  for (unsigned int ix = 0; ix < sizeof(floatV) / sizeof(floatV[0]); ix++)
  {
    COR_CHECK_INT(testParse("--float", floatV[ix], NULL), CorArgsInvalidValue);
    snprintf(said, sizeof(said), "prog: invalid value '%s' for float option '--float'\n", floatV[ix]);
    COR_CHECK_STR(testOut, said);
  }
  COR_CHECK_INT(testParse("--float", "1e99", NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: invalid value for float option '--float'\n");
  COR_CHECK(f == 0);

  COR_CHECK_INT(testParse("--time", "P1Y", NULL), CorArgsInvalidValue);
  COR_CHECK_STR(testOut, "prog: invalid value 'P1Y' for duration option '--time': no years or months - their length varies (P30D, or PT1M for a minute)\n");
  COR_CHECK_INT(testParse("--time", "P36500D", NULL), CorArgsOutOfBounds);
  COR_CHECK_STR(testOut, "prog: value 3153600000 out of range for an int32 option (--time)\n");
}


COR_TEST(noValue)
{
  testInit(vec);
  COR_CHECK_INT(testParse("--bool", "--int", NULL), CorArgsValueMissing);
  COR_CHECK_STR(testOut, "prog: value missing for option '--int'\n");
  COR_CHECK_STR(corArgsErrorGet()->optionName, "--int");
  COR_CHECK_INT(corArgsErrorGet()->status, CorArgsValueMissing);
}


// -----------------------------------------------------------------------------
//
// The limits of the option
//
COR_TEST(integerLimits)
{
  const struct { CorArgType type; CorArgsStatus tooLow; CorArgsStatus tooHigh; } typeV[] =
  {
    { CorArgChar,   CorArgsCharOutOfMinLimit,   CorArgsCharOutOfMaxLimit   },
    { CorArgUChar,  CorArgsUCharOutOfMinLimit,  CorArgsUCharOutOfMaxLimit  },
    { CorArgShort,  CorArgsShortOutOfMinLimit,  CorArgsShortOutOfMaxLimit  },
    { CorArgUShort, CorArgsUShortOutOfMinLimit, CorArgsUShortOutOfMaxLimit },
    { CorArgInt,    CorArgsIntOutOfMinLimit,    CorArgsIntOutOfMaxLimit    },
    { CorArgUInt,   CorArgsUIntOutOfMinLimit,   CorArgsUIntOutOfMaxLimit   },
    { CorArgLong,   CorArgsLongOutOfMinLimit,   CorArgsLongOutOfMaxLimit   },
    { CorArgULong,  CorArgsULongOutOfMinLimit,  CorArgsULongOutOfMaxLimit  }
  };

  for (unsigned int ix = 0; ix < sizeof(typeV) / sizeof(typeV[0]); ix++)
  {
    static long long value;
    CorArgType       type = typeV[ix].type;
    CorArg           limited[] =
    {
      { "--min",  NULL, type, &value, CorArgOpt, _vp 7, _vp 5, NL,     "x" },
      { "--max",  NULL, type, &value, CorArgOpt, _vp 7, NL,    _vp 10, "x" },
      { "--both", NULL, type, &value, CorArgOpt, _vp 7, _vp 5, _vp 10, "x" },
      CORARGS_END
    };

    testInit(limited);
    value = 0;
    COR_CHECK_INT(testParse("--min", "5",  NULL), CorArgsOk);
    COR_CHECK_INT(value, 5);                                            // little endian: the same for every size
    COR_CHECK_INT(testParse("--max", "10", NULL), CorArgsOk);
    COR_CHECK_INT(testParse("--both", "5", "--both", "10", NULL), CorArgsOk);

    COR_CHECK_INT(testParse("--min", "4", NULL), typeV[ix].tooLow);
    COR_CHECK_STR(testOut, "prog: value 4 for option '--min' is inferior to 5, its lower limit\n");
    COR_CHECK_INT(testParse("--both", "4", NULL), typeV[ix].tooLow);
    COR_CHECK_STR(testOut, "prog: value 4 for option '--both' is inferior to its lower limit. Allowed range: 5-10\n");
    COR_CHECK_INT(testParse("--max", "11", NULL), typeV[ix].tooHigh);
    COR_CHECK_STR(testOut, "prog: value 11 for option '--max' exceeds 10, its upper limit\n");
    COR_CHECK_INT(testParse("--both", "11", NULL), typeV[ix].tooHigh);
    COR_CHECK_STR(testOut, "prog: value 11 for option '--both' exceeds its upper limit. Allowed range: 5-10\n");
    COR_CHECK_INT(value, 10);
  }
}


COR_TEST(durationLimits)
{
  CorArg limited[] =
  {
    { "--min",  NULL, CorArgDuration, &d, CorArgOpt, _vp 100, _vp 60, NL,        "x" },
    { "--max",  NULL, CorArgDuration, &d, CorArgOpt, _vp 100, NL,     _vp 3600,  "x" },
    { "--both", NULL, CorArgDuration, &d, CorArgOpt, _vp 100, _vp 60, _vp 3600,  "x" },
    CORARGS_END
  };

  testInit(limited);
  COR_CHECK_INT(testParse("--both", "PT1M", "--both", "PT1H", "--min", "60", "--max", "3600", NULL), CorArgsOk);
  COR_CHECK_INT(testParse("--min", "59", NULL), CorArgsIntOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value PT59S for option '--min' is inferior to PT1M, its lower limit\n");
  COR_CHECK_INT(testParse("--both", "59", NULL), CorArgsIntOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value PT59S for option '--both' is inferior to its lower limit. Allowed range: PT1M-PT1H\n");
  COR_CHECK_INT(testParse("--max", "PT2H", NULL), CorArgsIntOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value PT2H for option '--max' exceeds PT1H, its upper limit\n");
  COR_CHECK_INT(testParse("--both", "PT2H", NULL), CorArgsIntOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value PT2H for option '--both' exceeds its upper limit. Allowed range: PT1M-PT1H\n");
}


COR_TEST(floatLimits)
{
  CorArg limited[] =
  {
    { "--min",  NULL, CorArgFloat, &f, CorArgOpt, _vp 7, _vp -5, NL,     "x" },
    { "--max",  NULL, CorArgFloat, &f, CorArgOpt, _vp 7, NL,     _vp 10, "x" },
    { "--both", NULL, CorArgFloat, &f, CorArgOpt, _vp 7, _vp -5, _vp 10, "x" },
    CORARGS_END
  };

  testInit(limited);
  COR_CHECK_INT(testParse("--both", "-5", "--both", "10", "--min", "-4.5", "--max", "9.5", NULL), CorArgsOk);
  COR_CHECK_INT(testParse("--min", "-5.5", NULL), CorArgsFloatOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value -5.500000 for option '--min' is inferior to -5.000000, its lower limit\n");
  COR_CHECK_INT(testParse("--both", "-5.5", NULL), CorArgsFloatOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value -5.500000 for option '--both' is inferior to its lower limit. Allowed range: -5.000000-10.000000\n");
  COR_CHECK_INT(testParse("--max", "10.5", NULL), CorArgsFloatOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value 10.500000 for option '--max' exceeds 10.000000, its upper limit\n");
  COR_CHECK_INT(testParse("--both", "inf", NULL), CorArgsFloatOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value inf for option '--both' exceeds its upper limit. Allowed range: -5.000000-10.000000\n");
  COR_CHECK_INT(testParse("--both", "nan", NULL), CorArgsInvalidValue);
}


COR_TEST(stringLimits)                                                  // strcmp's order; NULL is no limit, as CORARGS_NL
{
  CorArg limited[] =
  {
    { "--min",     NULL, CorArgString, &s, CorArgOpt, "c", _vp "b", NL,      "x" },
    { "--max",     NULL, CorArgString, &s, CorArgOpt, "c", NL,      _vp "d", "x" },
    { "--minNull", NULL, CorArgString, &s, CorArgOpt, "c", _vp "b", NULL,    "x" },
    { "--maxNull", NULL, CorArgString, &s, CorArgOpt, "c", NULL,    _vp "d", "x" },
    { "--both",    NULL, CorArgString, &s, CorArgOpt, "c", _vp "b", _vp "d", "x" },
    CORARGS_END
  };

  testInit(limited);
  COR_CHECK_INT(testParse("--both", "b", "--both", "d", "--min", "z", "--max", "a", "--minNull", "z", "--maxNull", "a", NULL), CorArgsOk);

  COR_CHECK_INT(testParse("--min", "a", NULL), CorArgsStringOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value 'a' for option '--min' is inferior to 'b', its lower limit\n");
  COR_CHECK_INT(testParse("--minNull", "a", NULL), CorArgsStringOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value 'a' for option '--minNull' is inferior to 'b', its lower limit\n");
  COR_CHECK_INT(testParse("--both", "a", NULL), CorArgsStringOutOfMinLimit);
  COR_CHECK_STR(testOut, "prog: value 'a' for option '--both' is inferior to its lower limit. Allowed range: 'b' - 'd'\n");

  COR_CHECK_INT(testParse("--max", "da", NULL), CorArgsStringOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value 'da' for option '--max' exceeds 'd', its upper limit\n");
  COR_CHECK_INT(testParse("--maxNull", "da", NULL), CorArgsStringOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value 'da' for option '--maxNull' exceeds 'd', its upper limit\n");
  COR_CHECK_INT(testParse("--both", "da", NULL), CorArgsStringOutOfMaxLimit);
  COR_CHECK_STR(testOut, "prog: value 'da' for option '--both' exceeds its upper limit. Allowed range: 'b' - 'd'\n");
}


COR_TEST(onlyAShortName)                                                // the errors name it
{
  CorArg shortV[] =
  {
    { NULL, "-i", CorArgInt,      &i,  CorArgOpt, _vp 1,   _vp 1, _vp 9, "x" },
    { "",   "-c", CorArgUChar,    &uc, CorArgOpt, _vp 1,   NL,    NL,    "x" },
    { NULL, "-d", CorArgDuration, &d,  CorArgOpt, _vp 1,   _vp 1, NL,    "x" },
    { NULL, "-f", CorArgFloat,    &f,  CorArgOpt, _vp 1,   _vp 1, NL,    "x" },
    { NULL, "-s", CorArgString,   &s,  CorArgOpt, "c",     "b",   NL,    "x" },
    CORARGS_END
  };

  testInit(shortV);
  testParse("-i", "10", NULL);   COR_CHECK_STR(testOut, "prog: value 10 for option '-i' exceeds its upper limit. Allowed range: 1-9\n");
  testParse("-i", "x", NULL);    COR_CHECK_STR(testOut, "prog: invalid value 'x' for integer option '-i'\n");
  testParse("-i", NULL);         COR_CHECK_STR(testOut, "prog: value missing for option '-i'\n");
  testParse("-c", "256", NULL);  COR_CHECK_STR(testOut, "prog: value 256 out of range for a uint8 option (-c)\n");
  testParse("-d", "0", NULL);    COR_CHECK_STR(testOut, "prog: value PT0S for option '-d' is inferior to PT1S, its lower limit\n");
  testParse("-f", "0", NULL);    COR_CHECK_STR(testOut, "prog: value 0.000000 for option '-f' is inferior to 1.000000, its lower limit\n");
  testParse("-s", "a", NULL);    COR_CHECK_STR(testOut, "prog: value 'a' for option '-s' is inferior to 'b', its lower limit\n");
}


// -----------------------------------------------------------------------------
//
// The command line
//
COR_TEST(switchesInAGroup)
{
  testInit(vec);
  COR_CHECK_INT(testParse("-xvb", NULL), CorArgsOk);
  COR_CHECK_INT(b, true);
  COR_CHECK_INT(x, true);
  COR_CHECK_INT(corArgsBuiltinVerbose, true);
  COR_CHECK_INT(corArgInfoV[2].from, CorArgFromShortOption);
}


COR_TEST(unknownOptions)
{
  const char* optionV[] = { "--nope", "--no-such", "---", "-z", "-bz", "-bc", "-", "", "word", "-bzz", "--port=7" };

  testInit(vec);
  for (unsigned int ix = 0; ix < sizeof(optionV) / sizeof(optionV[0]); ix++)
  {
    char said[128];
    int  len = snprintf(said, sizeof(said), "prog: unrecognized option: %s\nUsage: prog  [--usage/-u (usage)]\n", optionV[ix]);

    COR_CHECK_INT(testParseExit(optionV[ix], NULL), 1);
    testOut[len] = 0;
    COR_CHECK_STR(testOut, said);
  }

  COR_CHECK_INT(testParseExit("-bxb", NULL), 1);
  COR_CHECK_STR(testOut, "prog: repeated boolean option: -b\n");
}


COR_TEST(aRequiredOption)
{
  CorArg required[] =
  {
    { "--version", NULL, CorArgBool,   &b, CorArgReq, NULL, NULL, NULL, "an action option is never required" },
    { "--off",     NULL, CorArgString, &s, CorArgReq, NULL, NULL, NULL, "nor is a disabled one" },
    { "--file",    NULL, CorArgString, &s, CorArgReq, NULL, NULL, NULL, "file" },
    { "",          "-n", CorArgInt,    &i, CorArgReq, NULL, NL,   NL,   "number" },
    CORARGS_SEPARATOR("x"),
    CORARGS_END
  };

  testInit(required);
  corArgInfoV[4].disabled = true;

  COR_CHECK_INT(testParseExit(NULL), 1);
  COR_CHECK_INT(strncmp(testOut, "prog: missing required option: --file\nUsage: prog  ", 51), 0);
  COR_CHECK_INT(testParseExit("--file", "x", NULL), 1);
  COR_CHECK_INT(strncmp(testOut, "prog: missing required option: -n\nUsage: prog  ", 47), 0);
  COR_CHECK_INT(testParseExit("--file", "x", "-n", "1", NULL), -1);

  setenv("T_FILE", "x", 1);
  setenv("T_N", "2", 1);
  testInit(required);
  corArgInfoV[4].disabled = true;
  COR_CHECK_INT(testParseExit(NULL), -1);
  COR_CHECK_INT(i, 2);
}


#define USAGE    "Usage: prog  [--usage/-u (usage)]\n"
#define EXTUSAGE "  --usage   (-u)           Optional"

static void usageExpected(const char* start, int exitCode, int got)
{
  COR_CHECK_INT(got, exitCode);
  testOut[strlen(start)] = 0;
  COR_CHECK_STR(testOut, start);
}

COR_TEST(theUsage)                                                      // printed first, whatever else the command line holds
{
  testInit(vec);
  usageExpected(USAGE,    0, testParseExit("-u", NULL));
  usageExpected(USAGE,    0, testParseExit("--int", "x", "--usage", NULL));
  usageExpected(USAGE,    0, testParseExit("-bu", "--nope", NULL));
  usageExpected(EXTUSAGE, 0, testParseExit("--Usage", NULL));
  usageExpected(EXTUSAGE, 0, testParseExit("--int", "x", "-xU", NULL));

  COR_CHECK_INT(testParse("--string", "-u", NULL), CorArgsOk);          // a value, not the option
  COR_CHECK_STR(s, "-u");

  setenv("T_INT", "x", 1);
  testInit(vec);
  usageExpected(USAGE, 0, testParseExit("-u", NULL));

  corArgsConfig(CorArgsExitOnUsageExitCode, "17");
  usageExpected(USAGE,    17, testParseExit("-u", NULL));
  usageExpected(EXTUSAGE, 17, testParseExit("-U", NULL));
}


COR_TEST(theUsageWithoutTheExit)
{
  testInit(vec);
  corArgsConfig(CorArgsExitOnUsage, "off");
  COR_CHECK_INT(testParse("-u", "--int", "3", NULL), CorArgsOk);
  COR_CHECK_INT(i, 3);
  COR_CHECK_INT(strncmp(testOut, USAGE, sizeof(USAGE) - 1), 0);

  testInit(vec);
  COR_CHECK_INT(testParse("-U", NULL), CorArgsOk);
  COR_CHECK_INT(strncmp(testOut, EXTUSAGE, sizeof(EXTUSAGE) - 1), 0);
}


COR_TEST(theOriginOfAValue)
{
  testInit(vec);
  testParse("--bool", "-s", "x", NULL);
  COR_CHECK_INT(corArgInfoV[3].from, CorArgFromLongOption);
  COR_CHECK_INT(corArgInfoV[4].from, CorArgFromDefaultValue);
  COR_CHECK_INT(corArgInfoV[7].from, CorArgFromShortOption);
}


#if defined(__linux__)
static char* noMemory(const char* text)
{
  (void) text;
  return NULL;
}

#if defined(__linux__)    // mocks
COR_TEST(outOfMemory)                                                   // for the copy of a group of switches
{
  testInit(vec);
  strdupMock = noMemory;
  COR_CHECK_INT(testParse("-xb", NULL), CorArgsOutOfMemory);
}
#endif
#endif  // mocks
