// -----------------------------------------------------------------------------
//
// FILE                  corArgsInit.c - initialize command line argument parsing
//
// AUTHOR                Ken Zangelin
//
// Copyright 2024 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//
#include <stdio.h>                     // printf
#include <stdlib.h>                    // calloc, getenv, malloc, free
#include <stdbool.h>                   // bool
#include <string.h>                    // strcmp, strlen, memcpy, strerror
#include <errno.h>                     // errno

#include "corBase/corLibLog.h"         // COR_LIB_*
#include "corBase/corFileReadInto.h"   // corFileReadInto
#include "corBase/corMacros.h"         // COR_VEC_SIZE

#include "corArgs/corArgsParse.h"     // corArgsValueSet, corArgsSay
#include "corArgs/CorArgsStatus.h"     // CorArgsStatus
#include "corArgs/CorArgsError.h"      // CORARGS_ERROR_PUSH
#include "corArgs/CorArg.h"            // CorArg
#include "corArgs/corArgsGlobals.h"    // corArgsProgName, corArgsEnvStatus, corArgsEnvReading
#include "corArgs/corArgsBuiltins.h"   // corArgsBuiltins
#include "corArgs/corArgsConfig.h"     // Config vars
#include "corArgs/corArgInfoPopulate.h"    // corArgInfoPopulate, corArgInfoName
#include "corArgs/CorArgsError.h"      // CORARGS_ERROR_PUSH
#include "corArgs/corArgsInit.h"       // Own interface



// -----------------------------------------------------------------------------
//
// Definitions for min/max values of builtin C integer types
//
#define CHAR_MIN        (signed char) 0x80      // signed: a plain char is unsigned on ARM
#define CHAR_MAX        (signed char) 0x7F
#define UCHAR_MIN       (unsigned char) 0
#define UCHAR_MAX       (unsigned char) 0xFF
#define SHORT_MIN       (short) 0x8000
#define SHORT_MAX       (short) 0x7FFF
#define USHORT_MIN      (unsigned short) 0
#define USHORT_MAX      (unsigned short) 0xFFFF
#define INT_MIN         (int) 0x80000000
#define INT_MAX         (int) 0x7FFFFFFF
#define UINT_MIN        (unsigned int) 0
#define UINT_MAX        (unsigned int) 0xFFFFFFFF
#define LONG_MIN        (long long) 0x8000000000000000
#define LONG_MAX        (long long) 0x7FFFFFFFFFFFFFFF
#define ULONG_MIN       (unsigned long long) 0x0000000000000000
#define ULONG_MAX       (unsigned long long) 0xFFFFFFFFFFFFFFFF



// -----------------------------------------------------------------------------
//
// corArgInfoV -
//
CorArgInfo* corArgInfoV;



// -----------------------------------------------------------------------------
//
// outOfBound - 
//
static bool outOfBound
(
  CorArgType          type,
  long long           sVal,
  unsigned long long  uVal,
  char**              errorString
)
{
  switch (type)
  {
  case CorArgBool:
  case CorArgFloat:
  case CorArgString:
  case CorArgEnd:
  case CorArgSeparator:  // a section heading, not an option: no value of any kind
    return false;

  case CorArgChar:
    if (sVal < CHAR_MIN)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }

    if (sVal > CHAR_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgShort:
    if (sVal < SHORT_MIN)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }

    if (sVal > SHORT_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgInt:
  case CorArgDuration:
    COR_LIB_V("sVal:    %lld", sVal);
    COR_LIB_V("INT_MIN: %d", INT_MIN);
    COR_LIB_V("INT_MAX: %d", INT_MAX);

    if (sVal < INT_MIN)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }

    if (sVal > INT_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgUChar:
    if (sVal < 0)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }

    if (uVal > UCHAR_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgUShort:
    if (sVal < 0)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }
    
    if (uVal > USHORT_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgUInt:
    if (sVal < 0)
    {
      *errorString = "lower than minimum value for type";
      return true;
    }
    
    if (uVal > UINT_MAX)
    {
      *errorString = "higher than maximum value for type";
      return true;
    }
    break;

  case CorArgULong:
  case CorArgLong:
    break;
  }

  return false;   // Meaning: NOT out-of-bounds (== OK)
}



// -----------------------------------------------------------------------------
//
// hasName - a name NULL or empty is no name
//
static bool hasName(const char* name)
{
  return (name != NULL) && (name[0] != 0);
}



