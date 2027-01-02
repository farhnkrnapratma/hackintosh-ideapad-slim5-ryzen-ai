#!/usr/bin/env bash

set -euo pipefail

repo_root=$(git rev-parse --show-toplevel 2>/dev/null) || exit 0
hooks_dir=$(git rev-parse --path-format=absolute --git-path hooks)

for hook in pre-commit commit-msg pre-push; do
  src="$repo_root/.githooks/$hook"
  dest="$hooks_dir/$hook"
  [ -f "$src" ] || continue
  cp "$src" "$dest"
  chmod +x "$dest"
done
