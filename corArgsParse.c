// -----------------------------------------------------------------------------
//
// FILE                  corArgsParse.c - parse command line arguments
//
// AUTHOR                Ken Zangelin
//
// Copyright 2024 Ken Zangelin
//
// SPDX-License-Identifier: Apache-2.0
//

//
//
// ToDo
// - fix mess CorArg/corArg/corArgs
// - Mac & Windows are case insensitive for files and functions etc ...
// - corArgsParse - make sure no option is there twice
// - char* corArgsVersion(void)
// - Parameters (not options)
//     * Int or String list with min-max no of items
// - Implement corArgsConfig(CorArgsDisable "-v") and add a test case for it
// - Implement corArgsConfig(CorArgsDisableAllBuiltins, NULL) and add a test case for it
// - corArgsConfig(CorArgsEnvVarName, "-v", "VERBOSE")
//     Check both long and short name
// - Two more types for CorArgsType:
//     * CorArgIList
//     * CorArgSList
//     - Their min and max value are integers that describe min and max items in vector
// - Config File
// - JSON Config File?
// - For all external functions:  if corArgsInit() hasn't been called: ERROR
// - NEW rules for option dependencies
//   - if 'option X' is set 'option Y' CANNOT be set:    corArgsConfig(CorArgsMutuallyExclusive, "-f", "-y")
//   - if 'option X' is set 'option Y' MUST ALSO be set: corArgsConfig((CorArgsPair, "-f", "-y")
// - logrotate, different ways
//
#include <stdio.h>                     // printf, vprintf, vsnprintf
#include <stdarg.h>                    // va_list, va_start, va_end
#include <stdlib.h>                    // exit, strtoll
#include <errno.h>                     // errno
#include <string.h>                    // strcmp, strdup
#include <limits.h>                    // min/max values for integer types
#include <stdbool.h>                   // bool

#include "corBase/corLibLog.h"         // COR_LIB_*
#include "corBase/corStringSort.h"     // corStringSort

#include "corArgs/corArgsGlobals.h"    // corArgsProgName, corArgsEnvError, corArgsEnvStatus, corArgsEnvReading
#include "corArgs/CorArgsStatus.h"     // CorArgsStatus
#include "corArgs/CorArgInfo.h"        // CorArgInfo
#include "corArgs/CorArgType.h"        // CorArgType, CorArgValueFrom
#include "corArgs/CorArgSort.h"        // CorArgSort
#include "corArgs/CorArg.h"            // CorArg
#include "corArgs/corArgsDuration.h"   // corArgsDurationParse, corArgsDurationText
#include "corArgs/corArgsInit.h"       // corArgInfoV
#include "corArgs/corArgsConfig.h"     // Config vars
#include "corArgs/corArgsUsage.h"      // corArgsUsage
#include "corArgs/corArgsBuiltins.h"   // corArgsBuiltins, corArgsBuiltinUsage, corArgsBuiltinExtUsage
#include "corArgs/corArgInfoPopulate.h"  // corArgsActionOption
#include "corArgs/CorArgsError.h"      // CORARGS_ERROR_PUSH
#include "corArgs/corArgsParse.h"      // Own interface



// -----------------------------------------------------------------------------
//
// max and min values according to types
//
#define MIN_CHAR   SCHAR_MIN
#define	MAX_CHAR   SCHAR_MAX
#define	MAX_UCHAR  UCHAR_MAX

#define MIN_SHORT  SHRT_MIN
#define MAX_SHORT  SHRT_MAX
#define	MAX_USHORT USHRT_MAX

#define MIN_INT    INT_MIN
#define MAX_INT    INT_MAX
#define MAX_UINT   UINT_MAX

#define MIN_LONG   LLONG_MIN
#define MAX_LONG   LLONG_MAX
#define MAX_ULONG  ULLONG_MAX



// -----------------------------------------------------------------------------
//
// oneLetterBool - a Bool option whose short name is '-<letter>', that letter alone - one of the switches a
// group like -Vu is made of. A short name that only BEGINS with the letter (-db) is another option, and
// one that is not a Bool takes a value, which a group has no room for
//
static bool oneLetterBool(CorArgInfo* aP, char letter)
{
  const char* s = aP->shortName;

  return (aP->type == CorArgBool) && (s != NULL) && (s[0] == '-') && (s[1] == letter) && (s[2] == 0);
}



