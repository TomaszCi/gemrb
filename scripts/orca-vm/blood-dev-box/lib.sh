# Shared helpers for blood-dev-box scripts. Sourced, not executed.
# Every script keeps stdout for its final JSON; all progress goes to stderr.

BDB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BDB_STATE="$BDB_DIR/state.json"
BDB_KEY="$BDB_DIR/keys/id_ed25519"
BDB_KNOWN_HOSTS="${BLOOD_DEV_BOX_KNOWN_HOSTS:-$HOME/.ssh/known_hosts}"

log() { printf '[blood-dev-box] %s\n' "$*" >&2; }
die() { log "ERROR: $*"; exit 1; }

# env var -> state.json -> fallback
cfg() { # cfg <ENV_NAME> <stateKey> <fallback>
  local v="${!1:-}"
  if [ -z "$v" ] && [ -f "$BDB_STATE" ]; then v="$(jq -r --arg k "$2" '.[$k] // empty' "$BDB_STATE")"; fi
  printf '%s' "${v:-$3}"
}

state_merge() { # state_merge '<json object>'
  local cur='{}'; [ -f "$BDB_STATE" ] && cur="$(cat "$BDB_STATE")"
  jq -n --argjson a "$cur" --argjson b "$1" '$a + $b' > "$BDB_STATE.tmp" && mv "$BDB_STATE.tmp" "$BDB_STATE"
}

# Use docker directly, or via `sg docker` when this login session predates docker-group membership.
dk() {
  if docker info >/dev/null 2>&1; then docker "$@"
  else sg docker -c "$(printf '%q ' docker "$@")"; fi
}

IMAGE="$(cfg BLOOD_DEV_BOX_IMAGE image blood-dev-box:latest)"
# Host credential files mounted read-only into each container (skipped if absent).
CLAUDE_CREDS="$(cfg BLOOD_DEV_BOX_CLAUDE_CREDS claudeCredentials "$HOME/.claude/.credentials.json")"
CODEX_AUTH="$(cfg BLOOD_DEV_BOX_CODEX_AUTH codexAuth "${CODEX_HOME:-$HOME/.codex}/auth.json")"
SSH_USER="$(cfg BLOOD_DEV_BOX_USER username dev)"

# Optional SSH git server on the host, reachable from containers under the same alias.
GIT_ALIAS="$(cfg BLOOD_DEV_BOX_GIT_ALIAS gitSshAlias '')"
GIT_HOST="$(cfg BLOOD_DEV_BOX_GIT_HOST gitSshHostInContainer host.docker.internal)"
GIT_PORT="$(cfg BLOOD_DEV_BOX_GIT_PORT gitSshPort 22)"
GIT_USER="$(cfg BLOOD_DEV_BOX_GIT_USER gitSshUser git)"
GIT_KEY="$(cfg BLOOD_DEV_BOX_GIT_KEY gitSshKey '')"; GIT_KEY="${GIT_KEY/#\~/$HOME}"
GIT_SERVER_CONTAINER="$(cfg BLOOD_DEV_BOX_GIT_SERVER_CONTAINER gitServerContainer '')"

# Home-relative dirs shared read-only from the host (space-separated).
SHARED_DIRS="$(cfg BLOOD_DEV_BOX_SHARED_DIRS sharedDirs '.claude/skills .agents/skills')"

# Original game files, mounted read-only at /game by the blood-dev-box-game recipe only.
GAME_DIR="$(cfg BLOOD_DEV_BOX_GAME_DIR gameDir '')"

SHARE_PLUGINS="$(cfg BLOOD_DEV_BOX_SHARE_PLUGINS sharePlugins true)"

cred_mounts() { # prints docker -v args, one per line
  [ -s "$CLAUDE_CREDS" ] && printf '%s\n' -v "$CLAUDE_CREDS:/run/host-agent-creds/claude/.credentials.json:ro"
  [ -s "$CODEX_AUTH" ]   && printf '%s\n' -v "$CODEX_AUTH:/run/host-agent-creds/codex/auth.json:ro"
  [ -n "$GIT_ALIAS" ] && [ -s "$GIT_KEY" ] && printf '%s\n' -v "$GIT_KEY:/run/host-agent-creds/git/id:ro"
  # Host Claude Code plugins + settings.json (copied in and path-rewritten by the entrypoint).
  if [ "$SHARE_PLUGINS" = true ]; then
    [ -d "$HOME/.claude/plugins" ]     && printf '%s\n' -v "$HOME/.claude/plugins:/run/host-agent-creds/claude-plugins:ro"
    [ -s "$HOME/.claude/settings.json" ] && printf '%s\n' -v "$HOME/.claude/settings.json:/run/host-agent-creds/claude/settings.json:ro"
  fi
  # Host skills, live and read-only, at the same paths under the container user's home
  # (~/.claude/skills links into ~/.agents/skills with relative symlinks).
  local d
  for d in $SHARED_DIRS; do
    [ -d "$HOME/$d" ] && printf '%s\n' -v "$HOME/$d:/home/$SSH_USER/$d:ro"
  done
  return 0
}

