#!/bin/sh
set -e

if [ "$#" -eq 0 ]; then
    echo "No programs to run"
    exit 0
fi

for bin in "$@"; do
    echo "RUN $bin"
    "$bin"
done