// -----------------------------------------------------------------------------
//
// corArgVectorCheck - check that the user input vector is OK
//
// 1.  No longName nor shortName
// 2.  User option with the same longName/shortName as a builtin (4 combinations)?
// 3.  User option with the same longName/shortName as some other user option (4 combinations)?
// 4.  Default value and range limits within min/max for its type?
// 5.  Range OK? (min <= max)
// 6.  Default value within its max/min range?
// 7.  Invalid CorArgType (compiler should warn - typecasts get thru that)
// 8.  NULL valueP
// 9.  Invalid CorArgSort (compiler should warn - typecasts get thru that)
// 10. NULL description
//
static CorArgsStatus corArgVectorCheck(CorArg* kiV)
{
  int kiIx = 0;

  COR_LIB_V("In corArgVectorCheck");
  
  //
  // 1. Any user option with neither longName nor shortName?
  //
  COR_LIB_V("corArgVectorCheck: Any user option with neither longName nor shortName?");
  while (kiV[kiIx].type != CorArgEnd)
  {
    if (kiV[kiIx].type == CorArgSeparator)  // a section heading (CORARGS_SEPARATOR) has no name
    {
      ++kiIx;
      continue;
    }

    if ((hasName(kiV[kiIx].longName) == false) && (hasName(kiV[kiIx].shortName) == false))
    {
      CORARGS_ERROR_PUSH("No Name", CorArgsBadParam, "Option without name");
      return CorArgsBadParam;
    }

    ++kiIx;
  }


  //
  // 2. Any user option with the same longName/shortName as a builtin?
  //
  COR_LIB_V("corArgVectorCheck: Any user option with the same longName/shortName as a builtin?");
  kiIx = 0;
  while (kiV[kiIx].type != CorArgEnd)
  {
    int bIx = 0;

    while (corArgsBuiltins[bIx].type != CorArgEnd)
    {
      if (hasName(kiV[kiIx].longName) == true)
      {
        if (strcmp(kiV[kiIx].longName, corArgsBuiltins[bIx].longName) == 0)
        {
          CORARGS_ERROR_PUSH(kiV[kiIx].longName, CorArgsNameTaken, "Option long-name already in use (by builtin long-name)");
          return CorArgsNameTaken;
        }
        
        if (strcmp(kiV[kiIx].longName, corArgsBuiltins[bIx].shortName) == 0)
        {
          CORARGS_ERROR_PUSH(kiV[kiIx].longName, CorArgsNameTaken, "Option long-name already in use (by builtin short-name)");
          return CorArgsNameTaken;
        }
      }

      if (hasName(kiV[kiIx].shortName) == true)
      {
        if (strcmp(kiV[kiIx].shortName, corArgsBuiltins[bIx].longName) == 0)
        {
          CORARGS_ERROR_PUSH(kiV[kiIx].shortName, CorArgsNameTaken, "Option short-name already in use (by builtin long-name)");
          return CorArgsNameTaken;
        }

        if (strcmp(kiV[kiIx].shortName, corArgsBuiltins[bIx].shortName) == 0)
        {
          CORARGS_ERROR_PUSH(kiV[kiIx].shortName, CorArgsNameTaken, "Option short-name already in use (by builtin short-name)");
          return CorArgsNameTaken;
        }
      }

      ++bIx;
    }

    ++kiIx;
  }


  //
  // 3. Any user option with the same longName/shortName as some other user option?
  //
  COR_LIB_V("corArgVectorCheck: Any user option with the same longName/shortName some other user option?");
  int ix1 = 0;
  while (kiV[ix1].type != CorArgEnd)
  {
    int ix2 = 0;

    while (kiV[ix2].type != CorArgEnd)
    {
      if (ix1 == ix2)  // Will not compare an option to itself
      {
        ++ix2;
        continue;
      }
      
      if (hasName(kiV[ix1].longName) == true)
      {
        COR_LIB_V("Testing longName '%s'", kiV[ix1].longName);
        if (hasName(kiV[ix2].longName) == true)
        {
          COR_LIB_V("Checking against longName '%s'", kiV[ix2].longName);
          if (strcmp(kiV[ix1].longName, kiV[ix2].longName) == 0)
          {
            CORARGS_ERROR_PUSH(kiV[ix1].longName, CorArgsNameTaken, "Option long-name already in use (by other options long-name)");
            return CorArgsNameTaken;
          }
        }

        if (hasName(kiV[ix2].shortName) == true)
        {
          COR_LIB_V("Checking against shortName '%s'", kiV[ix2].shortName);
          if (strcmp(kiV[ix1].longName, kiV[ix2].shortName) == 0)
          {
            CORARGS_ERROR_PUSH(kiV[ix1].longName, CorArgsNameTaken, "Option long-name already in use (by other options short-name)");
            return CorArgsNameTaken;
          }
        }
      }

      if (hasName(kiV[ix1].shortName) == true)
      {
        COR_LIB_V("Testing shortName '%s'", kiV[ix1].shortName);
        if (hasName(kiV[ix2].longName) == true)
        {
          COR_LIB_V("Checking against longName '%s'", kiV[ix2].longName);
          if (strcmp(kiV[ix1].shortName, kiV[ix2].longName) == 0)
          {
            CORARGS_ERROR_PUSH(kiV[ix1].shortName, CorArgsNameTaken, "Option short-name already in use (by other options long-name)");
            return CorArgsNameTaken;
          }
        }

        if (hasName(kiV[ix2].shortName) == true)
        {
          COR_LIB_V("Checking against shortName '%s'", kiV[ix2].shortName);
          if (strcmp(kiV[ix1].shortName, kiV[ix2].shortName) == 0)
          {
            CORARGS_ERROR_PUSH(kiV[ix1].shortName, CorArgsNameTaken, "Option short-name already in use (by other options short-name)");
            return CorArgsNameTaken;
          }
        }
      }

      ++ix2;
    }

    ++ix1;
  }


  //
  // 4. Default value and range limits within min/max for its type?
  //    E.g. a max-value of 256 for a CorArgUChar is an error as an 8-bit value is 0-255
  //
  COR_LIB_V("corArgVectorCheck: Default+Range-Limits within min/max for type?");
  int ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char*               name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;
    long long           sMin   = (long long) kiV[ix].min;
    unsigned long long  uMin   = (unsigned long long) kiV[ix].min;
    long long           sMax   = (long long) kiV[ix].max;
    unsigned long long  uMax   = (unsigned long long) kiV[ix].max;
    long long           sDef   = (long long) kiV[ix].def;
    unsigned long long  uDef   = (unsigned long long) kiV[ix].def;
    char*               errorString;

    // Min limit out of bounds?
    if (sMin != CORARGS_NL_NUMBER)
    {
      COR_LIB_V("sMin:      %lld (0x%llx)", sMin, sMin);
      COR_LIB_V("LONG_MIN:  %lld (0x%llx)", LONG_MIN, LONG_MIN);
      COR_LIB_V("uMin:      %llu (0x%llx)", uMin, uMin);
      COR_LIB_V("ULONG_MIN: %llu (0x%llx)", ULONG_MIN, ULONG_MIN);
      if (outOfBound(kiV[ix].type, sMin, uMin, &errorString) == true)
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, errorString);
        return CorArgsBadParam;
      }
    }

    // Max limit out of bounds?
    if (sMax != CORARGS_NL_NUMBER)
    {
      if (outOfBound(kiV[ix].type, sMax, uMax, &errorString) == true)
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, errorString);
        return CorArgsBadParam;
      }
    }

    // Default value out of bounds?
    if (sDef != CORARGS_NL_NUMBER)
    {
      if (outOfBound(kiV[ix].type, sDef, uDef, &errorString) == true)
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, errorString);
        return CorArgsBadParam;
      }
    }

    ++ix;
  }        


  //
  // 5. Min Limit > Max Limit? Before the default value, which is outside of such limits whatever it is
  //
  COR_LIB_V("corArgVectorCheck: Min > Max?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char*               name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;
    long long           sMin   = (long long) kiV[ix].min;
    unsigned long long  uMin   = (unsigned long long) kiV[ix].min;
    long long           sMax   = (long long) kiV[ix].max;
    unsigned long long  uMax   = (unsigned long long) kiV[ix].max;

    // If any part is unlimited, skip the test
    if ((sMin == CORARGS_NL_NUMBER) || (sMax == CORARGS_NL_NUMBER))
    {
      ++ix;
      continue;
    }

    switch (kiV[ix].type)
    {
    case CorArgBool:
    case CorArgFloat:
    case CorArgString:
    case CorArgEnd:
    case CorArgSeparator:    // a section heading carries no value to convert
      break;

    case CorArgChar:
    case CorArgShort:
    case CorArgInt:
    case CorArgDuration:
    case CorArgLong:
      if (sMin > sMax)
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Minimum limit is higher than the maximum limit for option");
        return CorArgsBadParam;
      }
      break;

    case CorArgUChar:
    case CorArgUShort:
    case CorArgUInt:
    case CorArgULong:
      if (uMin > uMax)
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Minimum limit is higher than the maximum limit for option");
        return CorArgsBadParam;
      }
    }
    ++ix;
  }


  //
  // 6. Default value within its range?
  //
  COR_LIB_V("corArgVectorCheck: Default value within its range?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char*               name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;
    long long           sMin   = (long long) kiV[ix].min;
    unsigned long long  uMin   = (unsigned long long) kiV[ix].min;
    long long           sMax   = (long long) kiV[ix].max;
    unsigned long long  uMax   = (unsigned long long) kiV[ix].max;
    long long           sDef   = (long long) kiV[ix].def;
    unsigned long long  uDef   = (unsigned long long) kiV[ix].def;

    if (sDef == CORARGS_NL_NUMBER)  // no default - nothing to check
    {
      ++ix;
      continue;
    }

    switch (kiV[ix].type)
    {
    case CorArgBool:
    case CorArgFloat:
    case CorArgString:
    case CorArgEnd:
    case CorArgSeparator:    // a section heading carries no value to convert
      break;

    case CorArgChar:
    case CorArgShort:
    case CorArgInt:
    case CorArgDuration:
    case CorArgLong:
      if ((sMin != CORARGS_NL_NUMBER) && (sDef < sMin))
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Default value is lower than the minimum limit for option");
        return CorArgsBadParam;
      }

      if ((sMax != CORARGS_NL_NUMBER) && (sDef > sMax))
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Default value is higher than the maximum limit for option");
        return CorArgsBadParam;
      }
      break;

    case CorArgUChar:
    case CorArgUShort:
    case CorArgUInt:
    case CorArgULong:
      if ((uMin != CORARGS_NL_NUMBER) && (uDef < uMin))
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Default value is lower than the minimum limit for option");
        return CorArgsBadParam;
      }
      if ((uMax != CORARGS_NL_NUMBER) && (uDef > uMax))
      {
        CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Default value is higher than the maximum limit for option");
        return CorArgsBadParam;
      }
      break;
    }

    ++ix;
  }


  //
  // 7. Invalid CorArgType (compiler should warn - typecasts get thru that)
  //
  COR_LIB_V("corArgVectorCheck: Invalid CorArgType?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char* name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;

    if ((kiV[ix].type < CorArgBool) || (kiV[ix].type > CorArgDuration))    // CorArgDuration: the last, after CorArgEnd
    {
      CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Invalid 'type' for option");
      return CorArgsBadParam;
    }
    
    ++ix;
  }


  //
  // 8. NULL valueP
  //
  COR_LIB_V("corArgVectorCheck: NULL valueP?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char* name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;

    if ((kiV[ix].valueP == NULL) && (kiV[ix].type != CorArgSeparator))
    {
      CORARGS_ERROR_PUSH(name, CorArgsBadParam, "NULL value pointer for option");
      return CorArgsBadParam;
    }
    
    ++ix;
  }


  //
  // 9. Invalid CorArgSort (compiler should warn - typecasts get thru that)
  //
  COR_LIB_V("corArgVectorCheck: Invalid CorArgSort?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char* name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;

    if ((kiV[ix].sort < CorArgOpt) || (kiV[ix].sort > CorArgHid))
    {
      CORARGS_ERROR_PUSH(name, CorArgsBadParam, "Invalid 'sort' for option");
      return CorArgsBadParam;
    }

    ++ix;
  }


  //
  // 10. NULL description
  //
  COR_LIB_V("corArgVectorCheck: NULL description?");
  ix = 0;
  while (kiV[ix].type != CorArgEnd)
  {
    char* name   = (hasName(kiV[ix].longName) == false)? (char*) kiV[ix].shortName : (char*) kiV[ix].longName;

    if (kiV[ix].description == NULL)
    {
      CORARGS_ERROR_PUSH(name, CorArgsBadParam, "NULL description pointer for option");
      return CorArgsBadParam;
    }

    ++ix;
  }

  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// corArgsDefaultsApply -
