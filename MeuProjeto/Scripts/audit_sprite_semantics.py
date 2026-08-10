"""Auditoria determinística dos PNGs que alimentam Paper2D/UMG.

Gera evidência visual e um relatório sem alterar nenhuma arte. A análise é
deliberadamente conservadora: anomalias são registradas para revisão humana;
nenhum frame é apagado ou normalizado automaticamente.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
from collections import deque
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

from paper2d_unit_manifest import ATLAS_COLUMNS, CELL_SIZE, FIELD_ATLASES, UNIT_ATLASES


PROJECT = Path(__file__).resolve().parents[1]
UNIT_ROOT = PROJECT / "Content" / "Art" / "Units"
FIELD_ROOT = PROJECT / "Content" / "Art" / "Fields"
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


def _card_catalog():
    result = {}
    for path in sorted(CARD_ROOT.glob("*_cards.json")):
        payload = json.loads(path.read_text(encoding="utf-8-sig"))
        for card in payload.get("cards", []):
            visual_id = card.get("visual_id")
            if visual_id:
                result[visual_id] = card
    return result


def _sha(path: Path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _alpha_metrics(frame: Image.Image):
    alpha = frame.getchannel("A")
    width, height = frame.size
    pixels = alpha.load()
    occupied = [(x, y) for y in range(height) for x in range(width) if pixels[x, y] >= 16]
    if not occupied:
        return {
            "alpha_pixels": 0,
            "alpha_ratio": 0.0,
            "bbox": None,
            "centroid": [0.0, 0.0],
            "components": [],
            "silhouette": [0.0] * 64,
            "histogram": [0.0] * 48,
        }
    xs = [point[0] for point in occupied]
    ys = [point[1] for point in occupied]
    visited = bytearray(width * height)
    components = []
    for start_x, start_y in occupied:
        start = start_y * width + start_x
        if visited[start]:
            continue
        visited[start] = 1
        queue = deque([(start_x, start_y)])
        area = 0
        min_x = max_x = start_x
        min_y = max_y = start_y
        while queue:
            x, y = queue.popleft()
            area += 1
            min_x, max_x = min(min_x, x), max(max_x, x)
            min_y, max_y = min(min_y, y), max(max_y, y)
            for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if 0 <= nx < width and 0 <= ny < height:
                    index = ny * width + nx
                    if not visited[index] and pixels[nx, ny] >= 16:
                        visited[index] = 1
                        queue.append((nx, ny))
        if area >= 4:
            components.append({"area": area, "bbox": [min_x, min_y, max_x + 1, max_y + 1]})
    components.sort(key=lambda value: value["area"], reverse=True)

    silhouette = []
    for gy in range(8):
        for gx in range(8):
            left, top = gx * width // 8, gy * height // 8
            right, bottom = (gx + 1) * width // 8, (gy + 1) * height // 8
            count = sum(
                1 for y in range(top, bottom) for x in range(left, right)
                if pixels[x, y] >= 16
            )
            silhouette.append(count / max(1, (right - left) * (bottom - top)))

    histogram = [0] * 48
    rgba = frame.load()
    for x, y in occupied:
        r, g, b, _ = rgba[x, y]
        histogram[r // 16] += 1
        histogram[16 + g // 16] += 1
        histogram[32 + b // 16] += 1
    total = max(1, len(occupied) * 3)
    histogram = [value / total for value in histogram]
    return {
        "alpha_pixels": len(occupied),
        "alpha_ratio": len(occupied) / (width * height),
        "bbox": [min(xs), min(ys), max(xs) + 1, max(ys) + 1],
        "centroid": [sum(xs) / len(xs) / width, sum(ys) / len(ys) / height],
        "components": components,
        "silhouette": silhouette,
        "histogram": histogram,
    }


def _cosine(left, right):
    dot = sum(a * b for a, b in zip(left, right))
    magnitude = math.sqrt(sum(a * a for a in left) * sum(b * b for b in right))
    return dot / magnitude if magnitude else 0.0


def _compare_frames(first, second):
    low = min(first["alpha_pixels"], second["alpha_pixels"])
    high = max(first["alpha_pixels"], second["alpha_pixels"])
    ratio = low / high if high else 0.0
    centroid_delta = math.dist(first["centroid"], second["centroid"])
    silhouette = _cosine(first["silhouette"], second["silhouette"])
    histogram = _cosine(first["histogram"], second["histogram"])
    return {
        "alpha_area_ratio": ratio,
        "centroid_delta": centroid_delta,
        "silhouette_similarity": silhouette,
        "histogram_similarity": histogram,
    }


def _fit(frame: Image.Image, size=(132, 132), mirror=False):
    source = ImageOps.mirror(frame) if mirror else frame
    canvas = Image.new("RGBA", size, (15, 22, 29, 255))
    preview = source.copy()
    preview.thumbnail((size[0] - 8, size[1] - 8), Image.Resampling.LANCZOS)
    canvas.alpha_composite(preview, ((size[0] - preview.width) // 2, size[1] - preview.height - 4))
    return canvas


def _draw_unit_sheet(theme, entries, output: Path, phase: str):
    width, row_height = 1900, 164
    image = Image.new("RGBA", (width, 86 + len(entries) * row_height), (18, 25, 33, 255))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width, 86), fill=(31, 43, 55, 255))
    draw.text((24, 14), f"{_THEME(theme)} — unidades — {phase}", font=_font(26, True), fill=(244, 210, 112, 255))
    draw.text((24, 51), "Retrato | Idle 0 | Idle 1 | Walk 0 | Walk 1 | Espelhado | região usada pelo widget | metadados", font=_font(15), fill=(205, 218, 229, 255))
    labels = ("Retrato", "Idle 0", "Idle 1", "Walk 0", "Walk 1", "Mirror", "Widget")
    for row, entry in enumerate(entries):
        top = 86 + row * row_height
        draw.rectangle((0, top, width, top + row_height), fill=(22, 31, 40, 255) if row % 2 == 0 else (27, 37, 47, 255))
        frames = entry["frames"]
        previews = [frames[0], frames[0], frames[1], frames[2], frames[3], frames[0], frames[entry["runtime_frame"]]]
        for column, frame in enumerate(previews):
            x = 12 + column * 150
            image.alpha_composite(_fit(frame, mirror=column == 5), (x, top + 23))
            draw.text((x + 4, top + 4), labels[column], font=_font(11, True), fill=(147, 191, 224, 255))
        meta_x = 1076
        draw.text((meta_x, top + 8), entry["display_name"], font=_font(18, True), fill=(244, 229, 191, 255))
        lines = [
            f"CardId: {entry['card_id']}   VisualId: {entry['visual_id']}",
            f"Textura fonte: {entry['source_name']}   SHA256: {entry['sha256'][:16]}…",
            f"Atlas: {entry['atlas_key']}   SourceRect: {entry['source_rects']}",
            f"Runtime: UTexture2D → FNSVisualRegion → UNSUnitVisualWidget",
            f"Área I0/I1/W0/W1: {' / '.join(str(m['alpha_pixels']) for m in entry['metrics'])}",
            f"Alertas: {', '.join(entry['warnings']) if entry['warnings'] else 'nenhum'}",
        ]
        for index, line in enumerate(lines):
            color = (255, 154, 112, 255) if index == 5 and entry["warnings"] else (188, 204, 216, 255)
            draw.text((meta_x, top + 37 + index * 19), line, font=_font(12), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.convert("RGB").save(output, quality=94)


def _draw_field_sheet(theme, entries, output: Path, phase: str):
    width, row_height = 1650, 226
    image = Image.new("RGBA", (width, 82 + len(entries) * row_height), (18, 25, 33, 255))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width, 82), fill=(31, 43, 55, 255))
    draw.text((24, 13), f"{_THEME(theme)} — Campos — {phase}", font=_font(26, True), fill=(244, 210, 112, 255))
    draw.text((24, 49), "Fonte completa recortada | espelhado diagnóstico | região usada pelo HUD | metadados semânticos", font=_font(15), fill=(205, 218, 229, 255))
    for row, entry in enumerate(entries):
        top = 82 + row * row_height
        draw.rectangle((0, top, width, top + row_height), fill=(22, 31, 40, 255) if row % 2 == 0 else (27, 37, 47, 255))
        for column, mirror in enumerate((False, True, False)):
            preview = _fit(entry["frame"], (210, 190), mirror)
            image.alpha_composite(preview, (14 + column * 228, top + 26))
        draw.text((18, top + 5), "Fonte", font=_font(12, True), fill=(147, 191, 224, 255))
        draw.text((246, top + 5), "Mirror", font=_font(12, True), fill=(147, 191, 224, 255))
        draw.text((474, top + 5), "Widget/HUD", font=_font(12, True), fill=(147, 191, 224, 255))
        meta = entry["metrics"]
        secondary = meta["components"][1]["area"] / meta["components"][0]["area"] if len(meta["components"]) > 1 else 0.0
        lines = [
            entry["display_name"],
            f"CardId: {entry['card_id']}   VisualId: {entry['visual_id']}",
            f"Fonte: {entry['source_name']}   SHA256: {entry['sha256'][:16]}…",
            f"Atlas: {entry['atlas_key']}   SourceRect: {entry['source_rect']}",
            f"Alpha: {meta['alpha_pixels']} px   Componentes: {len(meta['components'])}   2º/1º: {secondary:.3f}",
            f"Alertas: {', '.join(entry['warnings']) if entry['warnings'] else 'nenhum'}",
        ]
        for index, line in enumerate(lines):
            color = (244, 229, 191, 255) if index == 0 else ((255, 154, 112, 255) if index == 5 and entry["warnings"] else (188, 204, 216, 255))
            draw.text((710, top + 17 + index * 31), line, font=_font(17 if index == 0 else 14, index == 0), fill=color)
    output.parent.mkdir(parents=True, exist_ok=True)
    image.convert("RGB").save(output, quality=94)


def _THEME(theme):
    return THEME_TITLES.get(theme, theme)


def audit(output: Path, phase: str):
    cards = _card_catalog()
    units_by_theme = {theme: [] for theme in THEMES}
    fields_by_theme = {theme: [] for theme in THEMES}
    manifest = {"phase": phase, "units": [], "fields": []}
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
                rect = (column * CELL_SIZE, row * CELL_SIZE, (column + 1) * CELL_SIZE, (row + 1) * CELL_SIZE)
                rects.append(rect)
                frame = source.crop(rect)
                frames.append(frame)
                metrics.append(_alpha_metrics(frame))
            warnings = []
            for label, first, second in (("Idle0<->Idle1", metrics[0], metrics[1]), ("Walk0<->Walk1", metrics[2], metrics[3]), ("Idle<->Walk", metrics[0], metrics[2])):
                comparison = _compare_frames(first, second)
                if comparison["alpha_area_ratio"] < 0.65:
                    warnings.append(f"{label}:área={comparison['alpha_area_ratio']:.2f}")
                # O limite amplo de área (0,65) evita falsos positivos entre
                # Idle e Walk. Dentro da mesma animação, porém, uma queda maior
                # que 20% normalmente significa arma/escudo/roupa ausente.
                if label != "Idle<->Walk" and comparison["alpha_area_ratio"] < 0.80:
                    warnings.append(f"{label}:continuidade-equipamento={comparison['alpha_area_ratio']:.2f}")
                if comparison["histogram_similarity"] < 0.72:
                    warnings.append(f"{label}:cor={comparison['histogram_similarity']:.2f}")
                if comparison["silhouette_similarity"] < 0.46:
                    warnings.append(f"{label}:silhueta={comparison['silhouette_similarity']:.2f}")
                if comparison["centroid_delta"] > 0.24:
                    warnings.append(f"{label}:centro={comparison['centroid_delta']:.2f}")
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
                "sprite_assets": [f"S_{visual_id}_{suffix}" for suffix in ("Idle0", "Idle1", "Walk0", "Walk1")],
                "flipbook_assets": [f"FB_{visual_id}_Idle", f"FB_{visual_id}_Walk"],
                "frames": frames,
                "metrics": metrics,
                "runtime_frame": 0,
                "warnings": sorted(set(warnings)),
            }
            units_by_theme[theme].append(entry)
            serializable = {key: value for key, value in entry.items() if key != "frames"}
            manifest["units"].append(serializable)
            findings.extend({"kind": "unit", "visual_id": visual_id, "warning": warning} for warning in entry["warnings"])

    for atlas in FIELD_ATLASES:
        theme = atlas["key"]
        path = FIELD_ROOT.joinpath(*atlas["source_relative"])
        source = Image.open(path).convert("RGBA")
        digest = _sha(path)
        cell_width, cell_height = source.width // atlas["columns"], source.height // atlas["rows"]
        for column, visual_id in enumerate(atlas["ids"]):
            row = atlas["row"]
            rect = (column * cell_width, row * cell_height, (column + 1) * cell_width, (row + 1) * cell_height)
            frame = source.crop(rect)
            metrics = _alpha_metrics(frame)
            warnings = []
            if metrics["components"]:
                largest = metrics["components"][0]["area"]
                for component in metrics["components"][1:]:
                    ratio = component["area"] / largest
                    if ratio >= 0.010:
                        warnings.append(f"fragmento-isolado={ratio:.3f}@{component['bbox']}")
            card = cards.get(visual_id, {})
            entry = {
                "theme": theme,
                "atlas_key": atlas["key"],
                "source_path": str(path.relative_to(PROJECT)).replace("\\", "/"),
                "source_name": path.name,
                "sha256": digest,
                "visual_id": visual_id,
                "card_id": card.get("card_id", visual_id),
                "display_name": card.get("display_name", visual_id),
                "source_rect": rect,
                "texture_asset": f"T_{atlas['key']}_Fields",
                "frame": frame,
                "metrics": metrics,
                "warnings": warnings,
            }
            fields_by_theme[theme].append(entry)
            serializable = {key: value for key, value in entry.items() if key != "frame"}
            manifest["fields"].append(serializable)
            findings.extend({"kind": "field", "visual_id": visual_id, "warning": warning} for warning in warnings)

    for theme in THEMES:
        _draw_unit_sheet(theme, units_by_theme[theme], output / f"{theme}_Units_{phase}.png", phase)
        _draw_field_sheet(theme, fields_by_theme[theme], output / f"{theme}_Fields_{phase}.png", phase)
    report = {
        "phase": phase,
        "summary": {
            "unit_identities": len(manifest["units"]),
            "unit_frames": len(manifest["units"]) * 4,
            "fields": len(manifest["fields"]),
            "warnings": len(findings),
        },
        "findings": findings,
    }
    (output / "SpriteSourceManifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    (output / "SpriteSemanticReport.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print(f"SPRITE_SEMANTIC_AUDIT_COMPLETED phase={phase} units={len(manifest['units'])} frames={len(manifest['units']) * 4} fields={len(manifest['fields'])} warnings={len(findings)} output={output}")
    for finding in findings:
        print(f"SPRITE_SEMANTIC_WARNING kind={finding['kind']} visual_id={finding['visual_id']} {finding['warning']}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--phase", choices=("Before", "After"), required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output = args.output or PROJECT / "Saved" / "SpriteAudit" / args.phase
    audit(output.resolve(), args.phase)


if __name__ == "__main__":
    main()
