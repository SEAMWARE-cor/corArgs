// -----------------------------------------------------------------------------
//
// FILE                  corArgInfoPopulate.c - populate the CorArgInfo vector
//
// AUTHOR                Ken Zangelin
//
// Copyright 2024 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <string.h>                    // memset, memcpy, strcmp, strlen
#include <stdbool.h>                   // bool

#include "corBase/corLibLog.h"         // COR_LIB_*

#include "corArgs/CorArgInfo.h"        // CorArgInfo
#include "corArgs/corArgsConfig.h"     // corArgsPrefix
#include "corArgs/corArgInfoPopulate.h"    // Own interface



// -----------------------------------------------------------------------------
//
// corArgsActionOption - is longName an action option: one that does something and exits (--usage,
// --Usage, --version) instead of setting a value the program then runs with
//
bool corArgsActionOption(const char* longName)
{
  if (longName == NULL)
    return false;

  return (strcmp(longName, "--usage") == 0) || (strcmp(longName, "--Usage") == 0) || (strcmp(longName, "--version") == 0);
}



// -----------------------------------------------------------------------------
//
// corArgInfoName -
//
const char* corArgInfoName(const CorArgInfo* infoP)
{
  return ((infoP->longName != NULL) && (infoP->longName[0] != 0)) ? infoP->longName : infoP->shortName;
}



// -----------------------------------------------------------------------------
//
// corArgInfoPopulate - populate the CorArgInfo vector
//
void corArgInfoPopulate(CorArgInfo* corArgInfoV, CorArg* kargV, bool builtin, int* ixP)
{
  int ix   = 0;    // Index in kargV (input)
  int kiIx = *ixP; // Index in corArgInfoV (output)

  while (kargV[ix].type != CorArgEnd)
  {
    // Separator: just copy type + description, skip everything else
    if (kargV[ix].type == CorArgSeparator)
    {
      memset(&corArgInfoV[kiIx], 0, sizeof(CorArgInfo));
      corArgInfoV[kiIx].type      = CorArgSeparator;
      corArgInfoV[kiIx].description = (char*) kargV[ix].description;
      ++ix;
      ++kiIx;
      continue;
    }

    corArgInfoV[kiIx].builtin    = builtin;
    corArgInfoV[kiIx].disabled   = false;
    corArgInfoV[kiIx].from       = CorArgFromDefaultValue;

    corArgInfoV[kiIx].longName   = (char*) kargV[ix].longName;
    corArgInfoV[kiIx].shortName  = (char*) kargV[ix].shortName;
    corArgInfoV[kiIx].type       = kargV[ix].type;
    corArgInfoV[kiIx].valueP     = kargV[ix].valueP;
    corArgInfoV[kiIx].sort       = kargV[ix].sort;
    corArgInfoV[kiIx].def        = kargV[ix].def;
    corArgInfoV[kiIx].min        = kargV[ix].min;
    corArgInfoV[kiIx].max        = kargV[ix].max;
    corArgInfoV[kiIx].description  = (char*) kargV[ix].description;


    //
    // Build env var from longName and corArgsPrefix
    //
    // An ACTION option has no env var - not listed by --Usage, not read: --usage and --Usage (the
    // builtins) and --version (a program's own, answered before corArgsInit from the command line
    // alone). They do something and exit; a variable left in the environment would make every start
    // of the program do it instead of what it was started for.
    //
    if (corArgsActionOption(corArgInfoV[kiIx].longName) == true)
    {
      corArgInfoV[kiIx].envVar[0] = 0;

      ++ix;
      ++kiIx;

      continue;
    }
    
    int   prefixLen   = (corArgsPrefix == NULL)? 0 : strlen(corArgsPrefix);
    int   onIx        = 0;  // index of optName
    const char* optName = corArgInfoName(&corArgInfoV[kiIx]);

    //
    // The variable's name is cut where the room for it ends
    //
    if (prefixLen > (int) sizeof(corArgInfoV[kiIx].envVar) - 1)
      prefixLen = sizeof(corArgInfoV[kiIx].envVar) - 1;

    if (prefixLen > 0)
      memcpy(corArgInfoV[kiIx].envVar, corArgsPrefix, prefixLen);

    // If double '-' initially, skip one of the hyphens
    if ((optName[0] == '-') && (optName[1] == '-'))
      ++optName;

    //
    // The hyphen left becomes the underscore between the prefix and the name ("CORAINE" + "-port" ->
    // CORAINE_PORT) - unless the prefix brings its own: "C3_" + "port" -> C3_PORT, not C3__PORT
    //
    if ((prefixLen > 0) && (corArgsPrefix[prefixLen - 1] == '_') && (optName[0] == '-'))
      ++optName;

    while (prefixLen + onIx < (int) sizeof(corArgInfoV[kiIx].envVar) - 1)   // room for the terminating zero
    {
      char c = optName[onIx];

      if (c == 0)
        break;

      //
      // toupper + avoid forbidden chars.
      // Also, first char cannot be a digit if prefix is empty
      // All non [a-zA-Z0-0_] are transformed to underscores
      //
      if ((c >= 'A') && (c <= 'Z'))
        ;  // Keep as is
      else if ((c >= 'a') && (c <= 'z'))
        c = c - ('a' - 'A');
      else if ((onIx == 0) && (prefixLen == 0) && ((c >= '0') && (c <= '9')))     // corArgsPrefix may be NULL
        c = '_';
      else if (c == '_')
        ;  // OK
      else if (c == '-')
        c = '_';  // OK
      else if ((c >= '0') && (c <= '9'))
        ;  // OK
      else
        c = '_';

      corArgInfoV[kiIx].envVar[prefixLen + onIx] = c;

      ++onIx;
    }

    corArgInfoV[kiIx].envVar[prefixLen + onIx] = 0;
    COR_LIB_V("Env var for '%s': %s", corArgInfoV[kiIx].longName, corArgInfoV[kiIx].envVar);

    ++ix;
    ++kiIx;
  }

  *ixP = kiIx;
}
