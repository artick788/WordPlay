#!/usr/bin/env bash
# Builds WordPlay and installs it as a .deb with apt, or in ~/.local with --user. See VelyraBuildUtils/README.md.
set -euo pipefail
cd "$(dirname "$0")"
git submodule update --init --recursive
exec VelyraBuildUtils/ci/install.sh "$@"