ensure_key() {
  [ -f "$BDB_KEY" ] && return 0
  log "generating SSH key $BDB_KEY"
  mkdir -p -m 700 "$(dirname "$BDB_KEY")"
  ssh-keygen -q -t ed25519 -N '' -C blood-dev-box -f "$BDB_KEY" >&2
}

container_name_for() { # container_name_for <instance-id>
  local id; id="$(printf '%s' "$1" | tr -c 'a-zA-Z0-9_.-' '-' | cut -c1-80)"
  printf 'blood-dev-box-%s' "$id"
}

published_port() { # published_port <container>
  dk port "$1" 22/tcp | grep -m1 '^127\.0\.0\.1:' | cut -d: -f2
}

container_host_key() { # container_host_key <container>  -> "type base64"
  local i
  for i in $(seq 1 50); do
    if dk exec "$1" test -s /etc/ssh/ssh_host_ed25519_key.pub 2>/dev/null; then
      dk exec "$1" cat /etc/ssh/ssh_host_ed25519_key.pub | awk '{print $1" "$2}'; return 0
    fi
    sleep 0.2
  done
  dk logs "$1" >&2 || true
  die "container $1 produced no SSH host key"
}

# Record the container's key (read via trusted docker exec) for its endpoint only.
trust_endpoint() { # trust_endpoint <port> <"type base64">
  mkdir -p "$(dirname "$BDB_KNOWN_HOSTS")"; touch "$BDB_KNOWN_HOSTS"; chmod 600 "$BDB_KNOWN_HOSTS"
  ssh-keygen -q -R "[127.0.0.1]:$1" -f "$BDB_KNOWN_HOSTS" >/dev/null 2>&1 || true
  rm -f "$BDB_KNOWN_HOSTS.old"
  printf '[127.0.0.1]:%s %s\n' "$1" "$2" >> "$BDB_KNOWN_HOSTS"
}

# Drop the endpoint entry only if it still holds this container's key.
untrust_endpoint() { # untrust_endpoint <port> <"type base64">
  [ -n "$1" ] && [ -n "$2" ] && [ -f "$BDB_KNOWN_HOSTS" ] || return 0
  if grep -qxF "[127.0.0.1]:$1 $2" "$BDB_KNOWN_HOSTS"; then
    ssh-keygen -q -R "[127.0.0.1]:$1" -f "$BDB_KNOWN_HOSTS" >/dev/null 2>&1 || true
    rm -f "$BDB_KNOWN_HOSTS.old"
  fi
}

ssh_opts() { # ssh_opts <port>
  printf '%s\n' -i "$BDB_KEY" -p "$1" -o IdentitiesOnly=yes -o BatchMode=yes \
    -o StrictHostKeyChecking=yes -o "UserKnownHostsFile=$BDB_KNOWN_HOSTS" -o ConnectTimeout=5
}

wait_ssh() { # wait_ssh <port>
  local i opts; mapfile -t opts < <(ssh_opts "$1")
  for i in $(seq 1 50); do
    ssh "${opts[@]}" "$SSH_USER@127.0.0.1" true 2>/dev/null && return 0
    sleep 0.3
  done
  ssh "${opts[@]}" "$SSH_USER@127.0.0.1" true || die "SSH to 127.0.0.1:$1 never came up"
}

# Inside the container: Host <alias> -> host git server, with its host key pinned.
setup_git_remote_access() { # setup_git_remote_access <port>
  [ -n "$GIT_ALIAS" ] || return 0
  [ -s "$GIT_KEY" ] || { log "WARNING: git key $GIT_KEY missing; skipping $GIT_ALIAS setup"; return 0; }
  local hk=""
  if [ -n "$GIT_SERVER_CONTAINER" ]; then   # read the server key via trusted docker exec
    hk="$(dk exec "$GIT_SERVER_CONTAINER" sh -c 'cat /etc/ssh/ssh_host_ed25519_key.pub' 2>/dev/null | awk '{print $1" "$2}')" || true
  fi
  local kh_host="$GIT_HOST"; [ "$GIT_PORT" = 22 ] || kh_host="[$GIT_HOST]:$GIT_PORT"
  ssh_run "$1" "$(printf 'set -e
mkdir -p ~/.ssh && chmod 700 ~/.ssh
touch ~/.ssh/config ~/.ssh/known_hosts && chmod 600 ~/.ssh/config ~/.ssh/known_hosts
if ! grep -q "^Host %s\$" ~/.ssh/config; then
  printf "Host %%s\n  HostName %%s\n  Port %%s\n  User %%s\n  IdentityFile ~/.ssh/git_id\n  IdentitiesOnly yes\n  StrictHostKeyChecking %%s\n  LogLevel ERROR\n" %q %q %q %q %q >> ~/.ssh/config
fi
if [ -n %q ]; then ssh-keygen -q -R %q >/dev/null 2>&1 || true; rm -f ~/.ssh/known_hosts.old; printf "%%s %%s\n" %q %q >> ~/.ssh/known_hosts; fi' \
    "$GIT_ALIAS" "$GIT_ALIAS" "$GIT_HOST" "$GIT_PORT" "$GIT_USER" "$([ -n "$hk" ] && echo yes || echo accept-new)" \
    "$hk" "$kh_host" "$kh_host" "$hk")" >&2
  [ -n "$hk" ] || log "WARNING: could not read git server host key; container uses accept-new for $GIT_ALIAS"
}

