#!/bin/bash
for ((i=0;i<=20;i++))
do
		cat origin/code/$i.c > result/code/$i.c
		sed -i "s/REPLACE/$i/g" result/code/$i.c
done
