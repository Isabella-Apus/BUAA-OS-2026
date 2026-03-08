#!/bin/bash
#First you can use grep (-n) to find the number of lines of string.
#Then you can use awk to separate the answer.
grep -n "$2" "$1" | cut -d: -f1 > "$3"
# awk -v search="$2" '$0 ~ search { print NR}' "$1"> "$3"