//
void corArgsDefaultsApply(CorArgInfo* kiV)
{
  int kargIx = 0;

  while (kiV[kargIx].type != CorArgEnd)
  {
    CorArgInfo* kargP = &kiV[kargIx];

    switch (kargP->type)
    {
    case CorArgSeparator:          // a section heading has no valueP
    case CorArgEnd:                // the loop ends before it
      break;

    case CorArgBool:
      *((bool*) kargP->valueP) = (bool) (long long) kargP->def;
      break;

    case CorArgString:
      *((char**) kargP->valueP) = (char*) kargP->def;
      break;

    case CorArgFloat:
      *((float*) kargP->valueP) = (float) (long long) kargP->def;
      break;

    case CorArgInt8:
      *((signed char*) kargP->valueP) = (signed char) (long long) kargP->def;
      break;

    case CorArgUInt8:
      *((unsigned char*) kargP->valueP) = (unsigned char) (long long) kargP->def;
      break;

    case CorArgInt16:
      *((short*) kargP->valueP) = (short) (long long) kargP->def;
      break;

    case CorArgUInt16:
      *((unsigned short*) kargP->valueP) = (unsigned short) (long long) kargP->def;
      break;

    case CorArgInt32:
    case CorArgDuration:
      *((int*) kargP->valueP) = (int) (long long) kargP->def;
      break;

    case CorArgUInt32:
      *((unsigned int*) kargP->valueP) = (unsigned int) (long long) kargP->def;
      break;

    case CorArgInt64:
      *((long long*) kargP->valueP) = (long long) kargP->def;
      break;

    case CorArgUInt64:
      *((unsigned long long*) kargP->valueP) = (unsigned long long) kargP->def;
      break;

    }

    ++kargIx;
  }
}



