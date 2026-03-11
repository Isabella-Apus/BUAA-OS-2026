#!/bin/bash
if [ $# -lt 1 ]
then
	cat stderr.txt
elif [ $# -lt 2 ]
then
	sed -n "$1,\$p" stderr.txt
else
	sed -n "$1, $(($2-1))p" stderr.txt
fi
