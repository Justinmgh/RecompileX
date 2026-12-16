#!/usr/bin/env bash
set -euo pipefail

ROOT="$(git rev-parse --show-toplevel)"
export GITHUB_REPOSITORY="${GITHUB_REPOSITORY:-icbto09/RecompileX}"
if [[ $# -gt 0 ]]; then
  BUILD_DIR="$1"
else
  BUILD_DIR="$(mktemp -d "${TMPDIR:-/tmp}/recompilex-pages.XXXXXX")"
fi
mkdir -p "$BUILD_DIR"
WEB_DIR="$BUILD_DIR/web"
OPEN_PR="$BUILD_DIR/open-pr-progress.json"

run_stage() {
  local stage="$1"
  shift
  printf 'Pages preflight stage: %s\n' "$stage"
  if ! "$@"; then
    printf 'Pages preflight failed at stage: %s\n' "$stage" >&2
    return 1
  fi
}

run_stage "release download, source revision and archive integrity" python3 "$ROOT/tools/build_web.py" --build "$BUILD_DIR" --release
python3 - "$OPEN_PR" <<'PY'
import json
import sys
from datetime import datetime, timezone
from pathlib import Path
Path(sys.argv[1]).write_text(json.dumps({"available": False, "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"), "reason": "estimator failed before producing a result"}) + "\n", encoding="utf-8")
PY
if ! python3 "$ROOT/tools/progress_prs.py" --output "$OPEN_PR"; then
  printf 'Pages preflight note: open-PR estimate unavailable; using workflow fallback.\n'
fi
run_stage "progress and shader-source generation" python3 "$ROOT/tools/progress.py" --require-shader-source --open-pr-estimate "$OPEN_PR" "$WEB_DIR"
run_stage "input mapper staging" install -D -m 0644 "$ROOT/tools/input-mapper/index.html" "$WEB_DIR/input-mapper/index.html"
for file in styles.css app.js mapping.js keys.js capture.js validation.js i18n.js dropdown.js; do
  run_stage "input mapper staging ($file)" install -m 0644 "$ROOT/tools/input-mapper/$file" "$WEB_DIR/input-mapper/$file"
done
run_stage "progress history generation" python3 "$ROOT/tools/progress_history.py" "$WEB_DIR"
run_stage "homepage and route assembly" python3 "$ROOT/tools/prepare_pages.py" --artifact "$WEB_DIR" --website "$ROOT/website"
printf 'Pages preflight assembled locally at %s; nothing was uploaded or deployed.\n' "$WEB_DIR"
