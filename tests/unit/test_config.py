#!/usr/bin/env python3
"""Simple unit test that parses ai-agents/iteration-plans/master-plan.yml."""

import os
import pytest
import yaml


MASTER_PLAN_PATH = os.path.join(
    os.path.dirname(__file__), "..", "..",
    "ai-agents", "iteration-plans", "master-plan.yml"
)


def test_master_plan_file_exists():
    """Verify the master plan YAML file exists."""
    assert os.path.exists(MASTER_PLAN_PATH), (
        f"master-plan.yml not found at {MASTER_PLAN_PATH}"
    )
    print(f"master-plan.yml found at {MASTER_PLAN_PATH}")


def test_master_plan_is_valid_yaml():
    """Parse the master plan and verify it is valid YAML."""
    if not os.path.exists(MASTER_PLAN_PATH):
        pytest.skip("master-plan.yml does not exist")

    with open(MASTER_PLAN_PATH, "r", encoding="utf-8") as f:
        data = yaml.safe_load(f)

    assert data is not None, "master-plan.yml parsed to None"
    assert isinstance(data, dict), "master-plan.yml root should be a dict"
    print("master-plan.yml is valid YAML")


def test_master_plan_has_iterations():
    """Check that the master plan contains an iterations list."""
    if not os.path.exists(MASTER_PLAN_PATH):
        pytest.skip("master-plan.yml does not exist")

    with open(MASTER_PLAN_PATH, "r", encoding="utf-8") as f:
        data = yaml.safe_load(f)

    assert "iterations" in data, "master-plan.yml missing 'iterations' key"
    iterations = data["iterations"]
    assert isinstance(iterations, list), "'iterations' should be a list"
    assert len(iterations) > 0, "'iterations' list is empty"
    print(f"Found {len(iterations)} iterations in master plan")


def test_master_plan_has_triggers():
    """Check that the master plan contains triggers configuration."""
    if not os.path.exists(MASTER_PLAN_PATH):
        pytest.skip("master-plan.yml does not exist")

    with open(MASTER_PLAN_PATH, "r", encoding="utf-8") as f:
        data = yaml.safe_load(f)

    assert "triggers" in data, "master-plan.yml missing 'triggers' key"
    triggers = data["triggers"]
    assert isinstance(triggers, dict), "'triggers' should be a dict"
    print(f"Triggers config: {triggers}")


if __name__ == "__main__":
    pytest.main([__file__, "-v"])
