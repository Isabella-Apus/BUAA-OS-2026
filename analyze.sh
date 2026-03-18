#!/bin/bash
if [ $# -eq 0 ]
then
	echo "analyze.sh: No date provided" 
	exit 0
fi
DATE=$1
error_src=./logs/$1/error.log
access_src=./logs/$1/access.log
error_dst=./reports/$1/error.log
access_dst=./reports/$1/access.log
summary_dst=./reports/$1/summary.txt
errors=$(grep "ERROR" ${error_src})
mkdir -p ./reports/$1
if [ $? -eq 0 ]
then
	touch ${error_dst}
	grep "ERROR" ${error_src} > ${error_dst}
	chmod 664 ${error_dst}
fi
touch ${access_dst}
sed 's|/127\.0\.0\.1|/localhost|g' ${access_src} > ${access_dst}
awk -F' ' '{ print $1 }' ./logs/$1/access.log | sort -n | uniq -c | sort -k 1 -n -r | awk -F' ' '{print $2,$1 }' > ./reports/$1/summary.txt  
chmod 775 ./reports
chmod 775 ./reports/$1
chmod 664 ./reports/$1/access.log
chmod 664 ./reports/$1/*.txt
exit 0

	
