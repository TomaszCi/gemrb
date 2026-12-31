#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Copies blood/ and the spike to build/python-spike, a workspace of its own, and runs `blood <arguments>` there.
# So the spike can use gemrb.audio and gemrb.host without being a member of the workspace that blood/check.sh tests.
set -euo pipefail
cd "$(dirname "$0")/../../.."
mkdir -p build/python-spike/migration/blood
cp -ru blood package.lock demo build/python-spike/
cp -r migration/blood/python-spike build/python-spike/migration/blood/
sed 's|members: \["blood/\*"\]|members: ["blood/*", "migration/blood/python-spike"]|' workspace.blood > build/python-spike/workspace.blood
cd build/python-spike
# Python never frees all of its memory, which alone gives thousands of leaks. A large quarantine hides if the memory grows.
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0:quarantine_size_mb=1:thread_local_quarantine_size_kb=64}
exec blood "$@"
