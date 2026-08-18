#!/bin/bash
# run_clangformat.sh — clang-format wrapper for STM32 embedded firmware projects
#
# Usage:
#   scripts/run_clangformat.sh           # format all project files in Core/ (in-place)
#   scripts/run_clangformat.sh --check   # dry-run: exit 1 if any file needs formatting
#   scripts/run_clangformat.sh Core/Src/foo.c  # format specific files
#
# Setup: sudo apt install python3-pip && pip install -r scripts/requirements.txt

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$REPO_ROOT"

# ---------------------------------------------------------------------------
# Locate clang-format >= 15 — pip-installed takes priority over system package
# ---------------------------------------------------------------------------
cf_version() { "$1" --version 2>/dev/null | grep -oP '\d+' | head -1; }

CF_BIN=""
for candidate in \
    "$HOME/.local/bin/clang-format" \
    "clang-format" \
    "clang-format-18" \
    "clang-format-17" \
    "clang-format-16" \
    "clang-format-15"; do
    if command -v "$candidate" &>/dev/null || [[ -x "$candidate" ]]; then
        v=$(cf_version "$candidate")
        if [[ -n "$v" && "$v" -ge 15 ]]; then
            CF_BIN="$candidate"
            break
        fi
    fi
done

if [[ -z "$CF_BIN" ]]; then
    echo "error: clang-format >= 15 not found." >&2
    echo "  Install: sudo apt install python3-pip && pip install -r scripts/requirements.txt" >&2
    exit 1
fi

DEFAULT_DIRS=(
	"app"
	"drivers"
	"middleware"
	"src"
)

EXCLUDE_DIRS=(
    "flashdb"         # FlashDB key-value store library
    "intins_core"     # third-party core library
)

EXCLUDE_FILES=(
	"platform_config.h"
	"platform.c"
	"platform.h"
	"lscript.ld"
)

# ---------------------------------------------------------------------------
# Parse arguments
# ---------------------------------------------------------------------------
CHECK_MODE=0
FILES=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --check) CHECK_MODE=1; shift ;;
        --help|-h)
            sed -n '2,8p' "$0" | sed 's/^# \{0,1\}//'
            exit 0
            ;;
        *) FILES+=("$1"); shift ;;
    esac
done

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
is_excluded() {
    local path="$1"
    local base
    base=$(basename "$path")
    for dir in "${EXCLUDE_DIRS[@]}"; do
        [[ "$path" == *"/$dir/"* || "$path" == *"/$dir" ]] && return 0
    done
    for file in "${EXCLUDE_FILES[@]}"; do
        [[ "$base" == "$file" ]] && return 0
    done
    return 1
}

# ---------------------------------------------------------------------------
# Collect files
# ---------------------------------------------------------------------------
if [[ ${#FILES[@]} -eq 0 ]]; then
    while IFS= read -r -d '' f; do
        is_excluded "$f" || FILES+=("$f")
    done < <(find "${DEFAULT_DIRS[@]}" \( -name "*.c" -o -name "*.h" \) -print0 | sort -z)
else
    FILTERED=()
    for f in "${FILES[@]}"; do
        is_excluded "$f" || FILTERED+=("$f")
    done
    FILES=("${FILTERED[@]}")
fi

if [[ ${#FILES[@]} -eq 0 ]]; then
    echo "No source files found." >&2
    exit 0
fi

# ---------------------------------------------------------------------------
# Run
# ---------------------------------------------------------------------------
if [[ $CHECK_MODE -eq 1 ]]; then
    NEEDS_FORMAT=()
    for f in "${FILES[@]}"; do
        if ! $CF_BIN --dry-run --Werror "$f" &>/dev/null; then
            NEEDS_FORMAT+=("$f")
        fi
    done

    echo ""
    echo "========================================="
    echo " clang-format check"
    echo "========================================="
    printf " Files checked : %d\n" "${#FILES[@]}"
    printf " Need format   : %d\n" "${#NEEDS_FORMAT[@]}"

    if [[ ${#NEEDS_FORMAT[@]} -gt 0 ]]; then
        echo ""
        echo " Files needing format:"
        for f in "${NEEDS_FORMAT[@]}"; do
            echo "   $f"
        done
        echo "========================================="
        exit 1
    fi
    echo "========================================="
else
    $CF_BIN -i "${FILES[@]}"
    printf "Formatted %d files.\n" "${#FILES[@]}"
fi
