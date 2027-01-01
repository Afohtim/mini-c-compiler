#!/usr/bin/env bash
# usage: run_e2e.sh <path to compiler> <.c program>
compiler=$1
src=$2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

reference_cc=${REFERENCE_CC:-clang}
llvm_cc=${LLVM_CC:-clang}

fail() { echo "FAIL: $1"; exit 1; }

"$reference_cc" -w "$src" -o "$tmp/expected" || fail "reference compiler rejected it"
"$compiler" "$src" "$tmp/out.ll"             || fail "custom compiler failed"
"$llvm_cc" -w "$tmp/out.ll" -o "$tmp/actual" || fail "bad IR"

expected_out=$("$tmp/expected"); expected_code=$?
actual_out=$("$tmp/actual");     actual_code=$?

[[ $expected_code == "$actual_code" ]] || fail "exit code $actual_code, expected $expected_code"
[[ $expected_out == "$actual_out" ]]   || fail "printed '$actual_out', expected '$expected_out'"