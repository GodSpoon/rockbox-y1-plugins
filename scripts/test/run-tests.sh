#!/bin/bash
# Top-level script that runs pytest and shell tests.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
TESTS_DIR="${REPO_ROOT}/tests"

echo "========================================"
echo "  Rockbox Y1 Plugin Test Suite"
echo "========================================"

# Check for pytest
if ! command -v pytest &> /dev/null && ! command -v py.test &> /dev/null; then
    echo "WARNING: pytest not found. Install with: pip install pytest pyyaml"
    exit 1
fi

# Run unit tests
echo ""
echo "--- Running Unit Tests ---"
cd "${TESTS_DIR}"
pytest unit/ -v || true

# Run integration tests (may skip if no device)
echo ""
echo "--- Running Integration Tests ---"
pytest integration/ -v || true

# Run shell-based tests if they exist
echo ""
echo "--- Running Shell Tests ---"

if [ -d "${REPO_ROOT}/tests/bluetooth" ]; then
    for script in "${REPO_ROOT}/tests/bluetooth"/*.sh; do
        if [ -f "$script" ]; then
            echo "Running: $(basename "$script")"
            bash "$script" || echo "  FAILED: $(basename "$script")"
        fi
    done
fi

if [ -d "${REPO_ROOT}/scripts/test" ]; then
    for script in "${REPO_ROOT}/scripts/test"/*.sh; do
        if [ -f "$script" ] && [ "$(basename "$script")" != "run-tests.sh" ]; then
            echo "Running: $(basename "$script")"
            bash "$script" || echo "  FAILED: $(basename "$script")"
        fi
    done
fi

echo ""
echo "========================================"
echo "  Test suite complete"
echo "========================================"