# Give git in the container the host's GitHub token: GH_TOKEN_GEM, else the gh login's. It goes over stdin into RAM (/dev/shm), never to
# disk or `docker inspect`, and is gone when the container stops; resume sends a fresh one.
# shortcut: gh login tokens expire after hours; suspend and resume a long-lived container to refresh.
setup_github_access() { # setup_github_access <port>
  local token="${GH_TOKEN_GEM:-}"
  # Orca's own environment lacks GH_TOKEN_GEM: it is a fish universal variable.
  [ -n "$token" ] || token="$(fish -c 'echo $GH_TOKEN_GEM' 2>/dev/null)" || true
  [ -n "$token" ] || token="$(gh auth token --hostname github.com 2>/dev/null)" || true
  [ -n "$token" ] || { log "WARNING: no GitHub token on the host (set GH_TOKEN_GEM or run 'gh auth login'); git push will fail"; return 0; }
  printf '%s\n' "$token" | ssh_run "$1" 'set -e; umask 077; cat > /dev/shm/gh-token
git config --global credential.https://github.com.helper "!f() { [ \"\$1\" != get ] || { echo username=x-access-token; echo \"password=\$(cat /dev/shm/gh-token)\"; }; }; f"' >&2
}

# Turn on the host's default agent modes (caveman, ponytail) in the container: Codex reads them from
# AGENTS.md, Claude gets caveman from a SessionStart hook (ponytail comes with the shared plugins).
share_agent_modes() { # share_agent_modes <port>
  [ "$SHARE_PLUGINS" = true ] || return 0
  local rules="${CODEX_HOME:-$HOME/.codex}/AGENTS.md" settings="$HOME/.claude/settings.json" hook=""
  if [ -s "$rules" ]; then
    ssh_run "$1" 'set -e; new="$(cat)"; f=~/.codex/AGENTS.md; mkdir -p ~/.codex; touch "$f"
      grep -qxF -- "$(head -n1 <<<"$new")" "$f" || printf "\n%s\n" "$new" >> "$f"' < "$rules" >&2
  else log "WARNING: $rules not found; codex runs without the host's modes"; fi
  [ ! -s "$settings" ] || hook="$(jq -c '[.hooks.SessionStart[]? | select(tostring | contains("/skills/caveman/"))] | select(length > 0)' "$settings")"
  if [ -n "$hook" ]; then
    ssh_run "$1" 'set -e; hook="$(cat)"; f=~/.claude/settings.json; [ -s "$f" ] || echo "{}" > "$f"
      grep -qF /skills/caveman/ "$f" || { jq --argjson h "$hook" ".hooks.SessionStart += \$h" "$f" > "$f.tmp"; chmod 600 "$f.tmp"; mv "$f.tmp" "$f"; }' <<<"$hook" >&2
  else log "WARNING: no caveman hook in $settings; claude runs without caveman"; fi
}

ssh_run() { # ssh_run <port> <remote command>
  local opts; mapfile -t opts < <(ssh_opts "$1")
  ssh "${opts[@]}" "$SSH_USER@127.0.0.1" "$2"
}

# Recipe result (SSH shape) on stdout.
emit_result() { # emit_result <container> <port> <projectRoot> <hostKey>
  jq -cn --arg name "$1" --arg port "$2" --arg root "$3" --arg user "$SSH_USER" \
         --arg key "$BDB_KEY" --arg hk "$4" '{
    schemaVersion: 1,
    connection: { type: "ssh", projectRoot: $root,
      target: { label: $name, host: "127.0.0.1", port: ($port|tonumber), username: $user,
                identityFile: $key, identitiesOnly: true } },
    userData: { provider: "blood-dev-box", resourceId: $name, projectRoot: $root,
                port: ($port|tonumber), hostKey: $hk } }'
}

# Lifecycle payload (stdin JSON) helpers.
payload_resource() { # payload_resource <payload>
  local r; r="$(jq -r '.recipeResult.userData.resourceId // empty' <<<"$1")"
  if [ -z "$r" ]; then
    local inst; inst="$(jq -r '.instanceId // .recipeResult.instanceId // empty' <<<"$1")"
    [ -n "$inst" ] && r="$(container_name_for "$inst")"
  fi
  printf '%s' "$r"
}
