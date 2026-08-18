#!/bin/bash
# run_cppcheck.sh — cppcheck static analysis wrapper for STM32 embedded firmware
#
# Usage:
#   scripts/run_cppcheck.sh                    # analyse all project files in Core/
#   scripts/run_cppcheck.sh Core/Src/foo.c     # analyse specific file(s)
#   scripts/run_cppcheck.sh --xml              # output XML (for CI / IDE integration)
#
# Install: sudo apt install cppcheck

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$REPO_ROOT"

# ---------------------------------------------------------------------------
# Verify cppcheck is available
# ---------------------------------------------------------------------------
if ! command -v cppcheck &>/dev/null; then
    echo "error: cppcheck not found." >&2
    echo "  Install: sudo apt install cppcheck" >&2
    exit 1
fi

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------
DEFAULT_DIRS=(
	"app"
	"drivers"
	"middleware"
	"src"
)

# Vendor / third-party directories — excluded from analysis
EXCLUDE_DIRS=(
    "flashdb"         # FlashDB key-value store library
)


EXCLUDE_FILES=(
	"platform_config.h"
	"platform.c"
	"platform.h"
	"lscript.ld"
)

# Include paths — project headers only.
# Drivers/ (HAL, CMSIS) are intentionally excluded: they are vendor code not
# analysed by cppcheck, and adding them generates false positives without
# finding additional real bugs in project code.
INCLUDES=(
    "-ICore/Inc"
    "-ICore/Inc/flashdb/fal"
    "-ICore/Inc/flashdb/flash_db"
)

# Preprocessor defines — mirrors CubeIDE Preprocessor tab (from .cproject)
# To update: grep "listOptionValue" .cproject | grep -v 'builtIn="true"'
DEFINES=(
    "-DSTM32G473xx"     # MCU variant — from .cproject Preprocessor tab
    "-DUSE_HAL_DRIVER"  # use ST HAL — from .cproject Preprocessor tab
    "-D__GNUC__"        # GCC compiler — needed to expand __attribute__ macros
    "-D__arm__"         # ARM target — affects platform guards in CMSIS/HAL
    # To find additional compiler-predefined macros for this target, run:
    # arm-none-eabi-gcc -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -dM -E - < /dev/null
)

SUPPRESSIONS="--suppressions-list=$SCRIPT_DIR/cppcheck-suppressions.txt"

# ---------------------------------------------------------------------------
# Parse arguments
# ---------------------------------------------------------------------------
XML_MODE=0
FILES=()
EXTRA_OPTS=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --xml)
            XML_MODE=1; shift ;;
        --help|-h)
            sed -n '2,7p' "$0" | sed 's/^# \{0,1\}//'
            exit 0 ;;
        -*)
            EXTRA_OPTS+=("$1"); shift ;;
        *)
            FILES+=("$1"); shift ;;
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
        [[ "$path" == "$dir"* ]] && return 0
    done
    for file in "${EXCLUDE_FILES[@]}"; do
        [[ "$base" == "$file" ]] && return 0
    done
    return 1
}

# ---------------------------------------------------------------------------
# Collect files or directories to analyse
# ---------------------------------------------------------------------------
TARGETS=()
if [[ ${#FILES[@]} -eq 0 ]]; then
    # Pass directories directly — cppcheck handles recursion
    for dir in "${DEFAULT_DIRS[@]}"; do
        TARGETS+=("$dir")
    done
else
    for f in "${FILES[@]}"; do
        is_excluded "$f" || TARGETS+=("$f")
    done
fi

# Build exclusion flags — -i excludes directories entirely
EXCL_FLAGS=()
for dir in "${EXCLUDE_DIRS[@]}"; do
    EXCL_FLAGS+=("-i$dir")
done

# ---------------------------------------------------------------------------
# Run cppcheck
# ---------------------------------------------------------------------------
CPPCHECK_OPTS=(
    --std=c11
    --platform=arm32-wchar_t2
    --enable=warning,style,performance,portability
    --inconclusive            # report uncertain findings (may have false positives)
    --inline-suppr            # allow // cppcheck-suppress in source
    --error-exitcode=1        # exit 1 if any error found
    --quiet                   # suppress "Checking file..." progress
    "$SUPPRESSIONS"
    "${INCLUDES[@]}"
    "${DEFINES[@]}"
    "${EXCL_FLAGS[@]}"
    "${EXTRA_OPTS[@]}"
)

if [[ $XML_MODE -eq 1 ]]; then
    CPPCHECK_OPTS+=(--xml --xml-version=2)
fi

echo "Running cppcheck on: ${TARGETS[*]}"
echo ""

cppcheck "${CPPCHECK_OPTS[@]}" "${TARGETS[@]}"
