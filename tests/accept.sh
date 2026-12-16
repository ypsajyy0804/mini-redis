#!/bin/bash

./build/redis-lite --stdio < tests/m1_input.txt > build/m1_actual.txt 2> build/m1_stderr.txt

rc=$?


if [ "$rc" -ne 0 ]
then
	echo "M1 ACCEPT FAIL: A"
	echo "actual exit code: $rc"
	exit 1
fi

if [ -s build/m1_stderr.txt ]
then
	echo "M1 ACCEPT FAIL: B"
	cat build/m1_stderr.txt
	exit 1
fi

diff -u tests/m1_expected.txt build/m1_actual.txt > build/m1_diff.txt

rc=$?

if [ "$rc" -ne 0 ]
then	
	echo "M1 ACCEPT FAIL: C"
	cat build/m1_diff.txt
	rm build/m1_diff.txt
	exit 1
fi

echo "M1 ACCEPT OK"
exit 0
