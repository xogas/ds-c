#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
bear=${BEAR:-bear}

make clean
if [ "$#" -eq 0 ]; then
    set -- all
fi
"$bear" --output compile_commands.json -- make "$@"
