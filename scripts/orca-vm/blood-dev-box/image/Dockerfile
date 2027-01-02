# blood-dev-box base image, for porting GemRB to Blood:
# GemRB C++ build/test deps + Blood toolchain + Blood `ui` deps + Node + sshd + Claude Code + Codex.
# Debian trixie: clang 19 by default (Blood `ui` needs Clang 19+ on Linux).
FROM debian:trixie

ARG USERNAME=dev
ARG BLOOD_VERSION=0.0.23
ARG WGPU_NATIVE_VERSION=v29.0.1.1

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      openssh-server sudo ca-certificates curl httpie git jq less procps xz-utils unzip \
      build-essential cmake ninja-build pkg-config gdb ccache clang clangd lld \
      zlib1g-dev libsdl2-dev libsdl2-mixer-dev libopenal-dev libfreetype-dev libvlc-dev \
      libpng-dev libvorbis-dev python3-dev libgtest-dev xvfb xauth \
      libvulkan-dev mesa-vulkan-drivers vulkan-tools libwayland-dev libxcb1-dev \
      libxkbcommon-dev libxkbcommon-x11-dev libharfbuzz-dev libfontconfig-dev locales \
# GemRB's UTF8_stricmp builds std::locale("en_US.UTF-8"); tests throw without it.
 && sed -i 's/^# *en_US.UTF-8/en_US.UTF-8/' /etc/locale.gen && locale-gen \
 && rm -rf /var/lib/apt/lists/*

# wgpu-native in /usr/local, where Blood's `ui` package looks for it.
RUN cd /tmp \
 && curl -fsSLO "https://github.com/gfx-rs/wgpu-native/releases/download/${WGPU_NATIVE_VERSION}/wgpu-linux-x86_64-release.zip" \
 && unzip -q wgpu-linux-x86_64-release.zip -d wgpu \
 && cp -r wgpu/include/. /usr/local/include/ && cp -r wgpu/lib/. /usr/local/lib/ \
 && rm -rf wgpu wgpu-linux-x86_64-release.zip && ldconfig \
 && ls /usr/local/lib/libwgpu_native*

# Official Node.js build, same version as the host (build-image.sh passes the host's `node --version`).
ARG NODE_VERSION=26.15.1
RUN arch="$(dpkg --print-architecture | sed 's/amd64/x64/')" \
 && f="node-v${NODE_VERSION}-linux-${arch}.tar.xz" \
 && cd /tmp \
 && curl -fsSLO "https://nodejs.org/dist/v${NODE_VERSION}/${f}" \
 && curl -fsSL "https://nodejs.org/dist/v${NODE_VERSION}/SHASUMS256.txt" | grep " ${f}\$" | sha256sum -c - \
 && tar -xJf "$f" -C /usr/local --strip-components=1 --no-same-owner \
 && rm "$f" \
 && node --version && npm --version

# Codex CLI (npm). Claude Code is installed per-user below.
# npm skips Codex's aliased platform package (optional dep); install it explicitly.
RUN npm install -g @openai/codex \
 && arch="$(dpkg --print-architecture | sed 's/amd64/x64/')" \
 && cd /usr/local/lib/node_modules/@openai/codex && v="$(jq -r .version package.json)" \
 && { codex --version || npm install --no-save "@openai/codex-linux-${arch}@npm:@openai/codex@${v}-linux-${arch}"; } \
 && codex --version && npm cache clean --force

# OpenSpec CLI: the e2e-first skill keeps migration specs/changes in openspec/.
RUN npm install -g @fission-ai/openspec@latest && openspec --version && npm cache clean --force

RUN useradd -m -s /bin/bash "$USERNAME" \
 && echo "$USERNAME ALL=(ALL) NOPASSWD:ALL" > "/etc/sudoers.d/$USERNAME" \
 && chmod 440 "/etc/sudoers.d/$USERNAME"

USER $USERNAME
RUN curl -fsSL https://claude.ai/install.sh | bash
# Blood toolchain, pinned to the version the GemRB migration plan targets (installer verifies checksums).
RUN cd /tmp \
 && curl -fsSLO https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh \
 && sh install.sh --version "$BLOOD_VERSION" && rm install.sh \
 && ~/.blood/bin/blood --version
# Point both agents at Blood's bundled agent skill and guides.
RUN mkdir -p ~/.claude ~/.codex \
 && printf '%s\n' \
      '# Blood' \
      'Blood toolchain is in ~/.blood (`blood --version`). Before writing Blood code read' \
      '~/.blood/default/share/skill/SKILL.md and run `blood guide`, `blood guide std`, `blood guide list`.' \
      'Run `blood check` and `blood test` after edits.' \
      'GemRB migration plan: migration/blood/README.md in the gemrb repo.' \
    | tee ~/.claude/CLAUDE.md > ~/.codex/AGENTS.md
USER root

# Docker ENV is not visible to SSH sessions: export the toolchain via PAM env (all sessions)
# and profile.d (login shells, since /etc/profile resets PATH).
RUN printf '%s\n' \
      "PATH=\"/home/$USERNAME/.blood/bin:/home/$USERNAME/.local/bin:/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin\"" "LANG=en_US.UTF-8" > /etc/environment \
 && printf '%s\n' \
      'export PATH="$HOME/.blood/bin:$HOME/.local/bin:$PATH" LANG=en_US.UTF-8' > /etc/profile.d/blood-dev-box.sh

# GemRB's CMake configure installs admin/pre-commit, which needs `python` and clang-format.
# `blood test --asan` links Clang's compiler-rt, which Debian only recommends with clang.
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends clang-format python-is-python3 libclang-rt-dev gh \
 && rm -rf /var/lib/apt/lists/*

# Orca asks `gh` for a fork's parent and refuses the workspace if its answer differs from the desktop's.
# The wrapper reads the token that lib.sh keeps in RAM, so gh never stores it on disk.
RUN printf '%s\n' '#!/bin/sh' \
      '[ -n "$GH_TOKEN" ] || GH_TOKEN="$(cat /dev/shm/gh-token 2>/dev/null)"' \
      'export GH_TOKEN' 'exec /usr/bin/gh "$@"' > /usr/local/bin/gh \
 && chmod 755 /usr/local/bin/gh && gh --version

# sshd: key-only, no root. Host keys are generated per container by the entrypoint.
RUN printf '%s\n' \
      'PasswordAuthentication no' \
      'KbdInteractiveAuthentication no' \
      'PermitRootLogin no' \
      'PubkeyAuthentication yes' \
      'AllowTcpForwarding yes' > /etc/ssh/sshd_config.d/blood-dev-box.conf \
 && rm -f /etc/ssh/ssh_host_* \
 && mkdir -p /run/sshd

COPY orca-docker-ssh-entrypoint /usr/local/bin/orca-docker-ssh-entrypoint
RUN chmod 755 /usr/local/bin/orca-docker-ssh-entrypoint

ENV BLOOD_DEV_BOX_USER=$USERNAME
EXPOSE 22
ENTRYPOINT ["/usr/local/bin/orca-docker-ssh-entrypoint"]
