//
// FILE            corArgsDurationTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                      // snprintf
#include <stdlib.h>                     // malloc, free
#include <string.h>                     // strlen, memcpy

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corArgs/corArgsDuration.h"

#define CENTURY (100LL * 366 * 86400)


static long long seconds(const char* text)                              // -1: refused
{
  long long   s   = -7;
  const char* why = "not set";
  bool        ok  = corArgsDurationParse(text, &s, &why);

  COR_CHECK((ok == true) ? (why == NULL) : (why != NULL));
  COR_CHECK((ok == true) ? (s >= 0) : (s == -7));                       // refused: the seconds are not touched

  return (ok == true) ? s : -1;
}

static const char* why(const char* text)
{
  long long   s;
  const char* whyP = NULL;

  return (corArgsDurationParse(text, &s, &whyP) == true) ? "taken" : whyP;
}


COR_TEST(plainSeconds)
{
  COR_CHECK_INT(seconds("0"),          0);
  COR_CHECK_INT(seconds("007"),        7);
  COR_CHECK_INT(seconds("3600"),       3600);
  COR_CHECK_INT(seconds("3162240000"), CENTURY);
  COR_CHECK_STR(why("3162240001"),             "longer than a hundred years");
  COR_CHECK_STR(why("99999999999999999999999"), "longer than a hundred years");
  COR_CHECK_STR(why("12h"),  "seconds are digits only - or an ISO 8601 duration (PT12H, P1D)");
  COR_CHECK_STR(why("1.5"),  "seconds are digits only - or an ISO 8601 duration (PT12H, P1D)");
  COR_CHECK_STR(why("1 "),   "seconds are digits only - or an ISO 8601 duration (PT12H, P1D)");
}


COR_TEST(iso8601)
{
  COR_CHECK_INT(seconds("PT0S"),             0);
  COR_CHECK_INT(seconds("PT30S"),            30);
  COR_CHECK_INT(seconds("PT15M"),            900);
  COR_CHECK_INT(seconds("PT12H"),            43200);
  COR_CHECK_INT(seconds("P1D"),              86400);
  COR_CHECK_INT(seconds("P2W"),              1209600);
  COR_CHECK_INT(seconds("P1W1DT1H1M1S"),     8 * 86400 + 3661);
  COR_CHECK_INT(seconds("PT90M"),            5400);
  COR_CHECK_INT(seconds("PT1H30S"),          3630);
  COR_CHECK_INT(seconds("p1dt2h"),           86400 + 7200);
  COR_CHECK_INT(seconds("P36600D"),          CENTURY);
  COR_CHECK_STR(why("P36600DT1S"),  "longer than a hundred years");
  COR_CHECK_STR(why("P36601D"),     "longer than a hundred years");
  COR_CHECK_STR(why("PT99999999999999999999S"), "longer than a hundred years");
  COR_CHECK_STR(why("P3162240000W"), "longer than a hundred years");
}


COR_TEST(refused)
{
  COR_CHECK_STR(why(NULL),      "empty");
  COR_CHECK_STR(why(""),        "empty");
  COR_CHECK_STR(why("-5"),      "seconds, or an ISO 8601 duration - it starts with P (PT12H, P1D)");
  COR_CHECK_STR(why("T1H"),     "seconds, or an ISO 8601 duration - it starts with P (PT12H, P1D)");
  COR_CHECK_STR(why("P"),       "P alone says nothing (PT0S, P1D)");
  COR_CHECK_STR(why("PT"),      "nothing after T (PT12H)");
  COR_CHECK_STR(why("P1DT"),    "nothing after T (PT12H)");
  COR_CHECK_STR(why("PTT1H"),   "a second T");
  COR_CHECK_STR(why("PT1HT1M"), "a second T");
  COR_CHECK_STR(why("PD"),      "a number before each designator (P1D, PT12H)");
  COR_CHECK_STR(why("P-1D"),    "a number before each designator (P1D, PT12H)");
  COR_CHECK_STR(why("PT1.5H"),  "whole numbers only (PT90M, not PT1.5H)");
  COR_CHECK_STR(why("PT1,5H"),  "whole numbers only (PT90M, not PT1.5H)");
  COR_CHECK_STR(why("P1"),      "a number without its designator (P1D, PT12H)");
  COR_CHECK_STR(why("P1Y"),     "no years or months - their length varies (P30D, or PT1M for a minute)");
  COR_CHECK_STR(why("P1m"),     "no years or months - their length varies (P30D, or PT1M for a minute)");
  COR_CHECK_STR(why("P1H"),     "hours, minutes and seconds come after T (PT12H)");
  COR_CHECK_STR(why("P1S"),     "hours, minutes and seconds come after T (PT12H)");
  COR_CHECK_STR(why("P1X"),     "before T: W or D (P1D)");
  COR_CHECK_STR(why("PT1D"),    "after T: H, M or S (PT12H)");
  COR_CHECK_STR(why("P1D1W"),   "the designators in order: W D, then T H M S");
  COR_CHECK_STR(why("P1D1D"),   "the designators in order: W D, then T H M S");
  COR_CHECK_STR(why("PT1S1H"),  "the designators in order: W D, then T H M S");
}


COR_TEST(everyByteAndTruncation)                                        // no read past the end: the text is a block of its exact size
{
  const char* text = "P1W2DT3H4M5S";
  int         len  = strlen(text);

  for (int cut = 0; cut <= len; cut++)
  {
    char* copy = (char*) malloc(cut + 1);

    memcpy(copy, text, cut);
    copy[cut] = 0;
    seconds(copy);

    for (int ix = 0; ix < cut; ix++)
    {
      for (int c = 1; c < 256; c++)
      {
        copy[ix] = (char) c;

        long long s = seconds(copy);
        COR_CHECK((s >= -1) && (s <= CENTURY));
      }
      copy[ix] = text[ix];
    }
    free(copy);
  }
}


COR_TEST(asText)
{
  char buf[64];

  COR_CHECK_STR(corArgsDurationText(0,        buf, sizeof(buf)), "PT0S");
  COR_CHECK_STR(corArgsDurationText(59,       buf, sizeof(buf)), "PT59S");
  COR_CHECK_STR(corArgsDurationText(5400,     buf, sizeof(buf)), "PT1H30M");
  COR_CHECK_STR(corArgsDurationText(43200,    buf, sizeof(buf)), "PT12H");
  COR_CHECK_STR(corArgsDurationText(86400,    buf, sizeof(buf)), "P1D");
  COR_CHECK_STR(corArgsDurationText(90061,    buf, sizeof(buf)), "P1DT1H1M1S");
  COR_CHECK_STR(corArgsDurationText(-5,       buf, sizeof(buf)), "-5");
  COR_CHECK_STR(corArgsDurationText(0x7FFFFFFFFFFFFFFF, buf, sizeof(buf)), "P106751991167300DT15H30M7S");
}


COR_TEST(thereAndBack)
{
  for (long long s = 0; s < CENTURY; s = s * 2 + 7)
  {
    char buf[64];

    COR_CHECK_INT(seconds(corArgsDurationText(s, buf, sizeof(buf))), s);
  }
}


COR_TEST(everyBufferSize)
{
  const char* text = "P1DT1H1M1S";

  for (int size = 1; size <= (int) strlen(text) + 1; size++)
  {
    char* buf = (char*) malloc(size);
    char  start[32];

    snprintf(start, sizeof(start), "%.*s", size - 1, text);
    COR_CHECK_STR(corArgsDurationText(90061, buf, size), start);
    free(buf);
  }
}
