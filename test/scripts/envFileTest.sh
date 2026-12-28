#!/bin/bash
#
# FILE            envFileTest.sh
#
# AUTHOR          Ken Zangelin
#
# Copyright 2026 Seamware
# SPDX-License-Identifier: Apache-2.0
#
# <PREFIX><OPTION>_FILE (test/scripts/envFileTest.c is the program):
#   - the value is the file's content, the newlines at its end taken off - a String, a number, a Bool
#   - a relative path is relative to the working directory
#   - <PREFIX><OPTION> and <PREFIX><OPTION>_FILE both set: an error, naming both
#   - a file that cannot be read, or larger than 64 KiB: an error, naming the variable and the file - never an empty value
#   - a value from a file is checked as any other, and its error names the _FILE variable - not the value
#   - the plain variable still works, with no _FILE
#   - a secret option's bad value (corArgsSecret), on the command line or in the environment, is not shown either
#
#   envFileTest.sh <path to envFileTest>
#
P=${1:?usage: envFileTest.sh <path to envFileTest>}
P=$(realpath "$P")
failures=0

#
# check <description> <expected exit code> <grep -E pattern the output must match, or !pattern it must not> <command...>
#
check() {
  local what=$1 rcWanted=$2 pattern=$3
  shift 3

  local out rc
  out=$("$@" 2>&1)
  rc=$?

  local ok=1
  [ "$rc" = "$rcWanted" ] || ok=0
  if [ "${pattern:0:1}" = '!' ]; then
    command grep -q -E -- "${pattern:1}" <<< "$out" && ok=0
  else
    command grep -q -E -- "$pattern" <<< "$out" || ok=0
  fi

  if [ $ok = 1 ]; then
    echo "OK      $what"
  else
    echo "FAILED  $what (exit code $rc, expected $rcWanted; output must match '$pattern'):"
    sed 's/^/          /' <<< "$out"
    failures=$((failures + 1))
  fi
}

D=$(mktemp -d)
trap '\rm -rf "$D"' EXIT

printf 's3cr3t\n'   > "$D/pwd"          # as echo writes it
printf 'p@ss w0rd'  > "$D/pwdNoNl"      # no newline, a blank inside
printf '7901\r\n'   > "$D/port"         # CRLF
printf 'true\n'     > "$D/flag"
printf 'x'          > "$D/unreadable"; chmod 000 "$D/unreadable"

check "String from a file, its newline off"      0 '^pwd=s3cr3t port=7900 flag=false$'    env EFT_PWD_FILE="$D/pwd" "$P"
check "String from a file with no newline"       0 '^pwd=p@ss w0rd port=7900 flag=false$' env EFT_PWD_FILE="$D/pwdNoNl" "$P"
check "Number from a file, CRLF off"             0 '^pwd=\(null\) port=7901 flag=false$'  env EFT_PORT_FILE="$D/port" "$P"
check "Bool from a file"                         0 '^pwd=\(null\) port=7900 flag=true$'   env EFT_FLAG_FILE="$D/flag" "$P"
check "A relative path"                          0 '^pwd=s3cr3t '                         env -C "$D" EFT_PWD_FILE=pwd "$P"
check "The plain variable, no _FILE"             0 '^pwd=plain '                          env EFT_PWD=plain "$P"
check "Both set: an error naming both"           1 'EFT_PWD and EFT_PWD_FILE are both set' env EFT_PWD=plain EFT_PWD_FILE="$D/pwd" "$P"
check "A file that does not exist: an error"     1 "EFT_PWD_FILE=$D/nope: No such file"   env EFT_PWD_FILE="$D/nope" "$P"
if [ "$(id -u)" != 0 ]; then
  check "A file that cannot be read: an error"   1 "EFT_PWD_FILE=$D/unreadable: Permission denied" env EFT_PWD_FILE="$D/unreadable" "$P"
fi
check "A value from a file still checked"        1 "option '--port': invalid value - the value is not shown"   env EFT_PORT_FILE="$D/pwd" "$P"
check "  ... the _FILE variable named"           1 'from the file the environment variable EFT_PORT_FILE names' env EFT_PORT_FILE="$D/pwd" "$P"
check "A Bool from a file still checked"         1 "EFT_FLAG_FILE's file: not a Bool .* \\(the value is not shown\\)" env EFT_FLAG_FILE="$D/pwd" "$P"
check "  ... and the file's content not shown"     1 '!s3cr3t'                              env EFT_FLAG_FILE="$D/pwd" "$P"
check "A number from a file: not shown either"   1 '!s3cr3t'                              env EFT_PORT_FILE="$D/pwd" "$P"
head -c 70000 /dev/zero | tr '\0' x > "$D/big"
check "A file over 64 KiB: an error"             1 "EFT_PWD_FILE=$D/big: larger than 64 KiB" env EFT_PWD_FILE="$D/big" "$P"
head -c 65536 /dev/zero | tr '\0' y > "$D/max"
check "A file of exactly 64 KiB: its value"      0 '^pwd=yyyy'                            env EFT_PWD_FILE="$D/max" "$P"

check "A secret option's bad value on the command line: not shown" 1 "option '--pin': invalid value - the value is not shown" "$P" -pin 12x34secret
check "  ... the value nowhere"                  1 '!12x34secret'                         "$P" -pin 12x34secret
check "A secret option's bad value from the environment: not shown" 1 '!12x34secret'      env EFT_PIN=12x34secret "$P"
check "A plain option's bad value: shown, as before" 1 "invalid value '12x34' for integer option '--port'" "$P" -port 12x34

[ $failures = 0 ] && echo "envFileTest: all passed" || echo "envFileTest: $failures FAILED"
exit $failures