// -----------------------------------------------------------------------------
//
// isBoolOpt - is there a Bool option whose short name is '-<shortName>'?
//
static bool isBoolOpt(char shortName, CorArgInfo* kargV)
{
  int argIx = 0;

  while (kargV[argIx].type != CorArgEnd)
  {
    if (oneLetterBool(&kargV[argIx], shortName) == true)
      return true;

    ++argIx;
  }

  return false;
}



// -----------------------------------------------------------------------------
//
// boolOptSet -
//
static void boolOptSet(char shortName, CorArgInfo* kiV)
{
  int argIx = 0;

  while (kiV[argIx].type != CorArgEnd)
  {
    if (oneLetterBool(&kiV[argIx], shortName) == true)
    {
      *((bool*) kiV[argIx].valueP) = true;
      kiV[argIx].from = CorArgFromShortOption;

      return;
    }

    ++argIx;
  }
}



// -----------------------------------------------------------------------------
//
// corArgsSay - a value's error, to stdout - or, while the environment is being read (corArgsEnvReading), into
// corArgsEnvError, for corArgsParse to say after its -u/-U check
//
void corArgsSay(const char* format, ...)
{
  if (corArgsSayMuted == true)
    return;

  va_list ap;

  va_start(ap, format);

  if (corArgsEnvReading == true)
  {
    size_t len = strlen(corArgsEnvError);
    vsnprintf(&corArgsEnvError[len], sizeof(corArgsEnvError) - len, format, ap);
  }
  else
    vprintf(format, ap);

  va_end(ap);
}



