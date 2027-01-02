#!/usr/bin/env bash
# Orca `create`: boot a blood-dev-box container and print the SSH recipe result.
# Runs from the project's repo root; seeds the container with that repo's committed branches.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

repo_dir="$PWD"
image="$IMAGE"
dk image inspect "$image" >/dev/null 2>&1 || die "image $image not found; build it first: $BDB_DIR/build-image.sh"
ensure_key

instance="${ORCA_VM_INSTANCE_ID:-manual-$(date +%s)}"
name="$(container_name_for "$instance")"
repo_base="$(basename "$repo_dir")"
project_root="/home/$SSH_USER/workspace/$(printf %s "$repo_base" | tr -c 'a-zA-Z0-9_.-' -)"

cleanup_on_error() { local rc=$?; [ "$rc" -ne 0 ] && { log "create failed; removing $name"; dk rm -f "$name" >/dev/null 2>&1 || true; }; }
trap cleanup_on_error EXIT

# Idempotent per instance id: reuse a container a timed-out run already started.
if dk container inspect "$name" >/dev/null 2>&1; then
  log "reusing existing container $name"
  dk start "$name" >/dev/null
else
  log "starting $name from $image"
  mapfile -t mounts < <(cred_mounts)
  if [ "${ORCA_RECIPE_ID:-}" = blood-dev-box-game ]; then
    [ -d "$GAME_DIR" ] || die "game directory '$GAME_DIR' not found; set gameDir in $BDB_STATE"
    mounts+=(-v "$GAME_DIR:/game:ro")
  fi
  [ -s "$CLAUDE_CREDS" ] || log "WARNING: $CLAUDE_CREDS not found; claude will not be logged in"
  [ -s "$CODEX_AUTH" ]   || log "WARNING: $CODEX_AUTH not found; codex will not be logged in (run 'codex login' on the host)"
  dk run -d --name "$name" --hostname "$name" \
    --label orca.recipe=blood-dev-box --label "orca.instance=$instance" \
    --add-host=host.docker.internal:host-gateway \
    -p 127.0.0.1::22 -e "ORCA_SSH_PUBLIC_KEY=$(cat "$BDB_KEY.pub")" \
    -e "BLOOD_DEV_BOX_HOST_HOME=$HOME" \
    ${mounts[@]+"${mounts[@]}"} "$image" >/dev/null
fi

port="$(published_port "$name")"; [ -n "$port" ] || die "no published SSH port for $name"
host_key="$(container_host_key "$name")"
trust_endpoint "$port" "$host_key"
wait_ssh "$port"
log "ssh ready on 127.0.0.1:$port"
setup_git_remote_access "$port"
setup_github_access "$port"
share_agent_modes "$port"
# Commits made in the container use the host's git identity.
for k in user.name user.email; do
  v="$(git -C "$repo_dir" config "$k")" || { log "WARNING: git $k is not set on the host"; continue; }
  ssh_run "$port" "$(printf 'git config --global %q %q' "$k" "$v")" >&2
done

# Seed the repo at projectRoot (Orca creates its worktree from it).
ssh_run "$port" "$(printf 'set -e; mkdir -p %q; cd %q; [ -d .git ] || git init -q; git config receive.denyCurrentBranch ignore' "$project_root" "$project_root")" >&2

if git -C "$repo_dir" rev-parse --git-dir >/dev/null 2>&1 && git -C "$repo_dir" rev-parse -q --verify HEAD >/dev/null; then
  branch="$(git -C "$repo_dir" symbolic-ref -q --short HEAD || echo main)"
  head="$(git -C "$repo_dir" rev-parse HEAD)"
  origin="$(git -C "$repo_dir" remote get-url origin 2>/dev/null || true)"
  log "pushing $repo_dir branches to container"
  GIT_SSH_COMMAND="ssh $(ssh_opts "$port" | tr '\n' ' ')" \
    git -C "$repo_dir" push -q --force "ssh://$SSH_USER@127.0.0.1:$port$project_root" \
      'refs/heads/*:refs/heads/*' 'refs/tags/*:refs/tags/*' >&2
  # gh-resolved=base makes gh use origin, not a fork's parent, for PRs.
  ssh_run "$port" "$(printf 'set -e; cd %q; git checkout -q -f -B %q %q; if [ -n %q ]; then git remote add origin %q 2>/dev/null || git remote set-url origin %q; git config remote.origin.gh-resolved base; fi' \
    "$project_root" "$branch" "$head" "$origin" "$origin" "$origin")" >&2
else
  log "$repo_dir has no commits; creating an empty repo in the container"
  ssh_run "$port" "$(printf 'set -e; cd %q; git rev-parse -q --verify HEAD >/dev/null || git -c user.name=blood-dev-box -c user.email=blood-dev-box@localhost commit -q --allow-empty -m init' "$project_root")" >&2
fi

ssh_run "$port" 'blood --version && clang --version | head -1 && curl --version | head -1 && http --version
  claude auth status >/dev/null 2>&1 && echo "claude: logged in" || echo "claude: NOT logged in"
  codex login status >/dev/null 2>&1 && echo "codex: logged in" || echo "codex: NOT logged in"
  gh auth status >/dev/null 2>&1 && echo "gh: logged in" || echo "gh: NOT logged in"' >&2
if [ -n "$GIT_ALIAS" ] && [ -n "${origin:-}" ]; then
  ssh_run "$port" "$(printf 'cd %q && git ls-remote origin HEAD >/dev/null && echo "git origin: reachable" || echo "git origin: NOT reachable"' "$project_root")" >&2
fi

trap - EXIT
emit_result "$name" "$port" "$project_root" "$host_key"
