#!/bin/bash
#
# FILE            cases.sh
#
# AUTHOR          Ken Zangelin
#
# Copyright 2026 Seamware
# SPDX-License-Identifier: Apache-2.0
#
# The functional tests: every test/run/<case>.run, its stdout compared with test/expect/<case>.expect. The runs
# start corArgsTest (corArgsTest.c), which has an option of every type and prints their values; the library's log is
# on its stderr.
#
#   cases.sh <the directory of corArgsTest> [<case>...]
#
BIN=$(realpath "${1:?usage: cases.sh <the directory of corArgsTest> [<case>...]}")
shift
cd "$(dirname "$0")" || exit 1
export PATH=$BIN:$PATH
failures=0

[ $# = 0 ] && set -- $(ls run | sed 's/\.run$//')

for case in "$@"; do
  if out=$(diff <(bash "run/$case.run" 2>/dev/null) "expect/$case.expect"); then
    echo "OK      $case"
  else
    echo "FAILED  $case (< what it printed, > what was expected):"
    sed 's/^/          /' <<< "$out"
    failures=$((failures + 1))
  fi
done

[ $failures = 0 ] && echo "cases: all OK" || echo "cases: $failures FAILED"
exit $failures
