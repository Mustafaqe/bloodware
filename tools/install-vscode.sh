#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build
root="$PWD"
cd editors/vscode
npx --yes @vscode/vsce@3.6.2 package --no-dependencies --allow-missing-repository --out "$root/.build/blood.vsix"
code --install-extension "$root/.build/blood.vsix"
