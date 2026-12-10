# NAME: Matthew Vuong 
# CSID: mevuong
# NAME and CSID must be the first two lines of each file.
#
# Q1: 5 marks)
#
# This program expects two command line arguments: the name of a
# FILE, and a number N.
#
#   ./q1.sh FILE N
#
# If the program does not receive exactly two arguments, or if
# FILE does not exist, or is not readable, exit with a code of 1.
# No need to print an error message. You may assume N is a 
# non-negative integer.
#
# Otherwise, the program reads FILE one line at a time and prints
# the first N lines of FILE, each preceded by its line number and
# a closing parenthesis, e.g. "1) first line". Lines are numbered
# starting at 1. Empty lines are printed too (just the number and
# the parenthesis).
#
# At the end, print the following line:
# showing X of Y lines
# where X is the number of lines that were printed, and Y is the 
# total number of lines in FILE. If N is larger than Y, all lines
# are printed.
#
# For example:
# > cat q1input                     #display an input file
# alpha
# beta gamma
#
# delta
# >./q1.sh q1input 2                #run program
# 1) alpha
# 2) beta gamma
# showing 2 of 4 lines
# >./q1.sh q1input 10
# 1) alpha
# 2) beta gamma
# 3) 
# 4) delta
# showing 4 of 4 lines
# >./q1.sh nosuchfile 2
# >echo $?
# 1
#
# You can use q1input to test your program, but you should also
# create your own test files.

#!/bin/bash
# your code here
if [[ ! -f "$1" ]]; then
	exit 1
fi

if (( "$#" != 2 )); then 
	exit 1
fi

count=0
ln=0

while IFS= read -r line; do
	((ln++))
	if (( "$count" < "$2" )); then
		((count++))
		echo "${count}) ${line}"
	fi
done < "$1"

echo "showing ${count} of ${ln} lines"
