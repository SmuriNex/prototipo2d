"""Auditoria determinística do contrato visual das unidades 2D.

O script é estritamente de leitura para arte/código: ele monta uma fotografia
auditável do catálogo que o Unreal realmente inicializa.  A saída canônica da
refeita da Parte 2 fica em ``TestLogs/VisualAudit/Part2_Rework`` e cobre as 60
cartas Guerreiro e os quatro soldados de base.

Pixels provam fonte, recorte, bounds, duplicidade e fiação. Eles não provam
anatomia, equipamento ou direção de arte; esses campos permanecem
``REVIEW_REQUIRED`` até a inspeção humana de cada frame no Unreal.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
from collections import Counter, defaultdict, deque
from pathlib import Path
from typing import Any

from PIL import Image, ImageDraw, ImageFont, ImageOps

from paper2d_unit_manifest import ATLAS_COLUMNS, CELL_SIZE, UNIT_ATLASES


PROJECT = Path(__file__).resolve().parents[1]
REPOSITORY = PROJECT.parent
UNIT_ROOT = PROJECT / "Content" / "Art" / "Units"
CARD_ROOT = PROJECT / "Content" / "Data" / "Cards"
RUNTIME_CATALOG = PROJECT / "Source" / "MeuProjeto" / "Visual" / "NSVisualCatalogSubsystem.cpp"
PART2_REWORK_REPORT_ROOT = REPOSITORY / "TestLogs" / "VisualAudit" / "Part2_Rework"
REJECTED_BATCH_GLOB = "Pharaoh_Animation_Batch_A*"
REJECTED_BATCH_ROOT = REPOSITORY / "Docs" / "ArtReferences" / "Part2" / "Pharaoh"

THEMES = ("Pharaoh", "Steam", "RoundTable", "PowerfulFamily")
THEME_TITLES = {
    "Pharaoh": "Terras do Farao",
    "Steam": "Era do Vapor",
    "RoundTable": "Tavola Redonda",
    "PowerfulFamily": "Poderosa Familia",
}
DECK_TO_THEME = {
    "LandsOfPharaoh": "Pharaoh",
    "SteamAge": "Steam",
    "RoundTable": "RoundTable",
    "PowerfulFamily": "PowerfulFamily",
}
BASE_IDENTITIES = (
    {
        "visual_id": "unit_base_soldier_pharaoh",
        "runtime_spawn_id": "unit_pharaoh_base_soldier",
        "theme": "Pharaoh",
        "display_name": "Soldado da Base - Terras do Farao",
    },
    {
        "visual_id": "unit_base_soldier_steam",
        "runtime_spawn_id": "unit_steam_base_soldier",
        "theme": "Steam",
        "display_name": "Soldado da Base - Era do Vapor",
    },
    {
        "visual_id": "unit_round_table_base_soldier",
        "runtime_spawn_id": "unit_round_table_base_soldier",
        "theme": "RoundTable",
        "display_name": "Soldado da Base - Tavola Redonda",
    },
    {
        "visual_id": "unit_powerful_family_base_soldier",
        "runtime_spawn_id": "unit_powerful_family_base_soldier",
        "theme": "PowerfulFamily",
        "display_name": "Soldado da Base - Poderosa Familia",
    },
)
BOARD_COMPONENT_PIVOT = [0.50, 0.78]
BOARD_SPRITE_PIVOT = [0.50, 0.72]
BOARD_WIDGET_SIZE = [160, 190]
BOARD_CHARACTER_SIZE = [150, 150]
# Raw alpha height is the occupied Idle_0 bounding-box height divided by its
# source-frame height.  Effective height is raw height multiplied by the
# runtime presentation scale.  The target range records the intended compact
# roster silhouette; the hard range only flags an obvious visual mismatch so a
# deliberate giant, tank or infiltrator is not mislabeled as an error.
EFFECTIVE_HEIGHT_BANDS = {
    "Pharaoh": {"target": (0.74, 0.85), "hard": (0.64, 0.92)},
    "Steam": {"target": (0.74, 0.86), "hard": (0.64, 0.92)},
    "RoundTable": {"target": (0.74, 0.85), "hard": (0.64, 0.92)},
    "PowerfulFamily": {"target": (0.64, 0.85), "hard": (0.58, 0.92)},
}
CLASSIFICATION_VALUES = (
    "OK",
    "DUPLICATED",
    "ALIASED",
    "WRONG_IDENTITY",
    "WEAK_IDENTITY",
    "WEAK_STYLE",
    "BAD_CROP",
    "BAD_PIVOT",
    "BAD_SCALE",
    "MISSING_ASSET",
)


def _font(size: int, bold: bool = False):
    candidates = [
        Path("C:/Windows/Fonts/seguisb.ttf" if bold else "C:/Windows/Fonts/segoeui.ttf"),
        Path("C:/Windows/Fonts/arialbd.ttf" if bold else "C:/Windows/Fonts/arial.ttf"),
    ]
    for candidate in candidates:
        if candidate.exists():
            return ImageFont.truetype(str(candidate), size)
    return ImageFont.load_default()


def _json(path: Path) -> dict[str, Any]:
    return json.loads(path.read_text(encoding="utf-8-sig"))


def _card_catalog() -> tuple[list[dict[str, Any]], dict[str, dict[str, Any]]]:
    cards: list[dict[str, Any]] = []
    by_visual: dict[str, dict[str, Any]] = {}
    for path in sorted(CARD_ROOT.glob("*_cards.json")):
        for raw in _json(path).get("cards", []):
            if raw.get("availability") != "Active" or raw.get("type") != "Warrior":
                continue
            card = dict(raw)
            card["data_source"] = str(path.relative_to(PROJECT)).replace("\\", "/")
            card["theme"] = DECK_TO_THEME.get(str(raw.get("deck")), "Unknown")
            cards.append(card)
            visual_id = str(card.get("visual_id", ""))
            if visual_id:
                by_visual[visual_id] = card
    return cards, by_visual


def _sha(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _frame_sha(frame: Image.Image) -> str:
    digest = hashlib.sha256()
    digest.update(f"{frame.mode}:{frame.width}x{frame.height}:".encode("ascii"))
    digest.update(frame.tobytes())
    return digest.hexdigest()


def _alpha_metrics(frame: Image.Image) -> dict[str, Any]:
    alpha = frame.getchannel("A")
    width, height = frame.size
    pixels = alpha.load()
    occupied = [(x, y) for y in range(height) for x in range(width) if pixels[x, y] >= 16]
    if not occupied:
        return {
            "alpha_pixels": 0,
            "bbox": None,
            "bbox_normalized": None,
            "padding_pixels": None,
            "bbox_width_ratio": 0.0,
            "bbox_height_ratio": 0.0,
            "centroid": [0.0, 0.0],
            "components": [],
            "silhouette": [0.0] * 64,
            "histogram": [0.0] * 48,
        }

    min_x = min(x for x, _ in occupied)
    min_y = min(y for _, y in occupied)
    max_x = max(x for x, _ in occupied)
    max_y = max(y for _, y in occupied)
    bbox_width = max_x - min_x + 1
    bbox_height = max_y - min_y + 1
    padding = [min_x, min_y, width - 1 - max_x, height - 1 - max_y]

    visited = bytearray(width * height)
    components = []
    for start_x, start_y in occupied:
        start = start_y * width + start_x
        if visited[start]:
            continue
        visited[start] = 1
        queue = deque([(start_x, start_y)])
        area = 0
        while queue:
            x, y = queue.popleft()
            area += 1
            for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if 0 <= nx < width and 0 <= ny < height:
                    index = ny * width + nx
                    if not visited[index] and pixels[nx, ny] >= 16:
                        visited[index] = 1
                        queue.append((nx, ny))
        if area >= 4:
            components.append(area)

    silhouette = []
    for grid_y in range(8):
        for grid_x in range(8):
            left, top = grid_x * width // 8, grid_y * height // 8
            right, bottom = (grid_x + 1) * width // 8, (grid_y + 1) * height // 8
            pixels_in_cell = max(1, (right - left) * (bottom - top))
            count = sum(
                1
                for y in range(top, bottom)
                for x in range(left, right)
                if pixels[x, y] >= 16
            )
            silhouette.append(count / pixels_in_cell)

    histogram = [0] * 48
    rgba = frame.load()
    for x, y in occupied:
        red, green, blue, _ = rgba[x, y]
        histogram[red // 16] += 1
        histogram[16 + green // 16] += 1
        histogram[32 + blue // 16] += 1
    total = max(1, len(occupied) * 3)
    return {
        "alpha_pixels": len(occupied),
        "bbox": [min_x, min_y, max_x, max_y],
        "bbox_normalized": [
            round(min_x / width, 6),
            round(min_y / height, 6),
            round((max_x + 1) / width, 6),
            round((max_y + 1) / height, 6),
        ],
        "padding_pixels": padding,
        "bbox_width_ratio": round(bbox_width / width, 6),
        "bbox_height_ratio": round(bbox_height / height, 6),
        "centroid": [
            sum(x for x, _ in occupied) / len(occupied) / width,
            sum(y for _, y in occupied) / len(occupied) / height,
        ],
        "components": sorted(components, reverse=True),
        "silhouette": silhouette,
        "histogram": [value / total for value in histogram],
    }


def _cosine(left: list[float], right: list[float]) -> float:
    dot = sum(a * b for a, b in zip(left, right))
    magnitude = math.sqrt(sum(a * a for a in left) * sum(b * b for b in right))
    return dot / magnitude if magnitude else 0.0


def _compare_frames(first: dict[str, Any], second: dict[str, Any]) -> dict[str, float]:
    low = min(first["alpha_pixels"], second["alpha_pixels"])
    high = max(first["alpha_pixels"], second["alpha_pixels"])
    return {
        "alpha_area_ratio": low / high if high else 0.0,
        "centroid_delta": math.dist(first["centroid"], second["centroid"]),
        "silhouette_similarity": _cosine(first["silhouette"], second["silhouette"]),
        "histogram_similarity": _cosine(first["histogram"], second["histogram"]),
    }


def _warnings(metrics: list[dict[str, Any]]) -> list[str]:
    warnings: list[str] = []
    comparisons = (
        ("Idle0<->Idle1", metrics[0], metrics[1]),
        ("Walk0<->Walk1", metrics[2], metrics[3]),
        ("Idle<->Walk", metrics[0], metrics[2]),
    )
    for label, first, second in comparisons:
        comparison = _compare_frames(first, second)
        if comparison["alpha_area_ratio"] < 0.65:
            warnings.append(f"{label}:area={comparison['alpha_area_ratio']:.2f}")
        if label != "Idle<->Walk" and comparison["alpha_area_ratio"] < 0.80:
            warnings.append(f"{label}:continuidade-equipamento={comparison['alpha_area_ratio']:.2f}")
        if comparison["histogram_similarity"] < 0.72:
            warnings.append(f"{label}:cor={comparison['histogram_similarity']:.2f}")
        if comparison["silhouette_similarity"] < 0.46:
            warnings.append(f"{label}:silhueta={comparison['silhouette_similarity']:.2f}")
        if comparison["centroid_delta"] > 0.24:
            warnings.append(f"{label}:centro={comparison['centroid_delta']:.2f}")
    return sorted(set(warnings))


def _fit(frame: Image.Image, size: tuple[int, int] = (132, 132), mirror: bool = False) -> Image.Image:
    source = ImageOps.mirror(frame) if mirror else frame
    canvas = Image.new("RGBA", size, (15, 22, 29, 255))
    preview = source.copy()
    preview.thumbnail((size[0] - 8, size[1] - 8), Image.Resampling.LANCZOS)
    canvas.alpha_composite(preview, ((size[0] - preview.width) // 2, size[1] - preview.height - 4))
    return canvas


def _title(theme: str) -> str:
    return THEME_TITLES.get(theme, theme)


def _draw_unit_sheet(theme: str, entries: list[dict[str, Any]], output: Path, phase: str) -> None:
    width, row_height = 1900, 164
    image = Image.new("RGBA", (width, 86 + len(entries) * row_height), (18, 25, 33, 255))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width, 86), fill=(31, 43, 55, 255))
    draw.text((24, 14), f"{_title(theme)} - unidades - {phase}", font=_font(26, True), fill=(244, 210, 112, 255))
    draw.text((24, 51), "Retrato | Idle 0 | Idle 1 | Walk 0 | Walk 1 | Espelhado | widget | metadados", font=_font(15), fill=(205, 218, 229, 255))
    labels = ("Retrato", "Idle 0", "Idle 1", "Walk 0", "Walk 1", "Mirror", "Widget")
    for row, entry in enumerate(entries):
        top = 86 + row * row_height
        fill = (22, 31, 40, 255) if row % 2 == 0 else (27, 37, 47, 255)
        draw.rectangle((0, top, width, top + row_height), fill=fill)
        frames = entry["frames"]
        previews = [frames[0], frames[0], frames[1], frames[2], frames[3], frames[0], frames[0]]
        for column, frame in enumerate(previews):
            x = 12 + column * 150
            image.alpha_composite(_fit(frame, mirror=column == 5), (x, top + 23))
            draw.text((x + 4, top + 4), labels[column], font=_font(11, True), fill=(147, 191, 224, 255))
        meta_x = 1076
        draw.text((meta_x, top + 8), entry["display_name"], font=_font(18, True), fill=(244, 229, 191, 255))
        lines = (
            f"CardId: {entry['card_id']}   VisualId: {entry['visual_id']}",
            f"Textura: {entry['source_name']}   SHA256: {entry['sha256'][:16] if entry['sha256'] else 'MISSING'}...",
            f"Atlas: {entry['atlas_key']}   SourceRect: {entry['source_rects']}",
            "Runtime: UTexture2D -> FNSVisualRegion -> UNSUnitVisualWidget",
            f"Area I0/I1/W0/W1: {' / '.join(str(metric['alpha_pixels']) for metric in entry['metrics'])}",
            f"Alertas: {', '.join(entry['warnings']) if entry['warnings'] else 'nenhum'}",
        )
        for index, line in enumerate(lines):
            color = (255, 154, 112, 255) if index == 5 and entry["warnings"] else (188, 204, 216, 255)
            draw.text((meta_x, top + 37 + index * 19), line, font=_font(12), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.convert("RGB").save(output, quality=94)


def _parse_name_arrays(text: str) -> dict[str, list[str]]:
    arrays: dict[str, list[str]] = {}
    pattern = re.compile(r"const\s+FName\s+(\w+)\[\]\s*=\s*\{(.*?)\};", re.DOTALL)
    for name, body in pattern.findall(text):
        arrays[name] = re.findall(r'TEXT\("([^"]+)"\)', body)
    return arrays


def _parse_presentation_calibrations(text: str) -> tuple[dict[str, dict[str, Any]], list[str]]:
    """Read the explicit Board/Card transform table from the runtime catalog.

    This is intentionally tied to ``VisualScaleCalibrations`` rather than a
    texture filename or source-sheet family.  A source can change while its
    profile remains correct, and conversely a correct filename cannot prove a
    sensible rendered scale.
    """

    table = re.search(
        r"VisualScaleCalibrations\[\]\s*=\s*\{(?P<body>.*?)\n\s*\};",
        text,
        re.DOTALL,
    )
    if not table:
        return {}, ["VisualScaleCalibrations: table_missing"]

    number = r"[-+]?(?:\d+(?:\.\d*)?|\.\d+)f?"
    record = re.compile(
        rf'\{{\s*TEXT\("(?P<visual_id>[^"]+)"\)\s*,\s*'
        rf'FVector2D\((?P<board_x>{number})\s*,\s*(?P<board_y>{number})\)\s*,\s*'
        rf'FVector2D\((?P<pivot_x>{number})\s*,\s*(?P<pivot_y>{number})\)\s*,\s*'
        rf'FVector2D\((?P<portrait_x>{number})\s*,\s*(?P<portrait_y>{number})\)\s*\}}'
    )

    def number_value(value: str) -> float:
        return float(value.removesuffix("f"))

    profiles: dict[str, dict[str, Any]] = {}
    for match in record.finditer(table.group("body")):
        groups = match.groupdict()
        visual_id = groups["visual_id"]
        if visual_id in profiles:
            return profiles, [f"VisualScaleCalibrations: duplicate={visual_id}"]
        profiles[visual_id] = {
            "board_scale": [number_value(groups["board_x"]), number_value(groups["board_y"])],
            "board_pivot": [number_value(groups["pivot_x"]), number_value(groups["pivot_y"])],
            "portrait_scale": [number_value(groups["portrait_x"]), number_value(groups["portrait_y"])],
            "profile_source": "explicit_runtime_calibration",
        }
    if not profiles:
        return profiles, ["VisualScaleCalibrations: records_missing"]
    return profiles, []


def _parse_runtime_catalog_legacy() -> dict[str, Any]:
    text = RUNTIME_CATALOG.read_text(encoding="utf-8-sig")
    arrays = _parse_name_arrays(text)
    aliases: dict[str, str] = {}
    alias_groups = (
        ("PharaohV2", "PharaohApproved"),
        ("SteamV2", "SteamApproved"),
        ("RoundTableV2", "RoundTableApproved"),
    )
    parse_errors: list[str] = []
    for source_name, target_name in alias_groups:
        source = arrays.get(source_name, [])
        target = arrays.get(target_name, [])
        if len(source) != 15 or len(target) != 15 or len(source) != len(target):
            parse_errors.append(f"{source_name}/{target_name}: esperado 15/15, encontrado {len(source)}/{len(target)}")
            continue
        aliases.update(zip(source, target))

    texture_sources: dict[str, str] = {}
    texture_pattern = re.compile(r"(\w+)\s*=\s*LoadTexture\(TEXT\(\"([^\"]+)\"\)", re.MULTILINE)
    for variable, source in texture_pattern.findall(text):
        texture_sources[variable] = source

    static_regions: dict[str, dict[str, Any]] = {}
    add_unit_pattern = re.compile(r"AddUnit\(TEXT\(\"([^\"]+)\"\),\s*(\w+),\s*(\d+),\s*(\d+),", re.MULTILINE)
    for visual_id, variable, column, row in add_unit_pattern.findall(text):
        source = texture_sources.get(variable, variable)
        static_regions[visual_id] = {
            "kind": "legacy_static_atlas",
            "source_path": f"Content/{source}",
            "texture_variable": variable,
            "column": int(column),
            "row": int(row),
            "columns": 3,
            "rows": 2,
            "signature": f"static:{source}:{column}:{row}:3x2",
        }
    literal_aliases = []
    literal_alias_pattern = re.compile(
        r'RegisterVisualAlias\(TEXT\("([^"]+)"\),\s*'
        r'TEXT\("([^"]+)"\),\s*ENSVisualIdentityMode::(\w+),\s*(true|false)\)',
        re.MULTILINE,
    )
    for alias, canonical, mode, shared in literal_alias_pattern.findall(text):
        literal_aliases.append(
            {
                "alias_id": alias,
                "canonical_id": canonical,
                "identity_mode": mode,
                "shared_appearance_allowed": shared == "true",
            }
        )

    inspection_source = (
        PROJECT / "Source" / "MeuProjeto" / "UI" / "NSEntityInspectionPanel.cpp"
    ).read_text(encoding="utf-8-sig")
    board_component_source = (
        PROJECT / "Source" / "MeuProjeto" / "Visual" / "NSBoardUnitVisualComponent.cpp"
    ).read_text(encoding="utf-8-sig")
    consumer_wiring = {
        "card_uses_portrait_catalog": bool(
            re.search(
                r"GetCardVisual\(.*?GetPortraitVisual\(",
                text,
                re.DOTALL,
            )
        ),
        "inspection_uses_portrait_catalog": "GetPortraitVisual(" in inspection_source,
        "board_uses_animation_catalog": "GetUnitAnimation(" in board_component_source,
        # O bootstrap precisa iniciar pela mesma regiao de retrato/Idle_0 da
        # carta antes de a animacao normal assumir. A inferencia e textual
        # porque este auditor e read-only e nao instancia um mundo Unreal.
        "board_bootstrap_uses_portrait_catalog": "GetPortraitVisual(" in board_component_source,
    }
    return {
        "aliases": aliases,
        "arrays": arrays,
        "static_regions": static_regions,
        "literal_aliases": literal_aliases,
        "consumer_wiring": consumer_wiring,
        "parse_errors": parse_errors,
        "catalog_sha256": _sha(RUNTIME_CATALOG),
        "catalog_path": str(RUNTIME_CATALOG.relative_to(REPOSITORY)).replace("\\", "/"),
    }


def _text_literal(expression: str) -> str | None:
    match = re.fullmatch(r'\s*TEXT\("([^\"]+)"\)\s*', expression)
    return match.group(1) if match else None


def _array_expression_values(expression: str, arrays: dict[str, list[str]]) -> list[str] | None:
    literal = _text_literal(expression)
    if literal is not None:
        return [literal]
    match = re.fullmatch(r"\s*(\w+)\s*\[\s*Index\s*\]\s*", expression)
    return arrays.get(match.group(1)) if match else None


def _parse_runtime_catalog() -> dict[str, Any]:
    """Read the effective C++ visual contract instead of legacy array names.

    The former parser knew only the historical ``*V2`` arrays.  That produced a
    false parser failure as soon as Pharaoh's approved 4x1 rows were promoted.
    This parser follows real ``AddAnimatedUnit`` and ``RegisterVisualAlias``
    calls, preserving the catalog's rule that a dedicated asset wins over an
    alias request.
    """

    text = RUNTIME_CATALOG.read_text(encoding="utf-8-sig")
    arrays = _parse_name_arrays(text)
    parse_errors: list[str] = []
    presentation_profiles, profile_parse_errors = _parse_presentation_calibrations(text)
    parse_errors.extend(profile_parse_errors)

    texture_sources: dict[str, str] = {}
    for variable, source in re.findall(
        r"(\w+)\s*=\s*LoadTexture\(TEXT\(\"([^\"]+)\"\)", text, re.MULTILINE
    ):
        texture_sources[variable] = source

    animation_atlases: dict[str, dict[str, Any]] = {}
    for variable, arguments in re.findall(
        r"(\w+)\s*=\s*LoadAnimationAtlas\((.*?)\);", text, re.DOTALL
    ):
        # The Pharaoh Part 2 loop takes its source from Candidate.ContentPath;
        # individual candidate records below describe those rows precisely.
        if "Candidate.ContentPath" in arguments:
            continue
        strings = re.findall(r'TEXT\("([^\"]+)"\)', arguments)
        sources = [value for value in strings if value.startswith("Art/")]
        dimensions = re.search(r",\s*(\d+)\s*,\s*(\d+)\s*$", arguments.strip())
        if not sources or not dimensions:
            parse_errors.append(f"LoadAnimationAtlas:{variable}: source_or_grid_missing")
            continue
        animation_atlases[variable] = {
            "texture_variable": variable,
            "asset_object_paths": [value for value in strings if value.startswith("/Game/")],
            # Conditional legacy branches list their default source last.
            "source_path": sources[-1],
            "debug_name": strings[-1] if strings else variable,
            "columns": int(dimensions.group(1)),
            "rows": int(dimensions.group(2)),
        }

    static_regions: dict[str, dict[str, Any]] = {}
    for visual_id, variable, column, row in re.findall(
        r"AddUnit\(TEXT\(\"([^\"]+)\"\),\s*(\w+),\s*(\d+),\s*(\d+),", text, re.MULTILINE
    ):
        source = texture_sources.get(variable, variable)
        static_regions[visual_id] = {
            "kind": "legacy_static_atlas",
            "source_path": f"Content/{source}",
            "texture_variable": variable,
            "column": int(column),
            "row": int(row),
            "columns": 3,
            "rows": 2,
            "signature": f"static:{source}:{column}:{row}:3x2",
        }

    direct_visuals: set[str] = set()
    direct_source_specs: dict[str, dict[str, Any]] = {}
    for visual_id, variable, row in re.findall(
        r'AddAnimatedUnit\(\s*TEXT\("([^\"]+)"\)\s*,\s*(\w+)\s*,\s*(\d+)\s*,',
        text,
        re.MULTILINE,
    ):
        direct_visuals.add(visual_id)
        direct_source_specs[visual_id] = {
            "atlas_variable": variable,
            "row": int(row),
            "kind": "runtime_animation_atlas",
        }

    # Each indexed AddAnimatedUnit is inside a simple initializer loop in the
    # catalog.  Extracting the row offset makes the result independent of a
    # hand-maintained list of faction IDs.
    for body in re.findall(r"for\s*\([^{}]*?\bIndex\b[^{}]*?\)\s*\{(.*?)\}", text, re.DOTALL):
        call = re.search(
            r"AddAnimatedUnit\(\s*(\w+)\s*\[\s*Index\s*\]\s*,\s*(\w+)\s*,\s*Index(?:\s*\+\s*(\d+))?\s*,",
            body,
            re.DOTALL,
        )
        if not call:
            continue
        ids_name, variable, offset = call.groups()
        ids = arrays.get(ids_name)
        if ids is None:
            parse_errors.append(f"AddAnimatedUnit:{ids_name}: array_missing")
            continue
        for index, visual_id in enumerate(ids):
            direct_visuals.add(visual_id)
            direct_source_specs[visual_id] = {
                "atlas_variable": variable,
                "row": index + int(offset or 0),
                "kind": "runtime_animation_atlas",
            }

    # Approved Part 2 source rows are standalone 4x1 PNGs. They must not be
    # confused with any consolidated/rejected source sheet from the old flow.
    part2_candidates: list[dict[str, Any]] = []
    candidate_pattern = re.compile(
        r'\{\s*TEXT\("(?P<visual_id>(?:pharaoh|steam|round_table)_[^\"]+)"\)\s*,\s*'
        r'TEXT\("(?P<source_path>Art/Units/(?P<theme>Pharaoh|Steam|RoundTable)/Part2(?:_Rework)?/[^\"]+\.png)"\)\s*,\s*'
        r'TEXT\("(?P<texture_name>[^\"]+)"\)',
        re.DOTALL,
    )
    for match in candidate_pattern.finditer(text):
        candidate = match.groupdict()
        candidate.update({"columns": 4, "rows": 1, "row": 0, "kind": "part2_individual_row"})
        part2_candidates.append(candidate)
        direct_visuals.add(candidate["visual_id"])
        direct_source_specs[candidate["visual_id"]] = dict(candidate)

    aliases: dict[str, str] = {}
    alias_records: list[dict[str, Any]] = []
    alias_pattern = re.compile(
        r"RegisterVisualAlias\(\s*(?P<alias>[^,]+?)\s*,\s*(?P<canonical>[^,]+?)\s*,\s*"
        r"ENSVisualIdentityMode::(?P<mode>\w+)\s*,\s*(?P<shared>true|false)\s*\)",
        re.DOTALL,
    )
    for match in alias_pattern.finditer(text):
        alias_values = _array_expression_values(match.group("alias"), arrays)
        canonical_values = _array_expression_values(match.group("canonical"), arrays)
        if alias_values is None or canonical_values is None:
            parse_errors.append(
                "RegisterVisualAlias: unsupported_expression "
                f"alias={match.group('alias').strip()} canonical={match.group('canonical').strip()}"
            )
            continue
        if len(alias_values) != len(canonical_values):
            parse_errors.append(
                f"RegisterVisualAlias: array_length_mismatch {len(alias_values)}/{len(canonical_values)}"
            )
            continue
        for alias_id, canonical_id in zip(alias_values, canonical_values):
            effective = alias_id != canonical_id and alias_id not in direct_visuals
            skip_reason = (
                "SelfReference" if alias_id == canonical_id else
                ("DedicatedAsset" if alias_id in direct_visuals else None)
            )
            alias_records.append(
                {
                    "alias_id": alias_id,
                    "canonical_id": canonical_id,
                    "identity_mode": match.group("mode"),
                    "shared_appearance_allowed": match.group("shared") == "true",
                    "effective": effective,
                    "skip_reason": skip_reason,
                }
            )
            if effective:
                aliases[alias_id] = canonical_id

    # The catalog copies a canonical transform to an approved base-soldier
    # alias. Mirror that read-only behavior so the report describes the visual
    # the runtime actually presents when a base unit is spawned by alias.
    for alias_id, canonical_id in aliases.items():
        if alias_id in presentation_profiles or canonical_id not in presentation_profiles:
            continue
        inherited = dict(presentation_profiles[canonical_id])
        inherited["profile_source"] = "approved_alias_inherits_canonical_calibration"
        inherited["inherited_from"] = canonical_id
        presentation_profiles[alias_id] = inherited

    inspection_source = (
        PROJECT / "Source" / "MeuProjeto" / "UI" / "NSEntityInspectionPanel.cpp"
    ).read_text(encoding="utf-8-sig")
    board_component_source = (
        PROJECT / "Source" / "MeuProjeto" / "Visual" / "NSBoardUnitVisualComponent.cpp"
    ).read_text(encoding="utf-8-sig")
    consumer_wiring = {
        "card_uses_portrait_catalog": bool(re.search(r"GetCardVisual\(.*?GetPortraitVisual\(", text, re.DOTALL)),
        "inspection_uses_portrait_catalog": "GetPortraitVisual(" in inspection_source,
        "board_uses_animation_catalog": "GetUnitAnimation(" in board_component_source,
        "board_bootstrap_uses_portrait_catalog": "GetPortraitVisual(" in board_component_source,
    }
    return {
        "aliases": aliases,
        "alias_records": alias_records,
        "arrays": arrays,
        "direct_visuals": sorted(direct_visuals),
        "direct_source_specs": direct_source_specs,
        "animation_atlases": animation_atlases,
        "part2_candidates": part2_candidates,
        "static_regions": static_regions,
        "presentation_profiles": presentation_profiles,
        "consumer_wiring": consumer_wiring,
        "parse_errors": parse_errors,
        "catalog_sha256": _sha(RUNTIME_CATALOG),
        "catalog_path": str(RUNTIME_CATALOG.relative_to(REPOSITORY)).replace("\\", "/"),
    }


def _physical_atlas_catalog(cards: dict[str, dict[str, Any]]) -> tuple[
    dict[str, Any], list[dict[str, Any]], dict[str, list[dict[str, Any]]]
]:
    physical: dict[str, Any] = {}
    serializable: list[dict[str, Any]] = []
    by_theme: dict[str, list[dict[str, Any]]] = {theme: [] for theme in THEMES}
    for atlas in UNIT_ATLASES:
        theme = str(atlas["folder"])
        path = UNIT_ROOT.joinpath(*atlas["source_relative"])
        expected_size = (ATLAS_COLUMNS * CELL_SIZE, len(atlas["units"]) * CELL_SIZE)
        source_exists = path.is_file()
        source = Image.open(path).convert("RGBA") if source_exists else None
        source_size = list(source.size) if source else None
        digest = _sha(path) if source_exists else None
        for row, visual_id in enumerate(atlas["units"]):
            frames: list[Image.Image] = []
            metrics: list[dict[str, Any]] = []
            frame_hashes: list[str] = []
            rects: list[list[int]] = []
            if source:
                for column in range(ATLAS_COLUMNS):
                    rect = [column * CELL_SIZE, row * CELL_SIZE, (column + 1) * CELL_SIZE, (row + 1) * CELL_SIZE]
                    rects.append(rect)
                    frame = source.crop(tuple(rect))
                    frames.append(frame)
                    metrics.append(_alpha_metrics(frame))
                    frame_hashes.append(_frame_sha(frame))
            card = cards.get(visual_id, {})
            appearance_key = f"{atlas['key']}:{row}"
            entry: dict[str, Any] = {
                "theme": theme,
                "atlas_key": atlas["key"],
                "source_kind": "manifest_animation_atlas",
                "texture_name": str(atlas.get("texture_name", atlas["key"])),
                "style_family": _style_family(path.name),
                "source_path": str(path.relative_to(PROJECT)).replace("\\", "/"),
                "source_name": path.name,
                "source_exists": source_exists,
                "source_size": source_size,
                "expected_size": list(expected_size),
                "source_size_valid": source_size == list(expected_size),
                "frame_size": [CELL_SIZE, CELL_SIZE],
                "sha256": digest,
                "visual_id": visual_id,
                "card_id": card.get("card_id", "base_soldier"),
                "display_name": card.get("display_name", "Soldado da Base"),
                "row": row,
                "appearance_key": appearance_key,
                "source_rects": rects,
                "frame_sha256": frame_hashes,
                "render_fingerprint": _render_fingerprint(frame_hashes),
                "sprite_assets": [f"S_{visual_id}_{suffix}" for suffix in ("Idle_0", "Idle_1", "Walk_0", "Walk_1")],
                "flipbook_assets": [f"FB_{visual_id}_Idle", f"FB_{visual_id}_Walk"],
                "frames": frames,
                "metrics": metrics,
                "warnings": _warnings(metrics) if len(metrics) == 4 else ["MISSING_ASSET"],
            }
            physical[visual_id] = entry
            by_theme.setdefault(theme, []).append(entry)
            serializable.append({key: value for key, value in entry.items() if key != "frames"})
    return physical, serializable, by_theme


def _style_family(source_name: str) -> str:
    lowered = source_name.lower()
    if "part2" in lowered or "animationrow" in lowered:
        return "Part2_IndividualRows"
    if "stylelocked" in lowered:
        return "StyleLocked"
    if "isolated" in lowered:
        return "IsolatedV2"
    if "_v1" in lowered:
        return "LegacyV1"
    return "UnclassifiedSourceFamily"


def _render_fingerprint(frame_hashes: list[str]) -> str | None:
    if len(frame_hashes) != 4:
        return None
    digest = hashlib.sha256()
    digest.update("|".join(frame_hashes).encode("ascii"))
    return digest.hexdigest()


def _individual_animation_row_entry(
    candidate: dict[str, Any], cards: dict[str, dict[str, Any]]
) -> dict[str, Any]:
    """Build the same diagnostics used for legacy atlases for a 4x1 row."""

    source_path = str(candidate["source_path"])
    path = PROJECT / "Content" / source_path
    columns, rows = int(candidate["columns"]), int(candidate["rows"])
    source_exists = path.is_file()
    source = Image.open(path).convert("RGBA") if source_exists else None
    source_size = list(source.size) if source else None
    valid_grid = bool(
        source and source.width % columns == 0 and source.height % rows == 0
        and source.width // columns >= 64 and source.height // rows >= 64
    )
    frame_width = source.width // columns if source and source.width % columns == 0 else 0
    frame_height = source.height // rows if source and source.height % rows == 0 else 0
    frames: list[Image.Image] = []
    metrics: list[dict[str, Any]] = []
    frame_hashes: list[str] = []
    rects: list[list[int]] = []
    row = int(candidate.get("row", 0))
    if source and valid_grid:
        for column in range(columns):
            rect = [column * frame_width, row * frame_height,
                    (column + 1) * frame_width, (row + 1) * frame_height]
            rects.append(rect)
            frame = source.crop(tuple(rect))
            frames.append(frame)
            metrics.append(_alpha_metrics(frame))
            frame_hashes.append(_frame_sha(frame))
    visual_id = str(candidate["visual_id"])
    card = cards.get(visual_id, {})
    return {
        "theme": str(candidate["theme"]),
        "atlas_key": f"{candidate['theme']}Part2IndividualRows",
        "source_kind": "part2_individual_animation_row",
        "texture_name": str(candidate["texture_name"]),
        "style_family": "Part2_IndividualRows",
        "source_path": str(path.relative_to(PROJECT)).replace("\\", "/"),
        "source_name": path.name,
        "source_exists": source_exists,
        "source_size": source_size,
        "expected_size": [columns * frame_width, rows * frame_height] if frame_width and frame_height else None,
        "source_size_valid": valid_grid,
        "frame_size": [frame_width, frame_height],
        "sha256": _sha(path) if source_exists else None,
        "visual_id": visual_id,
        "card_id": card.get("card_id", "base_soldier"),
        "display_name": card.get("display_name", visual_id),
        "row": row,
        "appearance_key": f"{source_path}:{row}",
        "source_rects": rects,
        "frame_sha256": frame_hashes,
        "render_fingerprint": _render_fingerprint(frame_hashes),
        "sprite_assets": [],
        "flipbook_assets": [],
        "frames": frames,
        "metrics": metrics,
        "warnings": _warnings(metrics) if len(metrics) == 4 else ["MISSING_ASSET"],
    }


def _merge_part2_individual_rows(
    physical: dict[str, Any],
    cards: dict[str, dict[str, Any]],
    runtime: dict[str, Any],
) -> tuple[list[dict[str, Any]], dict[str, list[dict[str, Any]]]]:
    """Promote all dedicated Part 2 rows into the static audit model as runtime does."""

    for candidate in runtime["part2_candidates"]:
        # A new dedicated row deliberately replaces an older same-ID atlas row.
        physical[str(candidate["visual_id"])] = _individual_animation_row_entry(candidate, cards)
    serializable = [
        {key: value for key, value in entry.items() if key != "frames"}
        for _, entry in sorted(physical.items())
    ]
    by_theme: dict[str, list[dict[str, Any]]] = {theme: [] for theme in THEMES}
    for entry in physical.values():
        by_theme.setdefault(str(entry["theme"]), []).append(entry)
    for entries in by_theme.values():
        entries.sort(key=lambda item: str(item["visual_id"]))
    return serializable, by_theme


def _attach_runtime_source_metadata(physical: dict[str, Any], runtime: dict[str, Any]) -> None:
    """Attach the C++ registration path to each physical source row."""

    for visual_id, spec in runtime["direct_source_specs"].items():
        entry = physical.get(visual_id)
        if not entry:
            continue
        atlas = runtime["animation_atlases"].get(spec.get("atlas_variable", ""))
        entry["runtime_catalog_source"] = {
            "direct_registration": spec,
            "animation_atlas": atlas,
        }


def _source_descriptor(entry: dict[str, Any] | None, frame: int = 0) -> dict[str, Any] | None:
    if not entry:
        return None
    metrics = entry.get("metrics", [])
    return {
        "kind": entry.get("source_kind", "animation_atlas"),
        "source_path": entry["source_path"],
        "texture_name": entry.get("texture_name"),
        "atlas_key": entry["atlas_key"],
        "row": entry["row"],
        "frame": frame,
        "frame_size": entry.get("frame_size"),
        "source_rect": entry["source_rects"][frame] if len(entry["source_rects"]) > frame else None,
        "frame_sha256": entry["frame_sha256"][frame] if len(entry["frame_sha256"]) > frame else None,
        "signature": f"animation:{entry['appearance_key']}:{frame}",
        "bounds": metrics[frame] if len(metrics) > frame else None,
    }


def _static_descriptor(resolved_id: str, animation_entry: dict[str, Any] | None, static_regions: dict[str, dict[str, Any]]) -> dict[str, Any] | None:
    if resolved_id in static_regions:
        return dict(static_regions[resolved_id])
    return _source_descriptor(animation_entry, 0)


def _default_presentation_profile() -> dict[str, Any]:
    return {
        "board_scale": [1.0, 1.0],
        "board_pivot": list(BOARD_SPRITE_PIVOT),
        "portrait_scale": [1.0, 1.0],
        "profile_source": "runtime_default_unparsed",
    }


def _presentation_profile(runtime: dict[str, Any], visual_id: str, resolved_id: str) -> dict[str, Any]:
    profile = runtime["presentation_profiles"].get(visual_id)
    if profile is None:
        profile = runtime["presentation_profiles"].get(resolved_id)
    return dict(profile) if profile is not None else _default_presentation_profile()


def _effective_height_metrics(
    entry: dict[str, Any] | None, profile: dict[str, Any], theme: str
) -> dict[str, Any]:
    """Measure what a player sees after BoardScale/PortraitScale, not the filename."""

    band = EFFECTIVE_HEIGHT_BANDS.get(theme, {"target": (0.70, 0.86), "hard": (0.58, 0.92)})
    raw_height = 0.0
    if entry and entry.get("metrics"):
        raw_height = float(entry["metrics"][0].get("bbox_height_ratio", 0.0))
    board_scale = profile.get("board_scale", [1.0, 1.0])
    portrait_scale = profile.get("portrait_scale", [1.0, 1.0])
    board_scale_y = float(board_scale[1]) if len(board_scale) > 1 else 1.0
    portrait_scale_y = float(portrait_scale[1]) if len(portrait_scale) > 1 else 1.0
    board_height = raw_height * board_scale_y
    portrait_height = raw_height * portrait_scale_y
    target_min, target_max = band["target"]
    hard_min, hard_max = band["hard"]
    target_match = bool(raw_height) and (
        target_min <= board_height <= target_max and target_min <= portrait_height <= target_max
    )
    genuine_mismatch = bool(raw_height) and (
        board_height < hard_min or board_height > hard_max
        or portrait_height < hard_min or portrait_height > hard_max
    )
    return {
        "raw_idle_height": round(raw_height, 6),
        "board_scale_y": board_scale_y,
        "portrait_scale_y": portrait_scale_y,
        "board_effective_idle_height": round(board_height, 6),
        "portrait_effective_idle_height": round(portrait_height, 6),
        "target_band": [target_min, target_max],
        "genuine_mismatch_bounds": [hard_min, hard_max],
        "within_target_band": target_match,
        "genuinely_excessive_mismatch": genuine_mismatch,
        "profile_source": profile.get("profile_source", "runtime_default_unparsed"),
        "profile_is_explicit": profile.get("profile_source") == "explicit_runtime_calibration",
    }


def _technical_flags(
    entry: dict[str, Any] | None, effective_height: dict[str, Any]
) -> dict[str, bool]:
    if not entry or not entry.get("source_exists") or len(entry.get("metrics", [])) != 4:
        return {
            "missing": True,
            "bad_crop": False,
            "bad_pivot": False,
            "bad_scale": False,
            "scale_profile_missing": not effective_height["profile_is_explicit"],
        }
    missing = not entry.get("source_size_valid") or any(metric.get("alpha_pixels", 0) == 0 for metric in entry["metrics"])
    bad_crop = any(metric.get("padding_pixels") is not None and min(metric["padding_pixels"]) <= 2 for metric in entry["metrics"])
    idle = entry["metrics"][0]
    bbox = idle.get("bbox")
    frame_size = entry.get("frame_size", [CELL_SIZE, CELL_SIZE])
    frame_width = max(1, int(frame_size[0] or CELL_SIZE))
    frame_height = max(1, int(frame_size[1] or CELL_SIZE))
    if bbox:
        bbox_center_x = ((bbox[0] + bbox[2] + 1) * 0.5) / frame_width
        bottom_gap_ratio = (frame_height - 1 - bbox[3]) / frame_height
    else:
        bbox_center_x = 0.5
        bottom_gap_ratio = 1.0
    bad_pivot = bool(bbox) and (abs(bbox_center_x - 0.5) > 0.28 or bottom_gap_ratio > 0.28)
    # BAD_SCALE has one meaning: a rendered Board/Card silhouette is outside
    # the intentionally generous hard band after the profile transform. It is
    # never inferred from a source-file family or filename.
    return {
        "missing": missing,
        "bad_crop": bad_crop,
        "bad_pivot": bad_pivot,
        "bad_scale": bool(bbox) and effective_height["genuinely_excessive_mismatch"],
        "scale_profile_missing": not effective_height["profile_is_explicit"],
    }


def _runtime_references_to_rejected_batch(paths: list[Path]) -> list[str]:
    references: list[str] = []
    roots = (PROJECT / "Source", PROJECT / "Config", PROJECT / "Scripts" / "paper2d_unit_manifest.py")
    candidates: list[Path] = []
    for root in roots:
        if root.is_file():
            candidates.append(root)
        elif root.is_dir():
            candidates.extend(path for path in root.rglob("*") if path.is_file() and path.suffix.lower() in {".cpp", ".h", ".ini", ".py", ".json"})
    for candidate in candidates:
        try:
            text = candidate.read_text(encoding="utf-8-sig", errors="replace")
        except OSError:
            continue
        if any(path.stem in text or path.name in text for path in paths):
            references.append(str(candidate.relative_to(REPOSITORY)).replace("\\", "/"))
    return sorted(set(references))


def _rejected_batches() -> list[dict[str, Any]]:
    paths = sorted(REJECTED_BATCH_ROOT.glob(REJECTED_BATCH_GLOB)) if REJECTED_BATCH_ROOT.exists() else []
    runtime_references = _runtime_references_to_rejected_batch(paths)
    return [
        {
            "path": str(path.relative_to(REPOSITORY)).replace("\\", "/"),
            "sha256": _sha(path),
            "status": "REJECTED",
            "runtime_referenced": bool(runtime_references),
            "runtime_reference_paths": runtime_references,
            "reason": "Lote rejeitado: anatomia/equipamento impossiveis; nunca promover ao runtime.",
        }
        for path in paths
    ]


def _resolve_alias_chain(visual_id: str, aliases: dict[str, str]) -> tuple[str, list[str], bool]:
    """Mirror ``ResolveVisualId`` and keep a chain for the audit report."""

    current = visual_id
    chain = [current]
    seen = {current}
    while current in aliases:
        current = aliases[current]
        chain.append(current)
        if current in seen:
            return visual_id, chain, True
        seen.add(current)
    return current, chain, False


def _build_logical_identities(cards: list[dict[str, Any]], physical: dict[str, Any], runtime: dict[str, Any]) -> list[dict[str, Any]]:
    logical_inputs: list[dict[str, Any]] = []
    for card in cards:
        logical_inputs.append(
            {
                "kind": "warrior_card",
                "visual_id": str(card.get("visual_id", "")),
                "runtime_spawn_id": str(card.get("visual_id", "")),
                "card_id": str(card.get("card_id", "")),
                "display_name": str(card.get("display_name", "")),
                "theme": str(card.get("theme", "Unknown")),
                "faction_id": str(card.get("faction_id", "")),
                "data_source": str(card.get("data_source", "")),
                "primary_role": str(card.get("primary_role", "None")),
                "secondary_role": str(card.get("secondary_role", "None")),
                "description": str(card.get("description", "")),
            }
        )
    for base in BASE_IDENTITIES:
        logical_inputs.append(
            {
                "kind": "base_soldier",
                "visual_id": base["visual_id"],
                "runtime_spawn_id": base["runtime_spawn_id"],
                "card_id": None,
                "display_name": base["display_name"],
                "theme": base["theme"],
                "faction_id": base["theme"],
                "data_source": "Source/MeuProjeto/Board/NSBoardGameMode.cpp",
                "primary_role": "BaseSoldier",
                "secondary_role": "None",
                "description": "Soldado automatico da Base.",
            }
        )

    aliases: dict[str, str] = runtime["aliases"]
    direct_visuals = set(runtime["direct_visuals"])
    effective_alias_records = {
        str(record["alias_id"]): record
        for record in runtime["alias_records"]
        if record["effective"]
    }
    static_regions: dict[str, dict[str, Any]] = runtime["static_regions"]
    identities: list[dict[str, Any]] = []
    for logical in logical_inputs:
        visual_id = logical["visual_id"]
        # Espelha RegisterVisualAlias: uma arte dedicada sempre vence um alias
        # transitório. Um arquivo existir no manifesto não basta: o C++ precisa
        # registrá-lo via AddAnimatedUnit para ele ser canônico no runtime.
        if visual_id in direct_visuals:
            resolved_id, alias_chain, alias_cycle = visual_id, [visual_id], False
        else:
            resolved_id, alias_chain, alias_cycle = _resolve_alias_chain(visual_id, aliases)
        animation_entry = physical.get(resolved_id)
        portrait_source = _source_descriptor(animation_entry, 0)
        card_source = portrait_source
        board_source = _source_descriptor(animation_entry, 0)
        bootstrap_source = (
            portrait_source
            if runtime["consumer_wiring"]["board_bootstrap_uses_portrait_catalog"]
            else _static_descriptor(resolved_id, animation_entry, static_regions)
        )
        inspection_source = (
            portrait_source
            if runtime["consumer_wiring"]["inspection_uses_portrait_catalog"]
            else _static_descriptor(resolved_id, animation_entry, static_regions)
        )
        profile = _presentation_profile(runtime, visual_id, resolved_id)
        effective_height = _effective_height_metrics(animation_entry, profile, logical["theme"])
        flags = _technical_flags(animation_entry, effective_height)
        identity = dict(logical)
        identity.update(
            {
                # CardVisualId e deliberadamente derivado do VisualId. Nao ha
                # um segundo ID no contrato de cartas; esta coluna torna a
                # equivalencia verificavel no relatorio sem criar pipeline
                # paralelo ou permitir carta/tabuleiro divergentes.
                "card_visual_id": visual_id,
                "resolved_visual_id": resolved_id,
                "alias_target": aliases.get(visual_id),
                "alias_chain": alias_chain,
                "alias_cycle": alias_cycle,
                "is_runtime_alias": resolved_id != visual_id,
                "appearance_key": animation_entry.get("appearance_key") if animation_entry else None,
                "render_fingerprint": animation_entry.get("render_fingerprint") if animation_entry else None,
                "physical_source_visual_id": animation_entry.get("visual_id") if animation_entry else None,
                "identity_mode": (
                    effective_alias_records.get(visual_id, {}).get("identity_mode", "TemporaryPlaceholder")
                    if resolved_id != visual_id else "Canonical"
                ),
                "shared_appearance_allowed": (
                    effective_alias_records.get(visual_id, {}).get("shared_appearance_allowed", False)
                    if resolved_id != visual_id else True
                ),
                "texture_atlas_sprite": {
                    "texture_name": animation_entry.get("texture_name") if animation_entry else None,
                    "atlas_key": animation_entry.get("atlas_key") if animation_entry else None,
                    "source_path": animation_entry.get("source_path") if animation_entry else None,
                    "source_kind": animation_entry.get("source_kind") if animation_entry else None,
                    "sprite_assets": animation_entry.get("sprite_assets") if animation_entry else [],
                    "flipbook_assets": animation_entry.get("flipbook_assets") if animation_entry else [],
                },
                # Campos explícitos deixam o contrato Carta -> Tabuleiro ->
                # Inspeção consultável sem o consumidor precisar conhecer a
                # estrutura interna de ``presentation``.
                "portrait_source": portrait_source,
                "card_source": card_source,
                "board_sprite_source": board_source,
                "inspection_source": inspection_source,
                "card_id_matches_visual_id": logical["kind"] != "warrior_card" or logical["card_id"] == visual_id,
                "presentation": {
                    "card": card_source,
                    "board_idle": board_source,
                    "board_bootstrap": bootstrap_source,
                    "inspection": inspection_source,
                    "card_board_match": bool(card_source and board_source and card_source["signature"] == board_source["signature"]),
                    "card_board_spawn_match": bool(card_source and bootstrap_source and card_source["signature"] == bootstrap_source["signature"]),
                    "card_inspection_match": bool(card_source and inspection_source and card_source["signature"] == inspection_source["signature"]),
                    "board_inspection_match": bool(board_source and inspection_source and board_source["signature"] == inspection_source["signature"]),
                    "bootstrap_board_match": bool(bootstrap_source and board_source and bootstrap_source["signature"] == board_source["signature"]),
                    "findings": (
                        ([] if card_source and board_source and card_source["signature"] == board_source["signature"] else ["CARD_BOARD_IDLE_SOURCE_DIFFERS"])
                        + ([] if card_source and bootstrap_source and card_source["signature"] == bootstrap_source["signature"] else ["CARD_BOARD_SPAWN_SOURCE_DIFFERS"])
                        + ([] if card_source and inspection_source and card_source["signature"] == inspection_source["signature"] else ["CARD_INSPECTION_SOURCE_DIFFERS"])
                    ),
                },
                "bounds_scale_pivot": {
                    "cell_size": animation_entry.get("frame_size", [CELL_SIZE, CELL_SIZE]) if animation_entry else None,
                    "idle0_bounds": animation_entry["metrics"][0] if animation_entry and animation_entry.get("metrics") else None,
                    "board_component_pivot": BOARD_COMPONENT_PIVOT,
                    "board_sprite_pivot": profile["board_pivot"],
                    "board_widget_size": BOARD_WIDGET_SIZE,
                    "board_character_size": BOARD_CHARACTER_SIZE,
                    "board_render_scale": profile["board_scale"],
                    "portrait_render_scale": profile["portrait_scale"],
                    "raw_idle_height": effective_height["raw_idle_height"],
                    "board_effective_idle_height": effective_height["board_effective_idle_height"],
                    "portrait_effective_idle_height": effective_height["portrait_effective_idle_height"],
                    "effective_height_target_band": effective_height["target_band"],
                    "effective_height_genuine_mismatch_bounds": effective_height["genuine_mismatch_bounds"],
                    "effective_height_within_target_band": effective_height["within_target_band"],
                    "effective_height_genuinely_excessive_mismatch": effective_height["genuinely_excessive_mismatch"],
                    "presentation_profile_source": effective_height["profile_source"],
                    "heuristic_bad_crop": flags["bad_crop"],
                    "heuristic_bad_pivot": flags["bad_pivot"],
                    "heuristic_bad_scale": flags["bad_scale"],
                },
                "crop_alpha_bounds": animation_entry["metrics"][0] if animation_entry and animation_entry.get("metrics") else None,
                "pivot": {
                    "board_component": BOARD_COMPONENT_PIVOT,
                    "board_sprite": profile["board_pivot"],
                },
                "scale": {
                    "board_widget_size": BOARD_WIDGET_SIZE,
                    "board_character_size": BOARD_CHARACTER_SIZE,
                    "board_render_scale": profile["board_scale"],
                    "portrait_render_scale": profile["portrait_scale"],
                    "raw_idle_height": effective_height["raw_idle_height"],
                    "board_effective_idle_height": effective_height["board_effective_idle_height"],
                    "portrait_effective_idle_height": effective_height["portrait_effective_idle_height"],
                    "target_band": effective_height["target_band"],
                    "genuine_mismatch_bounds": effective_height["genuine_mismatch_bounds"],
                    "within_target_band": effective_height["within_target_band"],
                    "genuinely_excessive_mismatch": effective_height["genuinely_excessive_mismatch"],
                    "presentation_profile_source": effective_height["profile_source"],
                },
                "anatomy_review": "REVIEW_REQUIRED",
                "equipment_review": "REVIEW_REQUIRED",
                "semantic_identity_review": "REVIEW_REQUIRED",
                "role_visual_review": "REVIEW_REQUIRED",
                "silhouette_review": "REVIEW_REQUIRED",
                "faction_coherence_review": "REVIEW_REQUIRED",
                "art_style_review": "REVIEW_REQUIRED",
                "source_style_family": animation_entry.get("style_family") if animation_entry else None,
                "technical_flags": flags,
            }
        )
        identities.append(identity)

    groups: dict[str, list[str]] = defaultdict(list)
    for identity in identities:
        if identity["render_fingerprint"]:
            groups[identity["render_fingerprint"]].append(identity["visual_id"])
    faction_style_families: dict[str, set[str]] = defaultdict(set)
    for identity in identities:
        if identity["source_style_family"]:
            faction_style_families[identity["theme"]].add(identity["source_style_family"])
    for identity in identities:
        classifications: list[str] = []
        if identity["technical_flags"]["missing"]:
            classifications.append("MISSING_ASSET")
        if identity["is_runtime_alias"]:
            classifications.extend(("ALIASED", "WRONG_IDENTITY"))
        if not identity["card_id_matches_visual_id"] and "WRONG_IDENTITY" not in classifications:
            classifications.append("WRONG_IDENTITY")
        peers = groups.get(identity["render_fingerprint"], [])
        if len(peers) > 1:
            classifications.append("DUPLICATED")
            # Compartilhar uma linha de atlas entre personagens logicos
            # diferentes e uma evidencia objetiva de que a silhueta nao os
            # distingue. Isso nao tenta inferir semantica por pixels.
            classifications.append("WEAK_IDENTITY")
        if identity["technical_flags"]["bad_crop"]:
            classifications.append("BAD_CROP")
        if identity["technical_flags"]["bad_pivot"]:
            classifications.append("BAD_PIVOT")
        if identity["technical_flags"]["bad_scale"]:
            classifications.append("BAD_SCALE")
        identity["duplicate_group"] = peers if len(peers) > 1 else []
        style_families = sorted(faction_style_families[identity["theme"]])
        identity["faction_style_families"] = style_families
        identity["art_style_review"] = (
            "REVIEW_REQUIRED_MIXED_SOURCE_FAMILIES"
            if len(style_families) > 1 else "REVIEW_REQUIRED"
        )
        identity["classifications"] = classifications or ["OK"]
        identity["status"] = list(identity["classifications"])
        identity["audit_checklist"] = {
            "visual_id_exclusive_coherent": "OK" if not identity["is_runtime_alias"] and len(peers) <= 1 and not identity["technical_flags"]["missing"] else "ERROR",
            "card_visual_coherent": "OK" if identity["card_id_matches_visual_id"] and identity["presentation"]["card_board_match"] else "ERROR",
            "sprite_represents_name_concept": "ERROR" if identity["is_runtime_alias"] else "REVIEW_REQUIRED",
            "role_visually_plausible": "ERROR" if identity["is_runtime_alias"] else "REVIEW_REQUIRED",
            "silhouette_distinguishable": "ERROR" if len(peers) > 1 else "REVIEW_REQUIRED",
            "crop_correct": "ERROR" if identity["technical_flags"]["bad_crop"] else "OK",
            "pivot_correct": "ERROR" if identity["technical_flags"]["bad_pivot"] else "OK",
            "scale_correct": "ERROR" if (
                identity["technical_flags"]["bad_scale"]
                or identity["technical_flags"]["scale_profile_missing"]
            ) else "OK",
            "card_correct": "OK" if identity["presentation"]["card_board_match"] else "ERROR",
            "inspection_correct": "OK" if identity["presentation"]["card_inspection_match"] else "ERROR",
            "faction_recognizable": "REVIEW_REQUIRED",
            "style_consistent_with_faction": identity["art_style_review"],
            "anatomy_equipment": "REVIEW_REQUIRED",
        }
    return identities


def _markdown(report: dict[str, Any]) -> str:
    summary = report["summary"]
    lines = [
        "# Auditoria Visual de Personagens — Parte 2 Rework",
        "",
        f"Fase: **{report['phase']}**",
        "",
        "## Resumo",
        "",
        f"- Identidades logicas: **{summary['logical_identities']}** (60 Guerreiros + 4 soldados de base)",
        f"- Identidades fisicas em atlas: **{summary['physical_identities']}**",
        f"- Aparencias runtime unicas: **{summary['unique_runtime_appearances']}**",
        f"- Aliases runtime: **{summary['runtime_aliases']}**",
        f"- Aliases efetivos no catálogo: **{summary['catalog_effective_aliases']}**",
        f"- Divida de identidade (64 - aparencias unicas): **{summary['identity_debt']}**",
        f"- Carta = tabuleiro: **{summary['card_board_matches']}/{summary['logical_identities']}**",
        f"- Carta = primeiro frame de spawn: **{summary['card_board_spawn_matches']}/{summary['logical_identities']}**",
        f"- Carta = inspecao: **{summary['card_inspection_matches']}/{summary['logical_identities']}**",
        f"- Assets ausentes: **{summary['missing_assets']}**",
        f"- Perfis de escala runtime explicitos: **{summary['explicit_scale_calibrations']}/{summary['logical_identities']}**",
        f"- Mismatches efetivos Board/Card genuinamente excessivos: **{summary['genuine_effective_scale_mismatches']}**",
        f"- Revisões humanas obrigatórias: **{summary['manual_review_required']}**",
        f"- Linhas com revisão de família de estilo: **{summary['mixed_source_family_review_required']}**",
        f"- Lote Pharaoh Animation Batch A no runtime: **{'SIM - BLOQUEADOR' if summary['rejected_batch_runtime_referenced'] else 'nao'}**",
        "",
        "## Limite da automacao",
        "",
        "`anatomy_review`, `equipment_review`, semântica, papel, silhueta e coerência de facção ficam em `REVIEW_REQUIRED` quando não existe uma falha objetiva de alias/duplicação. Esta auditoria não afirma que mãos, membros, armas ou escudos são fisicamente coerentes; isso exige revisão humana frame a frame no Unreal.",
        "",
        "## Criterios",
        "",
        "- `ALIASED`: VisualId logica resolve para outra VisualId fisica.",
        "- `WRONG_IDENTITY`: a identidade logica usa explicitamente a arte de outro ID.",
        "- `DUPLICATED`: duas ou mais identidades logicas compartilham a mesma linha de atlas.",
        "- `WEAK_IDENTITY`: uma duplicacao objetiva impede distinguir a silhueta dos personagens envolvidos.",
        "- `WEAK_STYLE`: somente é aplicado quando uma revisão humana comprova desvio de direção de arte; a automação apenas marca fontes mistas para revisão.",
        "- `BAD_CROP`: alpha chega a 2 px ou menos da borda da celula.",
        "- `BAD_PIVOT`: heuristica extrema de centro horizontal/apoio inferior contra o pivo fixo.",
        "- `BAD_SCALE`: altura efetiva = bounds alpha Idle_0 x BoardScale/PortraitScale fora da faixa dura da faccao; nao depende do nome ou familia do arquivo.",
        "- `MISSING_ASSET`: fonte, dimensao, frames ou alpha obrigatorios ausentes.",
        "- `OK`: nenhuma falha tecnica acima; nao substitui aprovacao artistica humana.",
        "",
        "## Contagem por classificacao",
        "",
    ]
    for classification, count in sorted(summary["classification_counts"].items()):
        lines.append(f"- {classification}: **{count}**")
    lines.extend([
        "",
        "## Altura efetiva por faccao",
        "",
        "Raw e a altura alpha do Idle_0. Board e Carta/Inspecao aplicam os perfis reais do catalogo. A faixa dura apenas marca um desvio visual realmente excessivo; anatomia, equipamento e estilo continuam em revisao humana.",
        "",
        "| Faccao | Raw | Board efetivo | Carta efetiva | Faixa alvo | Faixa dura | Mismatches |",
        "|---|---:|---:|---:|---:|---:|---:|",
    ])
    for theme in THEMES:
        band = summary["effective_height_bands"][theme]
        lines.append(
            "| {theme} | {raw} | {board} | {portrait} | {target} | {hard} | {mismatches} |".format(
                theme=_title(theme),
                raw=band["raw_idle_height_range"],
                board=band["board_effective_idle_height_range"],
                portrait=band["portrait_effective_idle_height_range"],
                target=band["target_band"],
                hard=band["genuine_mismatch_bounds"],
                mismatches=band["genuine_mismatches"],
            )
        )
    lines.extend(
        [
            "",
            "## Matriz Card ↔ Board ↔ Inspection",
            "",
            "| UnitId | Facção | Card | Board | Spawn | Inspection | Alias target | Status |",
            "|---|---|---|---|---|---|---|---|",
        ]
    )
    for item in report["card_board_inspection_matrix"]:
        lines.append(
            "| `{unit}` | {faction} | {card} | {board} | {spawn} | {inspection} | `{alias}` | {status} |".format(
                unit=item["unit_id"], faction=item["faction"], card=item["card"],
                board=item["board"], spawn=item["board_spawn"], inspection=item["inspection"],
                alias=item["alias_target"] or "—", status=", ".join(item["status"]),
            )
        )
    lines.extend(
        [
            "",
            "## Matriz técnica completa por facção",
            "",
            "Cada roster contém todas as identidades jogáveis e o soldado da Base. `REVIEW_REQUIRED` não é aprovação: é uma revisão humana obrigatória de conceito, papel, silhueta, facção, estilo, anatomia e equipamento.",
        ]
    )
    for theme in THEMES:
        lines.extend([
            "",
            f"### {_title(theme)}",
            "",
            "| UnitId | Nome | Papel | VisualId | CardVisualId | Alias target | Texture / atlas / sprite | Crop | Pivot | Escala | Estilo | Status |",
            "|---|---|---|---|---|---|---|---|---|---|---|---|",
        ])
        for item in (entry for entry in report["identities"] if entry["theme"] == theme):
            presentation = item["presentation"]
            checklist = item["audit_checklist"]
            scale = item["scale"]
            role = item["primary_role"]
            if item["secondary_role"] not in {"", "None"}:
                role += f" / {item['secondary_role']}"
            scale_label = (
                f"raw {scale['raw_idle_height']:.3f} -> B {scale['board_effective_idle_height']:.3f} / "
                f"C {scale['portrait_effective_idle_height']:.3f} ({checklist['scale_correct']})"
            )
            lines.append(
                "| `{unit}` | {name} | {role} | `{visual}` | `{card_visual}` | `{alias}` | `{texture}` / `{atlas}` / {sprite} | {crop} | {pivot} | {scale} | {style} | {status} |".format(
                    unit=item["card_id"] or item["visual_id"], name=item["display_name"], role=role,
                    visual=item["visual_id"], card_visual=item["card_visual_id"],
                    alias=item["alias_target"] or "—",
                    texture=item["texture_atlas_sprite"]["source_path"] or "MISSING",
                    atlas=item["texture_atlas_sprite"]["atlas_key"] or "MISSING",
                    sprite=", ".join(item["texture_atlas_sprite"]["sprite_assets"]) or "runtime texture row",
                    crop=checklist["crop_correct"], pivot=checklist["pivot_correct"],
                    scale=scale_label, style=checklist["style_consistent_with_faction"],
                    status=", ".join(item["classifications"]),
                )
            )
    lines.extend([
        "", "## Aliases do catálogo", "",
        "| VisualId lógica | Target solicitado | Modo | Efetivo | Motivo de skip |",
        "|---|---|---|---:|---|",
    ])
    for record in sorted(report["runtime_alias_records"], key=lambda item: item["alias_id"]):
        lines.append(
            "| `{alias}` | `{target}` | {mode} | {effective} | {reason} |".format(
                alias=record["alias_id"], target=record["canonical_id"],
                mode=record["identity_mode"], effective="SIM" if record["effective"] else "não",
                reason=record["skip_reason"] or "—",
            )
        )
    lines.extend(["", "## Bloqueadores da auditoria inicial", ""])
    for blocker in report["blockers"]:
        status = "ATIVO" if blocker["count"] else "sem ocorrência"
        lines.append(
            f"- **{blocker['severity']} · {blocker['id']}**: {blocker['count']} ({status}) — {blocker['description']}"
        )
    lines.extend(["", "## Lote rejeitado", ""])
    rejected = report["rejected_candidate_assets"]
    if rejected:
        lines.extend(["| Arquivo | Estado | Referenciado pelo runtime | Motivo |", "|---|---|---:|---|"])
        for item in rejected:
            lines.append(f"| `{item['path']}` | **{item['status']}** | {'SIM' if item['runtime_referenced'] else 'nao'} | {item['reason']} |")
    else:
        lines.append("Nenhum arquivo do lote rejeitado foi encontrado.")
    lines.extend(["", "## Erros de parser/runtime", ""])
    if report["runtime_parse_errors"]:
        lines.extend(f"- {error}" for error in report["runtime_parse_errors"])
    else:
        lines.append("Nenhum.")
    lines.append("")
    return "\n".join(lines)


def _consistency_matrix(identities: list[dict[str, Any]]) -> list[dict[str, Any]]:
    matrix: list[dict[str, Any]] = []
    for identity in identities:
        presentation = identity["presentation"]
        matrix.append(
            {
                "unit_id": identity["card_id"] or identity["visual_id"],
                "visual_id": identity["visual_id"],
                "faction": identity["theme"],
                "card": "OK" if presentation["card"] else "MISSING",
                "board": "OK" if presentation["card_board_match"] else "ERROR",
                "board_spawn": "OK" if presentation["card_board_spawn_match"] else "ERROR",
                "inspection": "OK" if presentation["card_inspection_match"] else "ERROR",
                "alias_target": identity["alias_target"],
                "resolved_visual_id": identity["resolved_visual_id"],
                "status": list(identity["classifications"]),
                "findings": list(presentation["findings"]),
            }
        )
    return matrix


def _matrix_markdown(matrix: list[dict[str, Any]]) -> str:
    lines = [
        "# Matriz Card ↔ Board ↔ Inspection",
        "",
        "Esta matriz é estática: confirma que os três consumidores consultam a mesma região Idle_0 do catálogo. A prova de pixels no Unreal continua obrigatória na etapa de runtime.",
        "",
        "| UnitId | Fação | Card | Board | Spawn | Inspection | Alias target | Status |",
        "|---|---|---|---|---|---|---|---|",
    ]
    for item in matrix:
        lines.append(
            "| `{unit}` | {faction} | {card} | {board} | {spawn} | {inspection} | `{alias}` | {status} |".format(
                unit=item["unit_id"], faction=item["faction"], card=item["card"],
                board=item["board"], spawn=item["board_spawn"], inspection=item["inspection"],
                alias=item["alias_target"] or "—", status=", ".join(item["status"]),
            )
        )
    return "\n".join(lines) + "\n"


def _build_blockers(
    identities: list[dict[str, Any]], runtime: dict[str, Any], rejected: list[dict[str, Any]]
) -> list[dict[str, Any]]:
    def count_classification(name: str) -> int:
        return sum(name in item["classifications"] for item in identities)

    blockers = [
        {
            "id": "temporary_or_wrong_aliases",
            "severity": "P0",
            "count": count_classification("WRONG_IDENTITY"),
            "description": "Identidades lógicas que ainda resolvem para a arte de outro personagem.",
        },
        {
            "id": "duplicate_final_appearances",
            "severity": "P0",
            "count": count_classification("DUPLICATED"),
            "description": "Personagens lógicos que renderizam o mesmo conjunto de quatro frames.",
        },
        {
            "id": "missing_assets",
            "severity": "P0",
            "count": count_classification("MISSING_ASSET"),
            "description": "Fonte, grade, frame ou alpha obrigatório ausente.",
        },
        {
            "id": "card_board_inspection_mismatch",
            "severity": "P0",
            "count": sum(
                not item["presentation"]["card_board_match"]
                or not item["presentation"]["card_board_spawn_match"]
                or not item["presentation"]["card_inspection_match"]
                for item in identities
            ),
            "description": "Carta, board, spawn ou inspection não resolve para a mesma fonte Idle_0.",
        },
        {
            "id": "technical_crop_pivot_scale",
            "severity": "P1",
            "count": sum(
                (
                    item["technical_flags"]["bad_crop"]
                    or item["technical_flags"]["bad_pivot"]
                    or item["technical_flags"]["bad_scale"]
                ) and not item["technical_flags"]["missing"]
                for item in identities
            ),
            "description": "Crop, pivot ou altura efetiva Board/Card fora da faixa dura; família de arquivo não participa deste cálculo.",
        },
        {
            "id": "missing_runtime_scale_calibration",
            "severity": "P0",
            "count": sum(item["technical_flags"]["scale_profile_missing"] for item in identities),
            "description": "Identidades ativas sem BoardScale/BoardPivot/PortraitScale declarados no catálogo runtime.",
        },
        {
            "id": "mixed_source_style_review",
            "severity": "P1",
            "count": sum(len(item["faction_style_families"]) > 1 for item in identities),
            "description": "Fações com mais de uma família de fonte; não é prova de estilo ruim, mas exige revisão humana comparativa.",
        },
        {
            "id": "human_semantic_and_anatomy_review",
            "severity": "P1",
            "count": len(identities),
            "description": "A automação não aprova anatomia, equipamento, semântica, silhueta ou coerência artística.",
        },
        {
            "id": "runtime_catalog_parser_errors",
            "severity": "P0",
            "count": len(runtime["parse_errors"]),
            "description": "O parser não conseguiu explicar completamente o catálogo C++ atual.",
        },
        {
            "id": "rejected_batch_referenced_by_runtime",
            "severity": "P0",
            "count": int(any(item["runtime_referenced"] for item in rejected)),
            "description": "O lote Faraó rejeitado por anatomia/equipamento nunca pode voltar ao runtime.",
        },
    ]
    return blockers


def _write_character_audit(phase: str, physical_entries: list[dict[str, Any]], identities: list[dict[str, Any]], runtime: dict[str, Any]) -> dict[str, Any]:
    classifications = Counter(classification for identity in identities for classification in identity["classifications"])
    for classification in CLASSIFICATION_VALUES:
        classifications.setdefault(classification, 0)
    appearances = {identity["render_fingerprint"] for identity in identities if identity["render_fingerprint"]}
    rejected = _rejected_batches()
    matrix = _consistency_matrix(identities)
    blockers = _build_blockers(identities, runtime, rejected)
    faction_summaries: dict[str, dict[str, Any]] = {}
    effective_height_bands: dict[str, dict[str, Any]] = {}

    def observed_range(roster: list[dict[str, Any]], key: str) -> list[float] | None:
        values = [float(item["scale"][key]) for item in roster if item["scale"].get(key) is not None]
        return [round(min(values), 6), round(max(values), 6)] if values else None

    for theme in THEMES:
        roster = [item for item in identities if item["theme"] == theme]
        raw_range = observed_range(roster, "raw_idle_height")
        board_range = observed_range(roster, "board_effective_idle_height")
        portrait_range = observed_range(roster, "portrait_effective_idle_height")
        target_band = list(EFFECTIVE_HEIGHT_BANDS[theme]["target"])
        hard_band = list(EFFECTIVE_HEIGHT_BANDS[theme]["hard"])
        scale_mismatches = sum(item["technical_flags"]["bad_scale"] for item in roster)
        missing_profiles = sum(item["technical_flags"]["scale_profile_missing"] for item in roster)
        faction_summaries[theme] = {
            "logical_identities": len(roster),
            "runtime_aliases": sum(item["is_runtime_alias"] for item in roster),
            "wrong_identity": sum("WRONG_IDENTITY" in item["classifications"] for item in roster),
            "weak_identity": sum("WEAK_IDENTITY" in item["classifications"] for item in roster),
            "weak_style": sum("WEAK_STYLE" in item["classifications"] for item in roster),
            "duplicated": sum("DUPLICATED" in item["classifications"] for item in roster),
            "bad_crop": sum("BAD_CROP" in item["classifications"] for item in roster),
            "bad_pivot": sum("BAD_PIVOT" in item["classifications"] for item in roster),
            "bad_scale": sum("BAD_SCALE" in item["classifications"] for item in roster),
            "scale_profile_missing": missing_profiles,
            "missing_asset": sum("MISSING_ASSET" in item["classifications"] for item in roster),
            "raw_idle_height_range": raw_range,
            "board_effective_idle_height_range": board_range,
            "portrait_effective_idle_height_range": portrait_range,
            "effective_height_target_band": target_band,
            "effective_height_genuine_mismatch_bounds": hard_band,
            "genuine_effective_scale_mismatches": scale_mismatches,
            "card_board_inspection_match": sum(
                item["presentation"]["card_board_match"]
                and item["presentation"]["card_inspection_match"]
                for item in roster
            ),
            "card_board_spawn_match": sum(item["presentation"]["card_board_spawn_match"] for item in roster),
            "human_review_required": sum(
                item["semantic_identity_review"] == "REVIEW_REQUIRED" or
                item["role_visual_review"] == "REVIEW_REQUIRED" or
                item["silhouette_review"] == "REVIEW_REQUIRED" or
                item["faction_coherence_review"] == "REVIEW_REQUIRED"
                for item in roster
            ),
        }
        effective_height_bands[theme] = {
            "raw_idle_height_range": raw_range,
            "board_effective_idle_height_range": board_range,
            "portrait_effective_idle_height_range": portrait_range,
            "target_band": target_band,
            "genuine_mismatch_bounds": hard_band,
            "genuine_mismatches": scale_mismatches,
            "missing_explicit_profiles": missing_profiles,
        }
    report: dict[str, Any] = {
        "schema_version": 5,
        "phase": phase,
        "generated_by": str(Path(__file__).relative_to(REPOSITORY)).replace("\\", "/"),
        "scope": {
            "warrior_cards": 60,
            "base_soldiers": 4,
            "expected_logical_identities": 64,
            "technical_review_only": True,
            "human_review_fields": ["anatomy_review", "equipment_review"],
            "semantic_review_fields": [
                "semantic_identity_review", "role_visual_review",
                "silhouette_review", "faction_coherence_review", "art_style_review",
            ],
        },
        "runtime_catalog": {"path": runtime["catalog_path"], "sha256": runtime["catalog_sha256"]},
        "summary": {
            "logical_identities": len(identities),
            "warrior_cards": sum(item["kind"] == "warrior_card" for item in identities),
            "base_soldiers": sum(item["kind"] == "base_soldier" for item in identities),
            "physical_identities": len(physical_entries),
            "physical_frames": sum(len(item.get("frame_sha256", [])) for item in physical_entries),
            "unique_runtime_appearances": len(appearances),
            "runtime_aliases": sum(item["is_runtime_alias"] for item in identities),
            "catalog_effective_aliases": len(runtime["aliases"]),
            "identity_debt": len(identities) - len(appearances),
            "card_board_matches": sum(item["presentation"]["card_board_match"] for item in identities),
            "card_board_spawn_matches": sum(item["presentation"]["card_board_spawn_match"] for item in identities),
            "card_inspection_matches": sum(item["presentation"]["card_inspection_match"] for item in identities),
            "missing_assets": sum("MISSING_ASSET" in item["classifications"] for item in identities),
            "explicit_scale_calibrations": sum(
                item["scale"]["presentation_profile_source"] == "explicit_runtime_calibration"
                for item in identities
            ),
            "missing_explicit_scale_calibrations": sum(
                item["technical_flags"]["scale_profile_missing"] for item in identities
            ),
            "genuine_effective_scale_mismatches": sum(
                item["technical_flags"]["bad_scale"] for item in identities
            ),
            "effective_height_bands": effective_height_bands,
            "classification_counts": dict(sorted(classifications.items())),
            "anatomy_review_required": sum(item["anatomy_review"] == "REVIEW_REQUIRED" for item in identities),
            "equipment_review_required": sum(item["equipment_review"] == "REVIEW_REQUIRED" for item in identities),
            "rejected_batch_assets": len(rejected),
            "rejected_batch_runtime_referenced": any(item["runtime_referenced"] for item in rejected),
            "manual_review_required": len(identities),
            "mixed_source_family_review_required": sum(
                len(item["faction_style_families"]) > 1 for item in identities
            ),
        },
        "runtime_aliases": dict(
            sorted(
                (item["visual_id"], item["resolved_visual_id"])
                for item in identities
                if item["is_runtime_alias"]
            )
        ),
        "runtime_alias_records": runtime["alias_records"],
        "faction_summaries": faction_summaries,
        "consumer_wiring": runtime["consumer_wiring"],
        "runtime_parse_errors": runtime["parse_errors"],
        "card_board_inspection_matrix": matrix,
        "blockers": blockers,
        "rejected_candidate_assets": rejected,
        "physical_atlas_identities": physical_entries,
        "identities": identities,
    }
    PART2_REWORK_REPORT_ROOT.mkdir(parents=True, exist_ok=True)
    json_path = PART2_REWORK_REPORT_ROOT / "CharacterVisualAudit.json"
    md_path = PART2_REWORK_REPORT_ROOT / "CharacterVisualAudit.md"
    matrix_json_path = PART2_REWORK_REPORT_ROOT / "CardBoardInspectionMatrix.json"
    matrix_md_path = PART2_REWORK_REPORT_ROOT / "CardBoardInspectionMatrix.md"
    json_path.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    md_path.write_text(_markdown(report), encoding="utf-8")
    matrix_json_path.write_text(json.dumps(matrix, ensure_ascii=False, indent=2), encoding="utf-8")
    matrix_md_path.write_text(_matrix_markdown(matrix), encoding="utf-8")
    return report


def audit(output: Path, phase: str) -> dict[str, Any]:
    cards, cards_by_visual = _card_catalog()
    runtime = _parse_runtime_catalog()
    physical, _, _ = _physical_atlas_catalog(cards_by_visual)
    _, units_by_theme = _merge_part2_individual_rows(physical, cards_by_visual, runtime)
    _attach_runtime_source_metadata(physical, runtime)
    physical_entries = [
        {key: value for key, value in entry.items() if key != "frames"}
        for _, entry in sorted(physical.items())
    ]
    identities = _build_logical_identities(cards, physical, runtime)
    output.mkdir(parents=True, exist_ok=True)
    for theme in THEMES:
        _draw_unit_sheet(theme, units_by_theme.get(theme, []), output / f"{theme}_Units_{phase}.png", phase)

    findings = [
        {"kind": "physical_unit", "visual_id": entry["visual_id"], "warning": warning}
        for entry in physical_entries for warning in entry["warnings"]
    ]
    manifest = {"phase": phase, "units": physical_entries}
    legacy_report = {
        "phase": phase,
        "summary": {
            "unit_identities": len(physical_entries),
            "unit_frames": sum(len(entry["frame_sha256"]) for entry in physical_entries),
            "warnings": len(findings),
        },
        "findings": findings,
    }
    (output / "SpriteSourceManifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    (output / "SpriteSemanticReport.json").write_text(json.dumps(legacy_report, ensure_ascii=False, indent=2), encoding="utf-8")
    report = _write_character_audit(phase, physical_entries, identities, runtime)
    summary = report["summary"]
    print(
        "SPRITE_SEMANTIC_AUDIT_COMPLETED "
        f"phase={phase} logical={summary['logical_identities']} physical={summary['physical_identities']} "
        f"frames={summary['physical_frames']} unique_looks={summary['unique_runtime_appearances']} "
        f"aliases={summary['runtime_aliases']} missing={summary['missing_assets']} "
        f"scaleProfiles={summary['explicit_scale_calibrations']}/{summary['logical_identities']} "
        f"effectiveScaleMismatch={summary['genuine_effective_scale_mismatches']} output={output}"
    )
    print(
        "CHARACTER_VISUAL_AUDIT_WRITTEN "
        f"json={PART2_REWORK_REPORT_ROOT / 'CharacterVisualAudit.json'} "
        f"markdown={PART2_REWORK_REPORT_ROOT / 'CharacterVisualAudit.md'} "
        "anatomy=REVIEW_REQUIRED equipment=REVIEW_REQUIRED"
    )
    if summary["rejected_batch_runtime_referenced"]:
        print("CHARACTER_VISUAL_AUDIT_BLOCKER rejected_pharaoh_batch_referenced_by_runtime=true")
    for error in runtime["parse_errors"]:
        print(f"CHARACTER_VISUAL_AUDIT_PARSE_ERROR {error}")
    return report


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--phase", choices=("Initial", "Before", "After"), default="Initial")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output = args.output or PART2_REWORK_REPORT_ROOT / "SourceSheets" / args.phase
    report = audit(output.resolve(), args.phase)
    summary = report["summary"]
    if summary["logical_identities"] != 64:
        raise SystemExit(f"CHARACTER_VISUAL_AUDIT_FAILED expected_logical=64 actual={summary['logical_identities']}")
    if summary["warrior_cards"] != 60 or summary["base_soldiers"] != 4:
        raise SystemExit(f"CHARACTER_VISUAL_AUDIT_FAILED warriors={summary['warrior_cards']} bases={summary['base_soldiers']}")
    if report["runtime_parse_errors"]:
        raise SystemExit("CHARACTER_VISUAL_AUDIT_FAILED runtime_alias_parser_errors=true")
    if summary["rejected_batch_runtime_referenced"]:
        raise SystemExit("CHARACTER_VISUAL_AUDIT_FAILED rejected_pharaoh_batch_in_runtime=true")


if __name__ == "__main__":
    main()
