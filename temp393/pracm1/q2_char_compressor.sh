#!/bin/bash

if [[ ! -f "$1" ]]; then 
	exit 1
fi

cat "$1" | tr -s '[:print:]' 
