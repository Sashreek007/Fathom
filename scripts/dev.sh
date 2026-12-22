#!/usr/bin/env bash
# Runs a command inside Fathom's Linux container.
#
#   scripts/dev.sh                  open a shell
#   scripts/dev.sh cmake --version  run one command and exit
#
# The project folder appears inside the container as /fathom, so files you
# edit on your machine are the ones that get built.
set -euo pipefail
cd "$(dirname "$0")/.."

# Docker skips this when the Dockerfile hasn't changed. Passing the Dockerfile
# on its own keeps Docker from copying the whole project first.
echo "Preparing the container (the first time takes a few minutes)..." >&2
docker build --quiet --tag fathom-dev - < Dockerfile > /dev/null

# A shell needs a terminal, but scripts and CI don't have one.
terminal=""
if [ -t 0 ]; then terminal="--tty"; fi

exec docker run --rm --interactive $terminal \
    --volume "$PWD:/fathom" \
    fathom-dev "${@:-bash}"
