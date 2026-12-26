#!/usr/bin/env bash
# Orca `suspend`: stop the container (filesystem is kept).
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"
payload="$(cat)"
name="$(payload_resource "$payload")"; [ -n "$name" ] || die "no resource id in lifecycle payload"
log "stopping $name"
dk stop "$name" >/dev/null
