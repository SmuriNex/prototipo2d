"""Auditoria determinística dos PNGs que alimentam as unidades Paper2D.

Gera evidência visual e relatórios sem alterar a arte. A análise é
conservadora: qualquer anomalia é registrada para revisão humana; nenhum frame
é removido ou normalizado automaticamente.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
from collections import deque
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

from paper2d_unit_manifest import ATLAS_COLUMNS, CELL_SIZE, UNIT_ATLASES


PROJECT = Path(__file__).resolve().parents[1]
UNIT_ROOT = PROJECT / "Content" / "Art" / "Units"
CARD_ROOT = PROJECT / "Content" / "Data" / "Cards"
THEMES = ("Pharaoh", "Steam", "RoundTable", "PowerfulFamily")
THEME_TITLES = {
    "Pharaoh": "Terras do Faraó",
    "Steam": "Era do Vapor",
    "RoundTable": "Távola Redonda",
    "PowerfulFamily": "Poderosa Família",
}


def _font(size: int, bold: bool = False):
    candidates = [
        Path("C:/Windows/Fonts/seguisb.ttf" if bold else "C:/Windows/Fonts/segoeui.ttf"),
        Path("C:/Windows/Fonts/arialbd.ttf" if bold else "C:/Windows/Fonts/arial.ttf"),
    ]
    for candidate in candidates:
        if candidate.exists():
            return ImageFont.truetype(str(candidate), size)
    return ImageFont.load_default()


def _card_catalog() -> dict[str, dict]:
    catalog: dict[str, dict] = {}
    for path in sorted(CARD_ROOT.glob("*_cards.json")):
        payload = json.loads(path.read_text(encoding="utf-8-sig"))
        for card in payload.get("cards", []):
            visual_id = card.get("visual_id")
            if visual_id:
                catalog[visual_id] = card
    return catalog


def _sha(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _alpha_metrics(frame: Image.Image) -> dict:
    alpha = frame.getchannel("A")
    width, height = frame.size
    pixels = alpha.load()
    occupied = [(x, y) for y in range(height) for x in range(width) if pixels[x, y] >= 16]
    if not occupied:
        return {
            "alpha_pixels": 0,
            "centroid": [0.0, 0.0],
            "silhouette": [0.0] * 64,
            "histogram": [0.0] * 48,
        }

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
        "centroid": [sum(x for x, _ in occupied) / len(occupied) / width,
                     sum(y for _, y in occupied) / len(occupied) / height],
        "components": sorted(components, reverse=True),
        "silhouette": silhouette,
        "histogram": [value / total for value in histogram],
    }


def _cosine(left: list[float], right: list[float]) -> float:
    dot = sum(a * b for a, b in zip(left, right))
    magnitude = math.sqrt(sum(a * a for a in left) * sum(b * b for b in right))
    return dot / magnitude if magnitude else 0.0


def _compare_frames(first: dict, second: dict) -> dict[str, float]:
    low = min(first["alpha_pixels"], second["alpha_pixels"])
    high = max(first["alpha_pixels"], second["alpha_pixels"])
    return {
        "alpha_area_ratio": low / high if high else 0.0,
        "centroid_delta": math.dist(first["centroid"], second["centroid"]),
        "silhouette_similarity": _cosine(first["silhouette"], second["silhouette"]),
        "histogram_similarity": _cosine(first["histogram"], second["histogram"]),
    }


def _fit(frame: Image.Image, size: tuple[int, int] = (132, 132), mirror: bool = False) -> Image.Image:
    source = ImageOps.mirror(frame) if mirror else frame
    canvas = Image.new("RGBA", size, (15, 22, 29, 255))
    preview = source.copy()
    preview.thumbnail((size[0] - 8, size[1] - 8), Image.Resampling.LANCZOS)
    canvas.alpha_composite(preview, ((size[0] - preview.width) // 2, size[1] - preview.height - 4))
    return canvas


def _title(theme: str) -> str:
    return THEME_TITLES.get(theme, theme)


def _draw_unit_sheet(theme: str, entries: list[dict], output: Path, phase: str) -> None:
    width, row_height = 1900, 164
    image = Image.new("RGBA", (width, 86 + len(entries) * row_height), (18, 25, 33, 255))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width, 86), fill=(31, 43, 55, 255))
    draw.text((24, 14), f"{_title(theme)} — unidades — {phase}", font=_font(26, True), fill=(244, 210, 112, 255))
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
            f"Textura: {entry['source_name']}   SHA256: {entry['sha256'][:16]}…",
            f"Atlas: {entry['atlas_key']}   SourceRect: {entry['source_rects']}",
            "Runtime: UTexture2D → FNSVisualRegion → UNSUnitVisualWidget",
            f"Área I0/I1/W0/W1: {' / '.join(str(metric['alpha_pixels']) for metric in entry['metrics'])}",
            f"Alertas: {', '.join(entry['warnings']) if entry['warnings'] else 'nenhum'}",
        )
        for index, line in enumerate(lines):
            color = (255, 154, 112, 255) if index == 5 and entry["warnings"] else (188, 204, 216, 255)
            draw.text((meta_x, top + 37 + index * 19), line, font=_font(12), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.convert("RGB").save(output, quality=94)


def _warnings(metrics: list[dict]) -> list[str]:
    warnings = []
    comparisons = (
        ("Idle0<->Idle1", metrics[0], metrics[1]),
        ("Walk0<->Walk1", metrics[2], metrics[3]),
        ("Idle<->Walk", metrics[0], metrics[2]),
    )
    for label, first, second in comparisons:
        comparison = _compare_frames(first, second)
        if comparison["alpha_area_ratio"] < 0.65:
            warnings.append(f"{label}:área={comparison['alpha_area_ratio']:.2f}")
        if label != "Idle<->Walk" and comparison["alpha_area_ratio"] < 0.80:
            warnings.append(f"{label}:continuidade-equipamento={comparison['alpha_area_ratio']:.2f}")
        if comparison["histogram_similarity"] < 0.72:
            warnings.append(f"{label}:cor={comparison['histogram_similarity']:.2f}")
        if comparison["silhouette_similarity"] < 0.46:
            warnings.append(f"{label}:silhueta={comparison['silhouette_similarity']:.2f}")
        if comparison["centroid_delta"] > 0.24:
            warnings.append(f"{label}:centro={comparison['centroid_delta']:.2f}")
    return sorted(set(warnings))


def audit(output: Path, phase: str) -> None:
    cards = _card_catalog()
    units_by_theme = {theme: [] for theme in THEMES}
    manifest = {"phase": phase, "units": []}
    findings = []

    for atlas in UNIT_ATLASES:
        theme = atlas["folder"]
        path = UNIT_ROOT.joinpath(*atlas["source_relative"])
        source = Image.open(path).convert("RGBA")
        digest = _sha(path)
        for row, visual_id in enumerate(atlas["units"]):
            frames = []
            metrics = []
            rects = []
            for column in range(ATLAS_COLUMNS):
                rect = (
                    column * CELL_SIZE,
                    row * CELL_SIZE,
                    (column + 1) * CELL_SIZE,
                    (row + 1) * CELL_SIZE,
                )
                rects.append(rect)
                frame = source.crop(rect)
                frames.append(frame)
                metrics.append(_alpha_metrics(frame))
            card = cards.get(visual_id, {})
            entry = {
                "theme": theme,
                "atlas_key": atlas["key"],
                "source_path": str(path.relative_to(PROJECT)).replace("\\", "/"),
                "source_name": path.name,
                "sha256": digest,
                "visual_id": visual_id,
                "card_id": card.get("card_id", "base_soldier"),
                "display_name": card.get("display_name", "Soldado da Base"),
                "source_rects": rects,
                "sprite_assets": [f"S_{visual_id}_{suffix}" for suffix in ("Idle_0", "Idle_1", "Walk_0", "Walk_1")],
                "flipbook_assets": [f"FB_{visual_id}_Idle", f"FB_{visual_id}_Walk"],
                "frames": frames,
                "metrics": metrics,
                "warnings": _warnings(metrics),
            }
            units_by_theme[theme].append(entry)
            serializable = {key: value for key, value in entry.items() if key != "frames"}
            manifest["units"].append(serializable)
            findings.extend(
                {"kind": "unit", "visual_id": visual_id, "warning": warning}
                for warning in entry["warnings"]
            )

    for theme in THEMES:
        _draw_unit_sheet(theme, units_by_theme[theme], output / f"{theme}_Units_{phase}.png", phase)
    report = {
        "phase": phase,
        "summary": {
            "unit_identities": len(manifest["units"]),
            "unit_frames": len(manifest["units"]) * 4,
            "warnings": len(findings),
        },
        "findings": findings,
    }
    (output / "SpriteSourceManifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    (output / "SpriteSemanticReport.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    print(
        "SPRITE_SEMANTIC_AUDIT_COMPLETED "
        f"phase={phase} units={len(manifest['units'])} "
        f"frames={len(manifest['units']) * 4} warnings={len(findings)} output={output}"
    )
    for finding in findings:
        print(
            "SPRITE_SEMANTIC_WARNING "
            f"kind={finding['kind']} visual_id={finding['visual_id']} {finding['warning']}"
        )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--phase", choices=("Before", "After"), required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output = args.output or PROJECT / "Saved" / "SpriteAudit" / args.phase
    audit(output.resolve(), args.phase)


if __name__ == "__main__":
    main()
