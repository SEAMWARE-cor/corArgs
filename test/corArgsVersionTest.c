//
// FILE            corArgsVersionTest.c
//
// AUTHOR          Ken Zangelin
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include "corBase/corUnitTest.h"        // COR_TEST, COR_CHECK*
#include "corArgs/version.h"


COR_TEST(theVersion)
{
  COR_CHECK_STR(corArgsVersion, CORARGS_VERSION);
}