// -----------------------------------------------------------------------------
//
// minMaxValueCheck -
//
// Checking max/min values depending of type of argument
//
// Imagine you have an option -c that is of type CorArgChar but used like this:
//
// xxx -c 34005
//
// This must give an error, or course
//
static CorArgsStatus minMaxValueCheck(CorArgInfo* kargP, long long intValue, unsigned long long uintValue)
{
  (void) uintValue;  // the unsigned types are range-checked through intValue
  if ((kargP->type == CorArgInt8) && ((intValue < MIN_CHAR) || (intValue > MAX_CHAR)))
  {
    corArgsSay("%s: value %lld out of range for an int8 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }
  else if ((kargP->type == CorArgInt16) && ((intValue < MIN_SHORT) || (intValue > MAX_SHORT)))
  {
    corArgsSay("%s: value %lld out of range for an int16 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }
  else if (((kargP->type == CorArgInt32) || (kargP->type == CorArgDuration)) && ((intValue < MIN_INT) || (intValue > MAX_INT)))
  {
    corArgsSay("%s: value %lld out of range for an int32 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }
  else if ((kargP->type == CorArgUInt8) && ((intValue < 0) || (intValue > MAX_UCHAR)))
  {
    corArgsSay("%s: value %lld out of range for a uint8 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }
  else if ((kargP->type == CorArgUInt16) && ((intValue < 0) || (intValue > MAX_USHORT)))
  {
    corArgsSay("%s: value %lld out of range for a uint16 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }
  else if ((kargP->type == CorArgUInt32) && ((intValue < 0) || (intValue > MAX_UINT)))
  {
    corArgsSay("%s: value %lld out of range for a uint32 option (%s)\n", corArgsProgName, intValue, kargP->longName);
    return CorArgsOutOfBounds;
  }

  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// limitCheck - check the limits the user has set for the option
//
// CORARGS_NL: no limit. An integer's and a float's limits are whole numbers (the void* holds a long long);
// a string's are strings, compared with strcmp - and NULL is no limit for a string, as CORARGS_NL is.
//
CorArgsStatus limitCheck(CorArgInfo* kargP, long long intValue, unsigned long long uintValue, float floatValue, char* stringValue)
{
  //
  // A duration: its limits said as durations - "Allowed range: PT0S-P365D", not 0-31536000
  //
  if (kargP->type == CorArgDuration)
  {
    char v[64], lo[64], hi[64];

    corArgsDurationText(intValue, v, sizeof(v));
    if ((kargP->min != CORARGS_NL) && (intValue < (long long) kargP->min))
    {
      corArgsDurationText((long long) kargP->min, lo, sizeof(lo));
      if (kargP->max != CORARGS_NL)
        corArgsSay("%s: value %s for option '%s' is inferior to its lower limit. Allowed range: %s-%s\n", corArgsProgName, v, kargP->longName, lo,
                   corArgsDurationText((long long) kargP->max, hi, sizeof(hi)));
      else
        corArgsSay("%s: value %s for option '%s' is inferior to %s, its lower limit\n", corArgsProgName, v, kargP->longName, lo);
      return CorArgsIntOutOfMinLimit;
    }

    if ((kargP->max != CORARGS_NL) && (intValue > (long long) kargP->max))
    {
      corArgsDurationText((long long) kargP->max, hi, sizeof(hi));
      if (kargP->min != CORARGS_NL)
        corArgsSay("%s: value %s for option '%s' exceeds its upper limit. Allowed range: %s-%s\n", corArgsProgName, v, kargP->longName,
                   corArgsDurationText((long long) kargP->min, lo, sizeof(lo)), hi);
      else
        corArgsSay("%s: value %s for option '%s' exceeds %s, its upper limit\n", corArgsProgName, v, kargP->longName, hi);
      return CorArgsIntOutOfMaxLimit;
    }

    return CorArgsOk;
  }

  if (kargP->min != CORARGS_NL)
  {
    if ((kargP->type == CorArgInt8) ||(kargP->type == CorArgInt16) ||(kargP->type == CorArgInt32) ||(kargP->type == CorArgInt64))
    {
      if (intValue < (long long) kargP->min)
      {
        if (kargP->max != CORARGS_NL)
        {
          corArgsSay("%s: value %lld for option '%s' is inferior to its lower limit. Allowed range: %lld-%lld\n",
                     corArgsProgName,
                     intValue,
                     kargP->longName,
                     (long long) kargP->min, (long long) kargP->max);
        }
        else
          corArgsSay("%s: value %lld for option '%s' is inferior to %lld, its lower limit\n",
                     corArgsProgName,
                     intValue,
                     kargP->longName,
                     (long long) kargP->min);
                 
        if      (kargP->type == CorArgInt8)   return CorArgsCharOutOfMinLimit;
        else if (kargP->type == CorArgInt16)  return CorArgsShortOutOfMinLimit;
        else if (kargP->type == CorArgInt32)  return CorArgsIntOutOfMinLimit;
        else                              return CorArgsLongOutOfMinLimit;
      }
    }
    else if ((kargP->type == CorArgUInt8) ||(kargP->type == CorArgUInt16) ||(kargP->type == CorArgUInt32) ||(kargP->type == CorArgUInt64))
    {
      if (uintValue < (unsigned long long) kargP->min)
      {
        if (kargP->max != CORARGS_NL)
          corArgsSay("%s: value %llu for option '%s' is inferior to its lower limit. Allowed range: %llu-%llu\n",
                     corArgsProgName,
                     uintValue,
                     kargP->longName,
                     (unsigned long long) kargP->min, (unsigned long long) kargP->max);
        else
          corArgsSay("%s: value %llu for option '%s' is inferior to %llu, its lower limit\n",
                     corArgsProgName,
                     uintValue,
                     kargP->longName,
                     (unsigned long long) kargP->min);

        if      (kargP->type == CorArgUInt8)   return CorArgsUCharOutOfMinLimit;
        else if (kargP->type == CorArgUInt16)  return CorArgsUShortOutOfMinLimit;
        else if (kargP->type == CorArgUInt32)  return CorArgsUIntOutOfMinLimit;
        else                               return CorArgsULongOutOfMinLimit;  // Not possible
      }
    }
    else if (kargP->type == CorArgFloat)
    {
      if (floatValue < (float) (long long) kargP->min)
      {
        if (kargP->max != CORARGS_NL)
          corArgsSay("%s: value %f for option '%s' is inferior to its lower limit. Allowed range: %f-%f\n",
                     corArgsProgName,
                     floatValue,
                     kargP->longName,
                     (float) (long long) kargP->min, (float) (long long) kargP->max);
        else
          corArgsSay("%s: value %f for option '%s' is inferior to %f, its lower limit\n",
                     corArgsProgName,
                     floatValue,
                     kargP->longName,
                     (float) (long long) kargP->min);
          
        return CorArgsFloatOutOfMinLimit;
      }
    }
    else if ((kargP->type == CorArgString) && (kargP->min != NULL))  // a string's NULL limit: none
    {
      if (strcmp(stringValue, (char*) kargP->min) < 0)
      {
        if (kargP->max != CORARGS_NL)
          corArgsSay("%s: value '%s' for option '%s' is inferior to its lower limit. Allowed range: '%s' - '%s'\n",
                     corArgsProgName,
                     stringValue,
                     kargP->longName,
                     (char*) kargP->min, (char*) kargP->max);
        else
          corArgsSay("%s: value '%s' for option '%s' is inferior to '%s', its lower limit\n",
                     corArgsProgName,
                     stringValue,
                     kargP->longName,
                     (char*) kargP->min);
          
        return CorArgsStringOutOfMinLimit;
      }
    }
  }

  if (kargP->max != CORARGS_NL)
  {
    if ((kargP->type == CorArgInt8) ||(kargP->type == CorArgInt16) ||(kargP->type == CorArgInt32) ||(kargP->type == CorArgInt64))
    {
      if (intValue > (long long) kargP->max)
      {
        if (kargP->min != CORARGS_NL)
          corArgsSay("%s: value %lld for option '%s' exceeds its upper limit. Allowed range: %lld-%lld\n",
                     corArgsProgName,
                     intValue,
                     kargP->longName,
                     (long long) kargP->min, (long long) kargP->max);
        else
          corArgsSay("%s: value %lld for option '%s' exceeds %lld, its upper limit\n",
                     corArgsProgName,
                     intValue,
                     kargP->longName,
                     (long long) kargP->max);

        if      (kargP->type == CorArgInt8)   return CorArgsCharOutOfMaxLimit;
        else if (kargP->type == CorArgInt16)  return CorArgsShortOutOfMaxLimit;
        else if (kargP->type == CorArgInt32)  return CorArgsIntOutOfMaxLimit;
        else                              return CorArgsLongOutOfMaxLimit;
      }
    }
    else if ((kargP->type == CorArgUInt8) ||(kargP->type == CorArgUInt16) ||(kargP->type == CorArgUInt32) ||(kargP->type == CorArgUInt64))
    {
      if (uintValue > (unsigned long long) kargP->max)
      {
        if (kargP->min != CORARGS_NL)
          corArgsSay("%s: value %llu for option '%s' exceeds its upper limit. Allowed range: %llu-%llu\n",
                     corArgsProgName,
                     uintValue,
                     kargP->longName,
                     (unsigned long long) kargP->min, (unsigned long long) kargP->max);
        else
          corArgsSay("%s: value %llu for option '%s' exceeds %llu, its upper limit\n",
                     corArgsProgName,
                     uintValue,
                     kargP->longName,
                     (unsigned long long) kargP->max);

        if      (kargP->type == CorArgUInt8)   return CorArgsUCharOutOfMaxLimit;
        else if (kargP->type == CorArgUInt16)  return CorArgsUShortOutOfMaxLimit;
        else if (kargP->type == CorArgUInt32)  return CorArgsUIntOutOfMaxLimit;
        else                               return CorArgsULongOutOfMaxLimit;  // Not possible
      }
    }
    else if (kargP->type == CorArgFloat)
    {
      if (floatValue > (float) (long long) kargP->max)
      {
        if (kargP->min != CORARGS_NL)
          corArgsSay("%s: value %f for option '%s' exceeds its upper limit. Allowed range: %f-%f\n",
                     corArgsProgName,
                     floatValue,
                     kargP->longName,
                     (float) (long long) kargP->min, (float) (long long) kargP->max);
        else
          corArgsSay("%s: value %f for option '%s' exceeds %f, its upper limit\n",
                     corArgsProgName,
                     floatValue,
                     kargP->longName,
                     (float) (long long) kargP->max);
          
        return CorArgsFloatOutOfMaxLimit;
      }
    }
    else if ((kargP->type == CorArgString) && (kargP->max != NULL))
    {
      if (strcmp(stringValue, (char*) kargP->max) > 0)
      {
        if (kargP->min != CORARGS_NL)
          corArgsSay("%s: value '%s' for option '%s' exceeds its upper limit. Allowed range: '%s' - '%s'\n",
                     corArgsProgName,
                     stringValue,
                     kargP->longName,
                     (char*) kargP->min, (char*) kargP->max);
        else
          corArgsSay("%s: value '%s' for option '%s' exceeds '%s', its upper limit\n",
                     corArgsProgName,
                     stringValue,
                     kargP->longName,
                     (char*) kargP->max);
          
        return CorArgsStringOutOfMaxLimit;
      }
    }
  }

  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// optionSet -
//
static CorArgsStatus optionSet(CorArgInfo* kargP, int argC, char* argV[], int argIx)
{
  COR_LIB_V("Setting option '%s', argIx: %d, argC: %d", kargP->longName, argIx, argC);

  if ((kargP->type != CorArgBool) && (argIx + 1 >= argC))
  {
    corArgsSay("%s: value missing for option '%s'\n", corArgsProgName, kargP->longName);
    return CorArgsValueMissing;
  }

  if (kargP->type == CorArgBool)
  {
    *((bool*) kargP->valueP) = true;
    return CorArgsOk;
  }

  return corArgsValueSet(kargP, argV[argIx + 1]);
}



// -----------------------------------------------------------------------------
//
// corArgsValueSet - a non-bool option's value from its text: parsed, checked against its type's range and
// the option's own limits, and set - or an error and nothing set. The command line and the environment
// both come here: a value the command line refuses, the environment refuses too.
//
// A value not to be shown - a secret option's (corArgsSecret), one read from a <VAR>_FILE file
// (corArgsValueFromFile) - is checked with corArgsSay muted: the error says which option and why, not the value.
//
static CorArgsStatus valueSet(CorArgInfo* kargP, const char* valueText);

CorArgsStatus corArgsValueSet(CorArgInfo* kargP, const char* valueText)
{
  if ((kargP->secret == false) && (corArgsValueFromFile == false))
    return valueSet(kargP, valueText);

  corArgsSayMuted = true;
  CorArgsStatus ks = valueSet(kargP, valueText);
  corArgsSayMuted = false;

  if (ks != CorArgsOk)
    corArgsSay("%s: option '%s': %s - the value is not shown\n", corArgsProgName, kargP->longName, corArgsStatus(ks));

  return ks;
}



static CorArgsStatus valueSet(CorArgInfo* kargP, const char* valueText)
{
  long long           intValue    = 0;
  unsigned long long  uintValue   = 0;
  float               floatValue  = 0;
  char*               stringValue = NULL;
  CorArgsStatus       ks;

  if (kargP->type == CorArgFloat)
  {
    char* endP = NULL;

    errno      = 0;
    floatValue = strtof(valueText, &endP);

    if ((endP == valueText) || (*endP != 0))
    {
      corArgsSay("%s: invalid value '%s' for float option '%s'\n", corArgsProgName, valueText, kargP->longName);
      return CorArgsInvalidValue;
    }

    if (errno == ERANGE)
    {
      corArgsSay("%s: invalid value for float option '%s'\n", corArgsProgName, kargP->longName);
      return CorArgsInvalidValue;
    }
  }
  else if (kargP->type == CorArgString)
    stringValue = (char*) valueText;

  if ((kargP->type == CorArgFloat) || (kargP->type == CorArgString))
  {
    if ((ks = limitCheck(kargP, intValue, uintValue, floatValue, stringValue)) != CorArgsOk)
      return ks;
  }
  else if (kargP->type == CorArgDuration)
  {
    const char* why = NULL;

    if (corArgsDurationParse(valueText, &intValue, &why) == false)
    {
      corArgsSay("%s: invalid value '%s' for duration option '%s': %s\n", corArgsProgName, valueText, kargP->longName, why);
      return CorArgsInvalidValue;
    }
    uintValue = (unsigned long long) intValue;

    if ((ks = minMaxValueCheck(kargP, intValue, uintValue)) != CorArgsOk)
      return ks;

    if ((ks = limitCheck(kargP, intValue, uintValue, floatValue, stringValue)) != CorArgsOk)
      return ks;
  }
  else
  {
    int base = 10;

    //
    // Starts with "0", "0x", "H'", "O'", "B'" ?
    //
    // 0x123:  Hexadecimal
    // H'123:  Hexadecimal
    // O'123:  Octadecimal
    // B'101:  Binary
    //
    // 0123:   Octadecimal  ?
    //
    char* valueP = (char*) valueText;
    char* rest   = NULL;

    if ((valueP[0] == '0') && ((valueP[1] == 'x') || (valueP[1] == 'X')))
    {
      valueP = &valueP[2];
      base   = 16;
    }
    else if (((valueP[0] == 'H') || (valueP[0] == 'h')) && (valueP[1] == '\''))
    {
      valueP = &valueP[2];
      base   = 16;
    }
    else if (((valueP[0] == 'O') || (valueP[0] == 'o')) && (valueP[1] == '\''))
    {
      valueP = &valueP[2];
      base   = 8;
    }
    else if (((valueP[0] == 'B') || (valueP[0] == 'b')) && (valueP[1] == '\''))
    {
      valueP = &valueP[2];
      base   = 2;
    }

    errno     = 0;
    intValue  = strtoll(valueP,  &rest, base);
    uintValue = strtoull(valueP, &rest, base);

    // COR_LIB_I("valueP: '%s', base: %d, intValue: %d", valueP, base, intValue);

    if (errno == ERANGE)
    {
      corArgsSay("%s: invalid value (%s) for integer option '%s'\n", corArgsProgName, valueP, kargP->longName);
      return CorArgsOutOfBounds;
    }

    // Nothing but the number: "abc" or "12x" was 0 or 12, silently
    if ((rest == valueP) || (*rest != 0))
    {
      corArgsSay("%s: invalid value '%s' for integer option '%s'\n", corArgsProgName, valueText, kargP->longName);
      return CorArgsInvalidValue;
    }

    if ((ks = minMaxValueCheck(kargP, intValue, uintValue)) != CorArgsOk)
      return ks;

    if ((ks = limitCheck(kargP, intValue, uintValue, floatValue, stringValue)) != CorArgsOk)
      return ks;
  }

  //
  // All good, set the value
  //
  if      (kargP->type == CorArgInt8) *((char*)               kargP->valueP) = (char)               intValue;
  else if (kargP->type == CorArgUInt8)    *((unsigned char*)      kargP->valueP) = (unsigned char)      uintValue;
  else if (kargP->type == CorArgInt16)    *((short*)              kargP->valueP) = (short)              intValue;
  else if (kargP->type == CorArgUInt16)   *((unsigned short*)     kargP->valueP) = (unsigned short)     uintValue;
  else if (kargP->type == CorArgInt32)    *((int*)                kargP->valueP) = (int)                intValue;
  else if (kargP->type == CorArgDuration) *((int*)                kargP->valueP) = (int)                intValue;
  else if (kargP->type == CorArgUInt32)   *((unsigned int*)       kargP->valueP) = (unsigned int)       uintValue;
  else if (kargP->type == CorArgInt64)    *((long long*)          kargP->valueP) = (long long)          intValue;
  else if (kargP->type == CorArgUInt64)   *((unsigned long long*) kargP->valueP) = (unsigned long long) uintValue;
  else if (kargP->type == CorArgFloat)    *((float*)              kargP->valueP) = floatValue;
  else if (kargP->type == CorArgString)   *((char**)              kargP->valueP) = stringValue;

  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// configFileValues -
//
static CorArgsStatus configFileValues(CorArgInfo* kiV)
{
  (void) kiV;
  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// envVarValues -
//
static CorArgsStatus envVarValues(CorArgInfo* kiV)
{
  (void) kiV;
  return CorArgsOk;
}



// -----------------------------------------------------------------------------
//
// usageAsked - does the command line ask for the usage (--usage/-u) or the extended usage (--Usage/-U)?
//
// Looked for BEFORE any option is set: the usage is what such a command line is for, and a bad value of
// another option (`-u -p 0`) used to stop the parse with that option's error, the usage never printed.
// The arguments are walked as the parse walks them - an option that takes a value consumes the next
// one, so `--name -u` is a name, not a request for the usage - and a group of bool options (-vu) counts.
//
static void usageAsked(int argC, char* argV[], bool* usageP, bool* extUsageP)
{
  *usageP    = false;
  *extUsageP = false;

  for (int argIx = 1; argIx < argC; argIx++)
  {
    CorArgInfo* infoP = NULL;

    for (int kargIx = 0; corArgInfoV[kargIx].type != CorArgEnd; kargIx++)
    {
      CorArgInfo* iP = &corArgInfoV[kargIx];

      if (iP->type == CorArgSeparator)
        continue;

      if (((iP->shortName != NULL) && (strcmp(argV[argIx], iP->shortName) == 0)) || ((iP->longName != NULL) && (strcmp(argV[argIx], iP->longName) == 0)))
      {
        infoP = iP;
        break;
      }
    }

    if (infoP != NULL)
    {
      if      (infoP->valueP == &corArgsBuiltinUsage)    *usageP    = true;
      else if (infoP->valueP == &corArgsBuiltinExtUsage) *extUsageP = true;
      else if (infoP->type != CorArgBool)                ++argIx;   // its value

      continue;
    }

    //
    // A group of bool options, "-vu": every char one, as the parse below requires
    //
    if ((argV[argIx][0] == '-') && (argV[argIx][1] != 0))
    {
      bool allBool = true;

      for (char* cP = &argV[argIx][1]; *cP != 0; cP++)
      {
        if (isBoolOpt(*cP, corArgInfoV) == false)
        {
          allBool = false;
          break;
        }
      }

      if (allBool == true)
      {
        if (strchr(&argV[argIx][1], 'u') != NULL) *usageP    = true;
        if (strchr(&argV[argIx][1], 'U') != NULL) *extUsageP = true;
      }
    }
  }
}



// -----------------------------------------------------------------------------
//
// requiredCheck - every required option (CorArgReq) set, on the command line or in the environment
//
// The sort was there from the start and shown by the usage (no [brackets]), but nothing enforced it: a
// program started without one ran on with the option's default - NULL for a string - and coraine-import
// without --file crashed in fopen. The first one missing is named, the usage follows, exit 1 - as an
// unrecognized option. An action option (--usage, --version) is never required: it is the alternative
// to running.
//
static void requiredCheck(void)
{
  for (int kargIx = 0; corArgInfoV[kargIx].type != CorArgEnd; kargIx++)
  {
    CorArgInfo* infoP = &corArgInfoV[kargIx];

    if ((infoP->type == CorArgSeparator) || (infoP->sort != CorArgReq) || (infoP->disabled == true))
      continue;

    if (corArgsActionOption(infoP->longName) == true)
      continue;

    if (infoP->from != CorArgFromDefaultValue)
      continue;

    const char* name = ((infoP->longName != NULL) && (infoP->longName[0] != 0)) ? infoP->longName : infoP->shortName;

    printf("%s: missing required option: %s\n", corArgsProgName, name);
    corArgsUsage();
    exit(1);
  }
}



// -----------------------------------------------------------------------------
//
// corArgsParse -
//
CorArgsStatus corArgsParse(int argC, char* argV[])
{
  int          argIx = 1;
  CorArgsStatus  ks    = CorArgsOk;

  //
  // The usage first, whatever else the command line holds - see usageAsked
  //
  if (corArgsExitOnUsage == true)
  {
    bool usage;
    bool extUsage;

    usageAsked(argC, argV, &usage, &extUsage);

    if (usage == true)
    {
      corArgsUsage();
      exit(corArgsExitOnUsageExitCode);
    }

    if (extUsage == true)
    {
      corArgsExtUsage();
      exit(corArgsExitOnUsageExitCode);
    }
  }

  //
  // A value of the environment refused (corArgsEnvApply): said now, after the usage
  //
  if (corArgsEnvStatus != CorArgsOk)
  {
    fputs(corArgsEnvError, stdout);
    return corArgsEnvStatus;
  }

  //
  // Set values from config file
  //
  ks = configFileValues(corArgInfoV);
  if (ks != CorArgsOk)
  {
    CORARGS_ERROR_PUSH("global", ks, "configFileValues error");
    return ks;
  }
  
  //
  // Set values from env vars
  //
  ks = envVarValues(corArgInfoV);
  if (ks != CorArgsOk)
  {
    CORARGS_ERROR_PUSH("global", ks, "envVarValues error");
    return ks;
  }


  //
  // Set values from command line
  //
  while (argIx < argC)
  {
    int   kargIx = 0;
    bool found   = false;
    
    while (corArgInfoV[kargIx].type != CorArgEnd)
    {
      char* optName;

      if ((corArgInfoV[kargIx].shortName != NULL) && (strcmp(argV[argIx], corArgInfoV[kargIx].shortName) == 0))
      {
        found = true;
        corArgInfoV[kargIx].from = CorArgFromShortOption;
        optName = (char*) corArgInfoV[kargIx].shortName;
      }
      else if ((corArgInfoV[kargIx].longName != NULL) && (strcmp(argV[argIx], corArgInfoV[kargIx].longName) == 0))
      {
        found = true;
        corArgInfoV[kargIx].from = CorArgFromLongOption;
        optName = (char*) corArgInfoV[kargIx].longName;
      }

      if (found == true)
      {
        COR_LIB_V("Found option '%s': %s", optName, corArgInfoV[kargIx].description);
        if ((ks = optionSet(&corArgInfoV[kargIx], argC, argV, argIx)) != 0)
        {
          CORARGS_ERROR_PUSH(optName, ks, corArgsStatus(ks));
          return ks;
        }

        //
        // If not bool option, then the next CLI param is consumed as well
        //
        if (corArgInfoV[kargIx].type != CorArgBool)
          ++argIx;

        break;
      }
      ++kargIx;
    }

    //
    // Concatenated bool options? (like 'ltr' in "ls -ltr")
    //
    if ((found == false) && (argV[argIx][0] == '-'))
    {
      char*  charsSorted  = strdup(&argV[argIx][1]); // Remove the initial '-'
      char*  toFree       = charsSorted;
      bool   allOk        = true;

      corStringSort(charsSorted);

      while (*charsSorted != 0)
      {
        // Check for repeats
        if (charsSorted[0] == charsSorted[1])
        {
          printf("%s: repeated boolean option: -%c\n", corArgsProgName, charsSorted[0]);
          exit(1);
        }

        if (isBoolOpt(*charsSorted, corArgInfoV) == false)
        {
          allOk = false;
          break;
        }
        ++charsSorted;
      }

      if (allOk == true)
      {
        found = true;

        charsSorted = &argV[argIx][1];

        while (*charsSorted != 0)
        {
          boolOptSet(*charsSorted, corArgInfoV);
          ++charsSorted;
        }
      }

      free(toFree);
    }


    if (found == false)
    {
      printf("%s: unrecognized option: %s\n", corArgsProgName, argV[argIx]);
      corArgsUsage();
      exit(1);
    }

    ++argIx;
  }


  //
  // Actions for builtins
  //
  if (corArgsBuiltinUsage == true)
  {
    corArgsUsage();

    if (corArgsExitOnUsage == true)
      exit(corArgsExitOnUsageExitCode);
  }

  if (corArgsBuiltinExtUsage == true)
  {
    corArgsExtUsage();

    if (corArgsExitOnUsage == true)
      exit(corArgsExitOnUsageExitCode);
  }

  requiredCheck();

  return CorArgsOk;
}
