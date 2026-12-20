//
// FILE            corArgsSecret.c
//
// Copyright 2026 Seamware
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                     // snprintf
#include <stdbool.h>                   // bool
#include <string.h>                    // strcmp

#include "corArgs/CorArgInfo.h"        // CorArgInfo
#include "corArgs/corArgsInit.h"       // corArgInfoV
#include "corArgs/corArgsGlobals.h"    // corArgsProgName, corArgsEnvError, corArgsEnvStatus, corArgsEnvErrorValueP
#include "corArgs/CorArgsStatus.h"     // CorArgsStatus, corArgsStatus

#include "corArgs/corArgsSecret.h"     // Own interface



// -----------------------------------------------------------------------------
//
// corArgsSecret -
//
// An option is marked after corArgsInit/corArgsAdd - which already read the environment: a value of it the
// environment held and that was refused is in corArgsEnvError, shown. That text is rewritten, the value left out.
//
bool corArgsSecret(const char* longName)
{
  if ((corArgInfoV == NULL) || (longName == NULL))
    return false;

  for (int ix = 0; corArgInfoV[ix].type != CorArgEnd; ix++)
  {
    if ((corArgInfoV[ix].longName != NULL) && (strcmp(corArgInfoV[ix].longName, longName) == 0))
    {
      corArgInfoV[ix].secret = true;

      if ((corArgsEnvStatus != CorArgsOk) && (corArgsEnvErrorValueP == corArgInfoV[ix].valueP))
        snprintf(corArgsEnvError, sizeof(corArgsEnvError), "%s: option '%s': %s - the value is not shown\n%s: (from the environment variable %s)\n",
                 corArgsProgName, longName, corArgsStatus(corArgsEnvStatus), corArgsProgName, corArgInfoV[ix].envVar);

      return true;
    }
  }

  return false;
}
