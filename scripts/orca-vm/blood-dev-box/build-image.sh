#!/usr/bin/env bash
# Build the blood-dev-box image. Run by hand; re-run to refresh tools. Agent creds come from the host at runtime.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"
log "building $IMAGE"
# Match the host's Node version when node is on PATH; else the Dockerfile default.
node_arg=(); v="$(node --version 2>/dev/null)" && node_arg=(--build-arg "NODE_VERSION=${v#v}")
dk build --pull -t "$IMAGE" --build-arg "USERNAME=$SSH_USER" "${node_arg[@]}" "$BDB_DIR/image" >&2
dk run --rm --entrypoint bash "$IMAGE" -lc \
  'su - '"$SSH_USER"' -c "blood --version; clang --version | head -1; cmake --version | head -1; node --version; npm --version; curl --version | head -1; http --version; claude --version; codex --version"' >&2
state_merge "$(jq -cn --arg i "$IMAGE" --arg u "$SSH_USER" '{image:$i, username:$u}')"
cat "$BDB_STATE"
