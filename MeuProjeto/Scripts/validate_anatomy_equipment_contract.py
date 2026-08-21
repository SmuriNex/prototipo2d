#!/usr/bin/env python3
"""Validate the manual anatomy/equipment gate for all active unit identities.

This script deliberately separates structural validity from human art approval.
A valid contract may contain REVIEW_REQUIRED and REJECTED records. It must never
turn either status into APPROVED based on image metadata or automated checks.
"""

from __future__ import annotations

import argparse
import json
from datetime import datetime, timezone
from itertools import product
from pathlib import Path
from typing import Any


SCRIPT_PATH = Path(__file__).resolve()
PROJECT_ROOT = SCRIPT_PATH.parents[1]
WORKSPACE_ROOT = PROJECT_ROOT.parent
DEFAULT_CONTRACT = PROJECT_ROOT / "Content/Data/Validation/anatomy_equipment_contract.json"
DEFAULT_OUTPUT = WORKSPACE_ROOT / "TestLogs/VisualAudit"

BASE_IDENTITIES = {
    "unit_pharaoh_base_soldier": "pharaoh",
    "unit_steam_base_soldier": "steam",
    "unit_round_table_base_soldier": "round_table",
    "unit_powerful_family_base_soldier": "powerful_family",
}
VALID_STATUSES = {"APPROVED", "REVIEW_REQUIRED", "REJECTED"}
VALID_ITEM_CATEGORIES = {"weapon", "shield", "tool", "focus"}


