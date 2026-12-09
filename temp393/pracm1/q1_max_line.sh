#!/bin/bash

if [[ ! -f "$1" ]]; then
	exit 1
fi
max=0
res=""
while IFS= read -r line; do
	wcount=$(wc -w <<< "$line")
	if (( "$wcount" > "$max" )); then
		max="$wcount"
		res="$line"
	fi
done < "$1"

echo "${res} has ${max} words" 
