@echo off

gcc -o main src\main.c -Lbuild/debug -l:libdlib.a -Iinclude