// -----------------------------------------------------------------------------
//
// envBool - the value of a Bool option's environment variable: 1 (on), 0 (off), -1 (neither). Each word in
// three spellings only - all lowercase, all capitals, capitalised. Any other value is an error, never off: a
// CORAINE_X=yes that turned X off without a word is what this is for
//
static int envBool(const char* value)
{
  const char* on[]  = { "true",  "True",  "TRUE",  "on",  "On",  "ON"  };
  const char* off[] = { "false", "False", "FALSE", "off", "Off", "OFF" };

  for (unsigned int ix = 0; ix < COR_VEC_SIZE(on); ix++)
  {
    if (strcmp(value, on[ix])  == 0)  return 1;
    if (strcmp(value, off[ix]) == 0)  return 0;
  }

  return -1;
}



// -----------------------------------------------------------------------------
//
// fileValueV - the values of String options read from <VAR>_FILE files, kept for the life of the process: the
// option points into its value, and the option itself may live in a plugin (mongoc's --dbPwd) that is dlclosed at
// shutdown - this list is what still points to the value then. A value the command line later replaces stays here.
//
static char** fileValueV = NULL;
static int    fileValues = 0;



// -----------------------------------------------------------------------------
//
// fileValueKeep - a String option's file value added to fileValueV; false if out of memory (the value not kept)
//
static bool fileValueKeep(char* value)
{
  char** newV = (char**) realloc(fileValueV, (fileValues + 1) * sizeof(char*));

  if (newV == NULL)
    return false;

  fileValueV = newV;
  fileValueV[fileValues++] = value;

  return true;
}



