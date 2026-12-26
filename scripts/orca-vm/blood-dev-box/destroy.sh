#!/usr/bin/env bash
# Orca `destroy`: remove the container and its known_hosts entry.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"
payload="$(cat)"
name="$(payload_resource "$payload")"; [ -n "$name" ] || die "no resource id or instance id in lifecycle payload"
port="$(jq -r '.recipeResult.userData.port // empty' <<<"$payload")"
key="$(jq -r '.recipeResult.userData.hostKey // empty' <<<"$payload")"
log "removing $name"
dk rm -f "$name" >/dev/null 2>&1 || log "$name was already gone"
untrust_endpoint "$port" "$key"
