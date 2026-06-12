#!/bin/bash
# Print current iteration status
# Usage: ./scripts/ai/status.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
STATUS_DIR="$REPO_ROOT/y1-agent-data/status"
MASTER_PLAN="$REPO_ROOT/ai-agents/iteration-plans/master-plan.yml"

echo "=========================================="
echo "  Rockbox Y1 - AI Pipeline Status"
echo "=========================================="
echo ""

# Determine current iteration
CURRENT_ITERATION=""
if [ -f "$STATUS_DIR/current-iteration.txt" ]; then
    CURRENT_ITERATION="$(cat "$STATUS_DIR/current-iteration.txt")"
fi

if [ -z "$CURRENT_ITERATION" ]; then
    echo "Current Iteration: (none active)"
else
    echo "Current Iteration: $CURRENT_ITERATION"
fi
echo ""

# List all iterations from master plan
echo "Iterations:"
if [ -f "$MASTER_PLAN" ]; then
    grep "^- iteration-" "$MASTER_PLAN" 2>/dev/null | while read -r line; do
        iter_file="$(echo "$line" | sed 's/.*- //')"
        iter_name="$(basename "$iter_file" .yml)"
        iter_path="$REPO_ROOT/ai-agents/iteration-plans/$iter_file"

        status="○ PENDING"
        if [ "$iter_name" == "$CURRENT_ITERATION" ]; then
            status="→ IN_PROGRESS"
        elif [ -f "$STATUS_DIR/${iter_name}-complete" ]; then
            status="✓ COMPLETE"
        fi

        # Try to get human-readable name from the YAML
        human_name=""
        if [ -f "$iter_path" ]; then
            human_name="$(grep "^name:" "$iter_path" | head -1 | sed 's/name: //' | tr -d '"')"
        fi

        printf "  %-30s %s\n" "$status" "$iter_name"
        if [ -n "$human_name" ]; then
            printf "      %s\n" "$human_name"
        fi
    done
else
    echo "  (master plan not found)"
fi

echo ""

# Show current task status if available
if [ -n "$CURRENT_ITERATION" ] && [ -f "$STATUS_DIR/${CURRENT_ITERATION}-tasks.txt" ]; then
    echo "Current Tasks:"
    cat "$STATUS_DIR/${CURRENT_ITERATION}-tasks.txt"
    echo ""
fi

# Show recent activity
echo "Recent Activity:"
if [ -d "$STATUS_DIR" ]; then
    ls -lt "$STATUS_DIR"/*.txt 2>/dev/null | head -5 | while read -r line; do
        echo "  $line"
    done || echo "  (no status files)"
else
    echo "  (no status directory)"
fi

echo ""
echo "=========================================="
