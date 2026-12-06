#!/usr/bin/env bash
# Local mirror of .github/workflows/ci.yml, to check a branch before merging it
# into main (CI only sees main, because only main is pushed).
#   tools/ci_local.sh              all steps
#   tools/ci_local.sh --asan       host tests also with AddressSanitizer + UBSan (as CI does)
#   tools/ci_local.sh --no-build   skip the firmware build (pio run)
# Every step runs even if an earlier one fails. SKIPPED steps (missing tool)
# are listed in the summary but do not fail the run. Exit 1 if any step failed.
set -uo pipefail
cd "$(dirname "$0")/.."

asan=""
build=1
for a in "$@"; do
  case "$a" in
    --asan) asan="--asan" ;;
    --no-build) build=0 ;;
    *) echo "usage: $0 [--asan] [--no-build]" >&2; exit 2 ;;
  esac
done

failed=()
skipped=()

begin() { echo; echo "== $1 =="; }
fail()  { failed+=("$1"); echo "-> FAILED: $1"; }
skip()  { skipped+=("$1 ($2)"); echo "-> SKIPPED: $1 ($2)"; }

begin "host tests"
./test/run_tests.sh $asan || fail "host tests"

begin "i18n"
python3 tools/test_i18n_formats.py || fail "i18n"

begin "generated headers"
if python3 -c "import PIL" 2>/dev/null; then
  # The generators write in place: compare against the committed files, then
  # put the working-tree copies back so the check never leaves them changed.
  saved=$(mktemp -d)
  cp dex.h species.h "$saved/"
  if python3 tools/gen_dex.py && python3 tools/sprites.py emit \
     && git diff --exit-code -- dex.h species.h; then
    :
  else
    fail "generated headers"
  fi
  cp "$saved/dex.h" "$saved/species.h" .
  rm -rf "$saved"
else
  skip "generated headers" "pillow missing; try: uv run --with pillow tools/ci_local.sh"
fi

begin "lint"
if command -v uv >/dev/null 2>&1; then
  uvx ruff check tools/ || fail "lint"
elif command -v ruff >/dev/null 2>&1; then
  ruff check tools/ || fail "lint"
else
  skip "lint" "neither uv nor ruff on PATH"
fi

begin "release gate"
python3 tools/release.py check || fail "release gate"

begin "firmware build"
if [[ $build -eq 0 ]]; then
  skip "firmware build" "--no-build"
elif ! command -v pio >/dev/null 2>&1; then
  skip "firmware build" "pio not on PATH"
else
  pio run -e tamapoke || fail "firmware build"
fi

echo
echo "== summary =="
for s in "${skipped[@]+"${skipped[@]}"}"; do echo "SKIPPED: $s"; done
if [[ ${#failed[@]} -gt 0 ]]; then
  for s in "${failed[@]}"; do echo "FAILED:  $s"; done
  exit 1
fi
echo "ALL OK"
