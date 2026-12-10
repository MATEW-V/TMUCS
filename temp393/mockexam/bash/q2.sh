# NAME: Matthew Vuong 
# CSID: mevuong
# NAME and CSID must be the first two lines of each file.
#
# Q2: 5 marks)
#
# This program expects one command line argument, the name of an
# order file. If the file does not exist, or is not readable, 
# exit with a code of 1. No need to print an error message.
#
# Each line of the file contains a product name, a price and a
# quantity (both non-negative integers), separated by single 
# spaces. Assume the file contents are correct.
#
# For each line, print the product name followed by its cost,
# which is the price multiplied by the quantity. At the end,
# print two summary lines with correct values for X and Y:
#
# items: X
# total: Y
#
# where X is the number of lines (products) in the file, and Y is
# the sum of all the costs.
#
# For example:
# > cat q2input              #display input file
# pens 2 10
# paper 5 3
# ink 20 0
# tape 3 4
# > ./q2.sh q2input          #run program
# pens 20
# paper 15
# ink 0
# tape 12
# items: 4
# total: 47
# > ./q2.sh nosuchfile
# > echo $?
# 1
#
# You can use q2input to test your program, but you should also
# create your own test files.

#!/bin/bash
# your code here
if [[ ! -f "$1" ]]; then 
	exit 1
fi

if [[ ! -r "$1" ]]; then
	exit 1
fi

count=0
tot=0
sum=0
ln=0
while IFS= read -r line; do
	read -ra arr <<< "$line"
	(( tot = arr[1]*arr[2] ))
	(( sum += tot ))
	(( ln++ ))
	echo "${arr[0]} ${tot}"
done < "$1"

echo "items: ${ln}"
echo "total: ${sum}"
