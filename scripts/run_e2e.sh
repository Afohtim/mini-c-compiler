#!/usr/bin/env bash
# usage: run_e2e.sh <path to compiler> <directory with .c programs>
compiler=$1
programs=$2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
is_failed=0

reference_cc=${REFERENCE_CC:-clang}
llvm_cc=${LLVM_CC:-clang}

for src in "$programs"/*.c; do
    name=$(basename "$src" .c)
    "$reference_cc" -w "$src" -o "$tmp/expected" || { echo "FAIL $name: reference compiler rejected it"; is_failed=1; continue; }
    "$compiler" "$src" "$tmp/out.ll"             || { echo "FAIL $name: custom compiler failed"; is_failed=1; continue; }
    "$llvm_cc" -w "$tmp/out.ll" -o "$tmp/actual" || { echo "FAIL $name: bad IR"; is_failed=1; continue; }

    expected_out=$("$tmp/expected"); expected_code=$?
    actual_out=$("$tmp/actual");     actual_code=$?
    if [[ $expected_code != "$actual_code" ]]; then
        echo "FAIL $name: exit code $actual_code, expected $expected_code"; is_failed=1
    elif [[ $expected_out != "$actual_out" ]]; then
        echo "FAIL $name: printed '$actual_out', expected '$expected_out'"; is_failed=1
    else
        echo "ok   $name"
    fi
done
exit $is_failed