def _load_json(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as stream:
        return json.load(stream)


def _active_warriors() -> dict[str, dict[str, Any]]:
    warriors: dict[str, dict[str, Any]] = {}
    card_dir = PROJECT_ROOT / "Content/Data/Cards"
    for path in sorted(card_dir.glob("*_cards.json")):
        for card in _load_json(path).get("cards", []):
            if card.get("type") != "Warrior" or card.get("availability") != "Active":
                continue
            card_id = card.get("card_id")
            if not isinstance(card_id, str) or not card_id:
                raise ValueError(f"Active Warrior without card_id in {path}")
            if card_id in warriors:
                raise ValueError(f"Duplicate active Warrior card_id: {card_id}")
            warriors[card_id] = {
                "faction_id": card.get("faction_id"),
                "display_name": card.get("display_name", card_id),
                "source": path.relative_to(WORKSPACE_ROOT).as_posix(),
            }
    return warriors


def _parse_hand_item(value: Any) -> tuple[str, str] | None:
    if value == "empty":
        return ("empty", "empty")
    if not isinstance(value, str) or ":" not in value:
        return None
    category, item = value.split(":", 1)
    if category not in VALID_ITEM_CATEGORIES or not item:
        return None
    return category, item


def _equipment_count(
    left: str, right: str, two_handed_item: str | None
) -> tuple[int, int]:
    parsed = [_parse_hand_item(left), _parse_hand_item(right)]
    categories = [item[0] for item in parsed if item and item[0] != "empty"]
    if two_handed_item and left == right == two_handed_item:
        category = _parse_hand_item(two_handed_item)
        categories = [category[0]] if category and category[0] != "empty" else []
    return categories.count("weapon"), categories.count("shield")


def _approved_metadata_is_complete(record: dict[str, Any]) -> bool:
    return all(record.get(field) for field in ("reviewed_by", "reviewed_at", "review_evidence"))


def validate(contract_path: Path) -> dict[str, Any]:
    errors: list[str] = []
    warnings: list[str] = []
    contract = _load_json(contract_path)
    warriors = _active_warriors()

    if len(warriors) != 60:
        errors.append(f"Expected 60 active Warriors in card JSONs; found {len(warriors)}")

    identities = contract.get("identity_rules")
    if not isinstance(identities, list):
        identities = []
        errors.append("identity_rules must be a list")

    indexed: dict[str, dict[str, Any]] = {}
    for index, rule in enumerate(identities):
        if not isinstance(rule, dict):
            errors.append(f"identity_rules[{index}] is not an object")
            continue
        visual_id = rule.get("visual_id")
        if not isinstance(visual_id, str) or not visual_id:
            errors.append(f"identity_rules[{index}] has no valid visual_id")
            continue
        if visual_id in indexed:
            errors.append(f"Duplicate identity rule: {visual_id}")
            continue
        indexed[visual_id] = rule

    expected_ids = set(warriors) | set(BASE_IDENTITIES)
    missing_ids = sorted(expected_ids - set(indexed))
    extra_ids = sorted(set(indexed) - expected_ids)
    if missing_ids:
        errors.append("Missing identity rules: " + ", ".join(missing_ids))
    if extra_ids:
        errors.append("Unexpected identity rules: " + ", ".join(extra_ids))
    if len(indexed) != 64:
        errors.append(f"Expected 64 unique identity rules; found {len(indexed)}")

    identity_rows: list[dict[str, Any]] = []
    for visual_id, rule in sorted(indexed.items()):
        expected_faction = (
            BASE_IDENTITIES.get(visual_id)
            or warriors.get(visual_id, {}).get("faction_id")
        )
        faction_id = rule.get("faction_id")
        species = rule.get("species")
        status = rule.get("manual_review_status")
        left_allowed = rule.get("left_hand_allowed")
        right_allowed = rule.get("right_hand_allowed")
        two_handed = rule.get("two_handed_item")

        if faction_id != expected_faction:
            errors.append(
                f"{visual_id}: faction_id {faction_id!r} differs from {expected_faction!r}"
            )
        if rule.get("exactly_two_arms") is not True:
            errors.append(f"{visual_id}: exactly_two_arms must be true")
        if not isinstance(species, str) or not species:
            errors.append(f"{visual_id}: species is required")
        if faction_id == "pharaoh" and species != "human":
            errors.append(f"{visual_id}: Pharaoh followers must use species human")
        if faction_id == "powerful_family" and species != "anthropomorphic_rat":
            errors.append(
                f"{visual_id}: Powerful Family must use species anthropomorphic_rat"
            )
        if status not in VALID_STATUSES:
            errors.append(f"{visual_id}: invalid manual_review_status {status!r}")
        if status == "APPROVED" and not _approved_metadata_is_complete(rule):
            errors.append(
                f"{visual_id}: APPROVED requires reviewed_by, reviewed_at and review_evidence"
            )
        if status == "REJECTED" and not rule.get("rejection_reason"):
            errors.append(f"{visual_id}: REJECTED requires rejection_reason")

        for hand_name, values in (
            ("left_hand_allowed", left_allowed),
            ("right_hand_allowed", right_allowed),
        ):
            if not isinstance(values, list) or not values:
                errors.append(f"{visual_id}: {hand_name} must be a non-empty list")
                continue
            for value in values:
                if _parse_hand_item(value) is None:
                    errors.append(f"{visual_id}: invalid {hand_name} item {value!r}")

        if two_handed is not None:
            if _parse_hand_item(two_handed) is None or two_handed == "empty":
                errors.append(f"{visual_id}: invalid two_handed_item {two_handed!r}")
            if isinstance(left_allowed, list) and two_handed not in left_allowed:
                errors.append(f"{visual_id}: two_handed_item not allowed in left hand")
            if isinstance(right_allowed, list) and two_handed not in right_allowed:
                errors.append(f"{visual_id}: two_handed_item not allowed in right hand")

        max_weapons = rule.get("max_weapons")
        max_shields = rule.get("max_shields")
        if not isinstance(max_weapons, int) or max_weapons < 0:
            errors.append(f"{visual_id}: max_weapons must be a non-negative integer")
        if not isinstance(max_shields, int) or max_shields < 0:
            errors.append(f"{visual_id}: max_shields must be a non-negative integer")

        if isinstance(left_allowed, list) and isinstance(right_allowed, list):
            for left, right in product(left_allowed, right_allowed):
                if _parse_hand_item(left) is None or _parse_hand_item(right) is None:
                    continue
                if two_handed and ((left == two_handed) != (right == two_handed)):
                    errors.append(
                        f"{visual_id}: two-handed item {two_handed} cannot occupy only one hand"
                    )
                    continue
                weapons, shields = _equipment_count(left, right, two_handed)
                if isinstance(max_weapons, int) and weapons > max_weapons:
                    errors.append(
                        f"{visual_id}: loadout {left} + {right} exceeds max_weapons={max_weapons}"
                    )
                if isinstance(max_shields, int) and shields > max_shields:
                    errors.append(
                        f"{visual_id}: loadout {left} + {right} exceeds max_shields={max_shields}"
                    )

        identity_rows.append(
            {
                "visual_id": visual_id,
                "faction_id": faction_id,
                "species": species,
                "left_hand_allowed": left_allowed,
                "right_hand_allowed": right_allowed,
                "two_handed_item": two_handed,
                "max_weapons": max_weapons,
                "max_shields": max_shields,
                "manual_review_status": status,
            }
        )

    asset_rows: list[dict[str, Any]] = []
    rejected_batch_found = False
    sobek_v4_found = False
    for index, review in enumerate(contract.get("asset_reviews", [])):
        if not isinstance(review, dict):
            errors.append(f"asset_reviews[{index}] is not an object")
            continue
        status = review.get("status")
        if status not in VALID_STATUSES:
            errors.append(f"asset_reviews[{index}]: invalid status {status!r}")
        if status == "APPROVED" and not _approved_metadata_is_complete(review):
            errors.append(
                f"asset_reviews[{index}]: APPROVED requires reviewed_by, reviewed_at and review_evidence"
            )
        if status == "REJECTED":
            if review.get("runtime_allowed") is not False:
                errors.append(f"asset_reviews[{index}]: REJECTED asset must set runtime_allowed=false")
            if not review.get("reason"):
                errors.append(f"asset_reviews[{index}]: REJECTED asset requires reason")

        matched: list[Path] = []
        if review.get("path_glob"):
            pattern = review["path_glob"]
            matched = sorted(WORKSPACE_ROOT.glob(pattern))
            if pattern == "Docs/ArtReferences/Part2/Pharaoh/Pharaoh_Animation_Batch_A*":
                rejected_batch_found = status == "REJECTED" and review.get("runtime_allowed") is False
        elif review.get("path"):
            candidate = WORKSPACE_ROOT / review["path"]
            matched = [candidate] if candidate.exists() else []
            if review["path"].endswith(
                "pharaoh_sobek_scale_AnimationRow_StyleLocked_RGBA_Candidate_V4.png"
            ):
                sobek_v4_found = (
                    status == "REVIEW_REQUIRED"
                    and review.get("runtime_allowed") is False
                )
        else:
            errors.append(f"asset_reviews[{index}]: path or path_glob is required")

        if not matched:
            errors.append(f"asset_reviews[{index}]: no files matched the declared path")
        asset_rows.append(
            {
                "path": review.get("path"),
                "path_glob": review.get("path_glob"),
                "status": status,
                "runtime_allowed": review.get("runtime_allowed"),
                "reason": review.get("reason"),
                "matched_files": [path.relative_to(WORKSPACE_ROOT).as_posix() for path in matched],
            }
        )

    if not rejected_batch_found:
        errors.append("Rejected Pharaoh Animation Batch A gate is missing or permissive")
    if not sobek_v4_found:
        errors.append("Sobek V4 must remain REVIEW_REQUIRED with runtime_allowed=false")

    status_counts = {status: 0 for status in sorted(VALID_STATUSES)}
    for row in identity_rows:
        if row["manual_review_status"] in status_counts:
            status_counts[row["manual_review_status"]] += 1

    if status_counts["APPROVED"] == 0:
        warnings.append(
            "No identity is manually approved yet; structural PASS does not authorize runtime promotion."
        )

    return {
        "schema_version": 1,
        "generated_at_utc": datetime.now(timezone.utc).isoformat(),
        "contract": contract_path.relative_to(WORKSPACE_ROOT).as_posix(),
        "result": "FAIL" if errors else "PASS_WITH_PENDING_MANUAL_REVIEW",
        "structural_pass": not errors,
        "runtime_promotion_authorized": False,
        "active_warriors_found": len(warriors),
        "base_soldiers_found": len(BASE_IDENTITIES),
        "identity_rules_found": len(indexed),
        "manual_status_counts": status_counts,
        "errors": errors,
        "warnings": warnings,
        "identities": identity_rows,
        "asset_reviews": asset_rows,
    }


def _write_reports(result: dict[str, Any], output_dir: Path) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    json_path = output_dir / "AnatomyEquipmentContractValidation.json"
    md_path = output_dir / "AnatomyEquipmentContractValidation.md"
    json_path.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    lines = [
        "# Anatomy and equipment contract validation",
        "",
        f"- Result: **{result['result']}**",
        f"- Structural pass: **{str(result['structural_pass']).lower()}**",
        "- Runtime promotion authorized: **false** (human review remains mandatory)",
        f"- Coverage: {result['active_warriors_found']} active Warriors + "
        f"{result['base_soldiers_found']} base soldiers = {result['identity_rules_found']} rules",
        "- Manual status counts: "
        + ", ".join(f"{key}={value}" for key, value in result["manual_status_counts"].items()),
        "",
    ]
    if result["errors"]:
        lines.extend(["## Errors", ""] + [f"- {item}" for item in result["errors"]] + [""])
    if result["warnings"]:
        lines.extend(["## Warnings", ""] + [f"- {item}" for item in result["warnings"]] + [""])

    lines.extend(
        [
            "## Identities",
            "",
            "| Visual ID | Faction | Species | Left hand allowed | Right hand allowed | Max weapons | Max shields | Manual status |",
            "|---|---|---|---|---|---:|---:|---|",
        ]
    )
    for row in result["identities"]:
        lines.append(
            "| {visual_id} | {faction_id} | {species} | {left} | {right} | {max_weapons} | {max_shields} | {manual_review_status} |".format(
                **row,
                left="<br>".join(row["left_hand_allowed"] or []),
                right="<br>".join(row["right_hand_allowed"] or []),
            )
        )

    lines.extend(["", "## Candidate asset gates", ""])
    for asset in result["asset_reviews"]:
        declared = asset.get("path") or asset.get("path_glob")
        lines.append(
            f"- `{declared}` — **{asset['status']}**, runtime_allowed={str(asset['runtime_allowed']).lower()}, "
            f"matched={len(asset['matched_files'])}."
        )
        if asset.get("reason"):
            lines.append(f"  Reason: {asset['reason']}")
        for matched in asset["matched_files"]:
            lines.append(f"  - `{matched}`")
    lines.append("")
    md_path.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--contract", type=Path, default=DEFAULT_CONTRACT)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    contract_path = args.contract.resolve()
    output_dir = args.output.resolve()
    result = validate(contract_path)
    _write_reports(result, output_dir)
    print(
        "[Visual-P2] ANATOMY_EQUIPMENT_CONTRACT_{} identities={} pending={} rejected_assets={}".format(
            "SUCCESS" if result["structural_pass"] else "FAILED",
            result["identity_rules_found"],
            result["manual_status_counts"]["REVIEW_REQUIRED"],
            sum(1 for item in result["asset_reviews"] if item["status"] == "REJECTED"),
        )
    )
    for error in result["errors"]:
        print(f"[Visual-P2] ERROR {error}")
    return 0 if result["structural_pass"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
