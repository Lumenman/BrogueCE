#!/bin/sh
# Builds and runs the Russian grammar self-check (MSYS2 MinGW64 shell, from the repo root).
set -e
cc -std=c99 -Isrc/brogue -Isrc/platform -Isrc/variants -finput-charset=UTF-8 -fexec-charset=CP1251 \
   -o tools/ru/test_grammar.exe tools/ru/test_grammar.c
./tools/ru/test_grammar.exe
