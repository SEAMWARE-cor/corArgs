// -----------------------------------------------------------------------------
//
// FILE                  corArgsAdd.c - add arguments after corArgsInit
//
// AUTHOR                Ken Zangelin
//
// Copyright 2026 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdlib.h>                    // realloc
#include <string.h>                    // memset
#include <stdbool.h>                   // bool


#include "corArgs/CorArgsStatus.h"     // CorArgsStatus
#include "corArgs/CorArgsError.h"      // CORARGS_ERROR_PUSH
#include "corArgs/CorArg.h"            // CorArg
#include "corArgs/CorArgInfo.h"        // CorArgInfo
#include "corArgs/corArgInfoPopulate.h"    // corArgInfoPopulate
#include "corArgs/corArgsInit.h"       // corArgInfoV, corArgsDefaultsApply, corArgsEnvApply
#include "corArgs/corArgsAdd.h"        // Own interface



// -----------------------------------------------------------------------------
//
// corArgsAdd -
//
CorArgsStatus corArgsAdd(CorArg* kargV)
{
  if (kargV == NULL)
    return CorArgsOk;

  if (corArgInfoV == NULL)
  {
    CORARGS_ERROR_PUSH("global", CorArgsBadParam, "corArgsAdd called before corArgsInit");
    return CorArgsBadParam;
  }

  // Count existing entries
  int existing = 0;
  while (corArgInfoV[existing].type != CorArgEnd)
    existing++;

  // Count new entries
  int newCount = 0;
  while (kargV[newCount].type != CorArgEnd)
    newCount++;

  if (newCount == 0)
    return CorArgsOk;

  // Realloc to fit existing + new + 1 (for CorArgEnd sentinel)
  int total = existing + newCount + 1;
  CorArgInfo* newV = (CorArgInfo*) realloc(corArgInfoV, total * sizeof(CorArgInfo));

  if (newV == NULL)
  {
    CORARGS_ERROR_PUSH("global", CorArgsOutOfMemory, "realloc in corArgsAdd");
    return CorArgsOutOfMemory;
  }

  corArgInfoV = newV;

  //
  // The new entries zeroed, as corArgsInit's calloc gives them: corArgInfoPopulate sets the fields it
  // copies from kargV, not 'secret', and of a separator only its type and description
  //
  memset(&corArgInfoV[existing], 0, (total - existing) * sizeof(CorArgInfo));

  // Populate the new entries starting at 'existing'
  int ix = existing;
  corArgInfoPopulate(corArgInfoV, kargV, false, &ix);

  // Mark end
  corArgInfoV[ix].type = CorArgEnd;

  corArgsDefaultsApply(&corArgInfoV[existing]);

  //
  // The environment's values for them: corArgsInit applied it to the table it had - these were not in it
  //
  return corArgsEnvApply(&corArgInfoV[existing]);
}
