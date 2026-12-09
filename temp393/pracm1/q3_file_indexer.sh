#!/bin/bash

case "$1" in
	W|L)
	l1=$(echo "$1" | tr '[:upper:]' '[:lower:]')
	;;
	C)
	l1="m"
	;;
	*)
	echo "not a param"
	exit 1
	;;
esac

fname=$(echo "$2" | sed 's/\..*//')
ext=$(echo "$2" | sed 's/.*\.//')
nc=$(wc -"$l1" < "$2")

cp "$2" "${fname}_${nc}$1.${ext}"
