#!/bin/sh
set -e

for bin in "$@"; do
    echo "RUN $bin"
    "$bin"
done
