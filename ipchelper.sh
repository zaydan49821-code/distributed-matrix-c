#!/bin/bash

echo "========================================"
echo "IPC HELPER"
echo "========================================"


if [ -f "q4.c" ]
then
    echo "IPC source file q4.c found."
else
    echo "IPC source file q4.c not found."
    exit 1
fi



echo
echo "Searching for IPC functions..."

grep -n "pipe" q4.c
grep -n "read" q4.c
grep -n "write" q4.c
grep -n "close" q4.c
grep -n "fork" q4.c
grep -n "waitpid" q4.c


echo
echo "Compiling IPC program..."

gcc q4.c -o q4

if [ $? -ne 0 ]
then
    echo "Compilation failed."
    exit 1
fi

echo "Compilation successful."


echo
echo "Running IPC simulator..."

./q4

echo
echo "IPC helper completed."
