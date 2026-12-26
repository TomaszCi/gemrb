#!/usr/bin/env bash
# Orca `resume`: start the container again and re-emit the recipe result (port may change).
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"
payload="$(cat)"
name="$(payload_resource "$payload")"; [ -n "$name" ] || die "no resource id in lifecycle payload"
project_root="$(jq -r '.recipeResult.userData.projectRoot // .recipeResult.connection.projectRoot // empty' <<<"$payload")"
[ -n "$project_root" ] || die "no projectRoot in lifecycle payload"
old_port="$(jq -r '.recipeResult.userData.port // empty' <<<"$payload")"
old_key="$(jq -r '.recipeResult.userData.hostKey // empty' <<<"$payload")"

log "starting $name"
dk start "$name" >/dev/null
port="$(published_port "$name")"; [ -n "$port" ] || die "no published SSH port for $name"
host_key="$(container_host_key "$name")"
[ "$port" != "$old_port" ] && untrust_endpoint "$old_port" "$old_key"
trust_endpoint "$port" "$host_key"
wait_ssh "$port"
setup_github_access "$port"
emit_result "$name" "$port" "$project_root" "$host_key"
