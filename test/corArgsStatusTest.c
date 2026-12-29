//
// FILE            corArgsStatusTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                     // strcmp

#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corArgs/CorArgsStatus.h"


COR_TEST(texts)
{
  COR_CHECK_STR(corArgsStatus(CorArgsOk),                   "ok");
  COR_CHECK_STR(corArgsStatus(CorArgsBadParam),             "bad parameter");
  COR_CHECK_STR(corArgsStatus(CorArgsValueMissing),         "value missing");
  COR_CHECK_STR(corArgsStatus(CorArgsInvalidValue),         "invalid value");
  COR_CHECK_STR(corArgsStatus(CorArgsInvalidConfigItem),    "invalid config Item");
  COR_CHECK_STR(corArgsStatus(CorArgsOutOfMemory),          "out of memory");
  COR_CHECK_STR(corArgsStatus(CorArgsOutOfBounds),          "out of bounds");
  COR_CHECK_STR(corArgsStatus(CorArgsCharOutOfMinLimit),    "char out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsShortOutOfMinLimit),   "short out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsIntOutOfMinLimit),     "int out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsLongOutOfMinLimit),    "long out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUCharOutOfMinLimit),   "unsigned char out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUShortOutOfMinLimit),  "unsigned short out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUIntOutOfMinLimit),    "unsigned int out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsULongOutOfMinLimit),   "unsigned long out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsFloatOutOfMinLimit),   "float out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsStringOutOfMinLimit),  "string out of min limit");
  COR_CHECK_STR(corArgsStatus(CorArgsCharOutOfMaxLimit),    "char out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsShortOutOfMaxLimit),   "short out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsIntOutOfMaxLimit),     "int out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsLongOutOfMaxLimit),    "long out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUCharOutOfMaxLimit),   "unsigned char out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUShortOutOfMaxLimit),  "unsigned short out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsUIntOutOfMaxLimit),    "unsigned int out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsULongOutOfMaxLimit),   "unsigned long out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsFloatOutOfMaxLimit),   "float out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsStringOutOfMaxLimit),  "string out of max limit");
  COR_CHECK_STR(corArgsStatus(CorArgsNameTaken),            "name taken");
  COR_CHECK_STR(corArgsStatus((CorArgsStatus) 1000),        "Unknown Error");
}


COR_TEST(noTwoTheSame)
{
  for (int a = CorArgsOk; a <= CorArgsNameTaken; a++)
  {
    for (int b = a + 1; b <= CorArgsNameTaken; b++)
      COR_CHECK(strcmp(corArgsStatus((CorArgsStatus) a), corArgsStatus((CorArgsStatus) b)) != 0);
  }
}