// -----------------------------------------------------------------------------
//
// envVarOfAnOption - is name the environment variable of an option?
//
static bool envVarOfAnOption(const char* name)
{
  for (int ix = 0; corArgInfoV[ix].type != CorArgEnd; ix++)
  {
    if (strcmp(corArgInfoV[ix].envVar, name) == 0)
      return true;
  }

  return false;
}



// -----------------------------------------------------------------------------
//
// envFileValue - <envVar>_FILE: the option's value read from the file it names - a Docker or Kubernetes secret
// (CORAINE_DBPWD_FILE=/run/secrets/dbPwd), a systemd credential - so that a password is in no environment
// variable and no command line. The whole file, the newlines at its end taken off (a file written by an editor or
// `echo` ends in one), up to 64 KiB - a password, a URI, a token. *valueP NULL when <envVar>_FILE is not set.
//
// <envVar> and <envVar>_FILE both set is an error: which of the two is meant is not for the program to guess. A
// file that cannot be read, or is larger than that, is an error, never an empty value. A <envVar>_FILE that is
// the variable of another option (--log and --log-file) is that option's, and names no file.
//
// The caller owns the value: a String option's is kept (fileValueKeep), every other one freed once it is set.
//
static CorArgsStatus envFileValue(const char* envVar, bool envSet, char** valueP)
{
  int   len  = strlen(envVar);
  char* name = (char*) malloc(len + sizeof("_FILE"));

  *valueP = NULL;

  if (name == NULL)
    return CorArgsOutOfMemory;

  memcpy(name, envVar, len);
  memcpy(&name[len], "_FILE", sizeof("_FILE"));

  char* path = getenv(name);

  if ((path == NULL) || (envVarOfAnOption(name) == true))
  {
    free(name);
    return CorArgsOk;
  }

  if (envSet == true)
  {
    corArgsSay("%s: %s and %s are both set - one of them only\n", corArgsProgName, envVar, name);
    free(name);
    return CorArgsInvalidValue;
  }

  int   maxLen  = 64 * 1024;
  int   bufSize = maxLen + 2;                          // the value, a byte more to see a larger file by, the NUL
  char* buf     = (char*) malloc(bufSize);

  if (buf == NULL)
  {
    free(name);
    return CorArgsOutOfMemory;
  }

  int bufLen = corFileReadInto(path, buf, bufSize);

  if ((bufLen < 0) || (bufLen > maxLen))
  {
    if (bufLen < 0)
      corArgsSay("%s: %s=%s: %s\n", corArgsProgName, name, path, strerror(errno));
    else
      corArgsSay("%s: %s=%s: larger than 64 KiB - not an option's value\n", corArgsProgName, name, path);

    free(buf);
    free(name);
    return CorArgsInvalidValue;
  }

  while ((bufLen > 0) && ((buf[bufLen - 1] == '\n') || (buf[bufLen - 1] == '\r')))
    buf[--bufLen] = 0;

  char* fitted = (char*) realloc(buf, bufLen + 1);    // the 64 KiB back, the value kept

  free(name);
  *valueP = (fitted != NULL) ? fitted : buf;

  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// outOfMemorySay - no memory for the value a file holds: said, as every value that keeps the program from starting
//
static void outOfMemorySay(CorArgInfo* kargP)
{
  corArgsSay("%s: option '%s': %s\n", corArgsProgName, corArgInfoName(kargP), corArgsStatus(CorArgsOutOfMemory));
}



// -----------------------------------------------------------------------------
//
// corArgsEnvApply - the environment's values for the options from kiV on (to the CorArgEnd): each checked
// as the command line's are (corArgsValueSet) - a value out of range or not a number is an error, not a
// silent 0. corArgsInit runs it for the table it is given, corArgsAdd for the options a plugin adds: they
// had none, so CORAINE_DBDIR (a plugin's option) did nothing. <envVar>_FILE gives the value in a file
// (envFileValue).
//
// The first value refused is NOT said here: it is kept (corArgsEnvError, corArgsEnvStatus) and said by
// corArgsParse after its -u/-U check - `CORAINE_PORT=0 coraine -u` prints the usage. The values after it
// are not read: one error is the one said.
//
CorArgsStatus corArgsEnvApply(CorArgInfo* kiV)
{
  if (corArgsEnvStatus != CorArgsOk)
    return CorArgsOk;

  corArgsEnvReading = true;

  for (int kargIx = 0; kiV[kargIx].type != CorArgEnd; kargIx++)
  {
    CorArgInfo* kargP = &kiV[kargIx];

    if ((kargP->type == CorArgSeparator) || (kargP->envVar[0] == 0))
      continue;

    char*         envVarValue = getenv(kargP->envVar);
    char*         fileValue   = NULL;
    CorArgsStatus fs          = envFileValue(kargP->envVar, envVarValue != NULL, &fileValue);

    if (fs != CorArgsOk)
    {
      if (fs == CorArgsOutOfMemory)
        outOfMemorySay(kargP);

      corArgsEnvStatus = fs;
      break;
    }

    if (fileValue != NULL)
      envVarValue = fileValue;

    if (envVarValue == NULL)
      continue;

    //
    // The file's value: a String option points into it - kept; any other option has its value once set - freed
    //
    CorArgsStatus ks   = CorArgsOk;
    bool          kept = (fileValue != NULL) && (kargP->type == CorArgString) && (fileValueKeep(fileValue) == true);

    if ((fileValue != NULL) && (kargP->type == CorArgString) && (kept == false))
    {
      outOfMemorySay(kargP);
      ks = CorArgsOutOfMemory;
    }
    else if (kargP->type == CorArgBool)
    {
      int b = envBool(envVarValue);

      if (b == -1)
      {
        if ((fileValue != NULL) || (kargP->secret == true))                    // a value not to be shown
          corArgsSay("%s: %s%s: not a Bool - on: true, True, TRUE, on, On, ON; off: false, False, FALSE, off, Off, OFF (the value is not shown)\n", corArgsProgName, kargP->envVar, (fileValue != NULL) ? "_FILE's file" : "");
        else
          corArgsSay("%s: %s=%s: not a Bool - on: true, True, TRUE, on, On, ON; off: false, False, FALSE, off, Off, OFF\n", corArgsProgName, kargP->envVar, envVarValue);
        ks = CorArgsInvalidValue;
      }
      else
        *((bool*) kargP->valueP) = (b == 1);
    }
    else
    {
      corArgsValueFromFile = (fileValue != NULL);
      ks = corArgsValueSet(kargP, envVarValue);
      corArgsValueFromFile = false;

      if (ks != CorArgsOk)
      {
        if (fileValue != NULL)
          corArgsSay("%s: (from the file the environment variable %s_FILE names)\n", corArgsProgName, kargP->envVar);
        else
          corArgsSay("%s: (from the environment variable %s)\n", corArgsProgName, kargP->envVar);
      }
    }

    if ((fileValue != NULL) && (kept == false))
      free(fileValue);

    if (ks != CorArgsOk)
    {
      corArgsEnvStatus      = ks;
      corArgsEnvErrorValueP = (fileValue == NULL) ? kargP->valueP : NULL;     // a file's value is not in the text
      break;
    }

    kargP->from = CorArgFromEnvVar;
  }

  corArgsEnvReading = false;
  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// corArgsInit -
//
CorArgsStatus corArgsInit(const char* progName, CorArg* kargV, const char* prefix)
{
  CorArgsStatus ks;

  if (kargV == NULL)
  {
    CORARGS_ERROR_PUSH("global", CorArgsBadParam, "NULL argument vector");
    return CorArgsBadParam;
  }
  
  corArgsProgName = (char*) progName;
  corArgsPrefix = (char*) prefix;

  //
  // Check integrity of the CorArg vector.
  // Make sure:
  //   o all min values are lower than the max values,
  //   o the default values are in between limits,
  //   o what more?
  //
  COR_LIB_V("Calling corArgVectorCheck");
  ks = corArgVectorCheck(kargV);
  if (ks != CorArgsOk)
  {
    CORARGS_ERROR_PUSH("global", ks, "corArgVectorCheck error");
    return ks;
  }
  

  //
  // Create the CorArgInfo vector from the user defined CorArg vector and the builtins
  //
  int userOptions = 0;
  int builtins    = 0;
  int options     = 0;

  while (corArgsBuiltins[builtins].type != CorArgEnd)
    ++builtins;
  COR_LIB_V("%d builtins", builtins);

  while (kargV[userOptions].type != CorArgEnd)
    ++userOptions;
  COR_LIB_V("%d user defined options", userOptions);

  options = builtins + userOptions + 1;

  //
  // Called again: a new start - the options of the call before and what the environment got wrong for them are gone
  //
  if (corArgInfoV != NULL)
    free(corArgInfoV);
  corArgsEnvStatus      = CorArgsOk;
  corArgsEnvError[0]    = 0;
  corArgsEnvErrorValueP = NULL;

  COR_LIB_V("Allocating room for %d options", options);
  corArgInfoV = (CorArgInfo*) calloc(options, sizeof(CorArgInfo));

  if (corArgInfoV == NULL)
  {
    CORARGS_ERROR_PUSH("global", CorArgsOutOfMemory, "allocating CorArgInfo array");
    return CorArgsOutOfMemory;
  }
  
  int ix = 0;

  COR_LIB_V("Calling corArgInfoPopulate for builtins");
  COR_LIB_V("Calling corArgInfoPopulate for user defined options");
  corArgInfoPopulate(corArgInfoV, corArgsBuiltins, true,   &ix);
  corArgInfoPopulate(corArgInfoV, kargV,     false, &ix);

  // Mark the last slot as END
  corArgInfoV[ix].type = CorArgEnd;


  //
  // Set default values for all option variables
  //
  corArgsDefaultsApply(corArgInfoV);

  //
  // Set values for env vars
  //
  return corArgsEnvApply(corArgInfoV);
}
