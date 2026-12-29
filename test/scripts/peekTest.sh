#!/bin/bash
#
# FILE            peekTest.sh
#
# AUTHOR          Ken Zangelin
#
# Copyright 2026 Seamware
# SPDX-License-Identifier: Apache-2.0
#
# corArgsPeek on a table with section headings (test/scripts/peekTest.c is the program): an option after a heading,
# an option not given, a short name, and a builtin - each found, none crashing on a heading's missing name.
#
#   peekTest.sh <path to peekTest>
#
P=${1:?usage: peekTest.sh <path to peekTest>}
failures=0

check() {
  local what=$1 wanted=$2
  shift 2

  local out rc
  out=$("$@" 2>/dev/null)   # stdout: the peeked values (an unknown name also gets the library's error on stderr)
  rc=$?

  if [ "$rc" = 0 ] && [ "$out" = "$wanted" ]; then
    echo "OK      $what"
  else
    echo "FAILED  $what (exit code $rc, expected 0 and '$wanted'):"
    sed 's/^/          /' <<< "$out"
    failures=$((failures + 1))
  fi
}

check "an option after a heading"         "--sinks kafka"   "$P" --sinks kafka -- --sinks
check "the same, by its short name"       "-s kafka"        "$P" -s kafka -- -s
check "an option not given"               "--sinks unset"   "$P" --port 9 -- --sinks
check "an option before the heading"      "--port 9"        "$P" --port 9 -- --port
check "a builtin, past every heading"     "-v unset"        "$P" --sinks kafka -- -v
check "an unknown name"                   "--nope unset"    "$P" --sinks kafka -- --nope

[ $failures = 0 ] && echo "peekTest: all OK" || echo "peekTest: $failures FAILED"
exit $failures
