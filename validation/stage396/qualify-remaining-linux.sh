#!/usr/bin/env bash
# Verify the archived evidence, then run only groups containing uncovered cases.
# The existing runner resumes matching results in its own persistent evidence directory.
# A selected run does not assert complete Linux/platform qualification.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
cd "$here/../.."
remaining=$(python3 "$here/verify-frozen-evidence.py" --targets)
if [[ -z "$remaining" ]]; then
  echo 'No uncovered archived native cases. Replay and platform gates remain separate.'
  exit 0
fi
args=()
while IFS= read -r target; do args+=(--target "$target"); done <<< "$remaining"
exec python3 "$here/qualify-batches-linux.py" "${args[@]}" "$@"
