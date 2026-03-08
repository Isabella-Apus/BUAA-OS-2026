#!/bin/bash
# $SCRIPT_DIR=$(cd "(dirname "$0")"; pwd);
# TARGET_PATH="$SCRIPT_DIR/$2"
sed -n '8p;32p;128p;512p;1024p' "$1">"$2"
