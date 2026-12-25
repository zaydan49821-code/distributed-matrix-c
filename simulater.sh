#!/bin/bash

SERVER="server10F.c"
CLIENT="client10F.c"

echo "=== Matrix Automation ==="

chmod u+rw "$SERVER"
chmod u+rw "$CLIENT"

grep -n fork "$SERVER"
grep -n pthread "$SERVER"

grep -n pipe "$SERVER"
grep -n read "$SERVER"

grep -n "^.*pthread.*" "$SERVER"

gcc "$SERVER" -o server -pthread
gcc "$CLIENT" -o client

./server &

sleep 2

./client &
./client &
./client

echo "Automation completed."