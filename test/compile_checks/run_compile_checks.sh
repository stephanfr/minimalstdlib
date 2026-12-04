#!/bin/bash
# Copyright 2026 Stephan Friedl. All rights reserved.
# Use of this source code is governed by a BSD-style
# license that can be found in the LICENSE file.

#  Checks that code which must not compile doesn't, for the reason given.
#
#      run_compile_checks.sh FILE COMPILER [FLAGS...]
#
#  FILE holds numbered cases, each marked with the text its diagnostic must contain:
#
#      #if CASE == 3   //  expect: ignoring return value
#          make_result();
#      #endif
#
#  With CASE=0 (every case left out) FILE must compile, so that the failures come from the cases themselves.

set -u

file=$1
shift

if ! "$@" -fsyntax-only -DCASE=0 "$file"; then
    echo "FAIL: $file doesn't compile without its cases"
    exit 1
fi

failures=0
cases=0

while IFS='|' read -r number expected; do
    cases=$((cases + 1))
    output=$("$@" -fsyntax-only -DCASE="$number" "$file" 2>&1)
    status=$?

    if [ $status -eq 0 ]; then
        echo "FAIL: $file case $number compiled"
        failures=$((failures + 1))
    elif ! printf '%s' "$output" | grep -qF -- "$expected"; then
        echo "FAIL: $file case $number failed without \"$expected\":"
        printf '%s\n' "$output" | head -20
        failures=$((failures + 1))
    fi
done < <(sed -n 's|^#if CASE == \([0-9][0-9]*\) *// *expect: *\(.*[^ ]\) *$|\1\|\2|p' "$file")

if [ $cases -eq 0 ]; then
    echo "FAIL: $file has no cases"
    exit 1
fi

if [ $failures -ne 0 ]; then
    echo "$failures of $cases compile checks in $file failed"
    exit 1
fi

echo "OK ($cases compile checks in $file)"
