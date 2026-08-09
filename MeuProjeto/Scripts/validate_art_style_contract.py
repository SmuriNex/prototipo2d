"""Validador técnico não destrutivo do contrato de arte 2D.

Ele protege convenções que ajudam a manter uma linguagem visual única, mas não
substitui a revisão humana de estilo. Não grava, converte nem altera arquivos.
"""

from __future__ import annotations

import argparse
import json
import math
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable

from PIL import Image, UnidentifiedImageError


PROJECT_ROOT = Path(__file__).resolve().parents[1]
WORKSPACE_ROOT = PROJECT_ROOT.parent
UNIT_CELL = 320
UNIT_COLUMNS = 4
FIELD_SIZE = (1664, 512)
ARENA_ASPECT = 16 / 9
ARENA_ASPECT_TOLERANCE = 0.08


@dataclass(frozen=True)
class AssetRequest:
    kind: str
    raw_path: str


def resolve_path(raw_path: str) -> Path:
    """Aceita caminhos relativos ao diretório atual, projeto ou workspace."""
    supplied = Path(raw_path).expanduser()
    candidates = (supplied, PROJECT_ROOT / supplied, WORKSPACE_ROOT / supplied)
    for candidate in candidates:
        if candidate.exists():
            return candidate.resolve()
    return supplied.resolve()


def parse_size(value: str) -> tuple[int, int]:
    normalized = value.lower().replace(" ", "")
    if "x" not in normalized:
        raise argparse.ArgumentTypeError("Use LARGURAxALTURA, por exemplo 1672x941.")
    width, height = normalized.split("x", 1)
    try:
        parsed = (int(width), int(height))
    except ValueError as exc:
        raise argparse.ArgumentTypeError("Dimensões devem ser inteiros positivos.") from exc
    if parsed[0] <= 0 or parsed[1] <= 0:
        raise argparse.ArgumentTypeError("Dimensões devem ser maiores que zero.")
    return parsed


def parse_expected_size(value: str) -> tuple[str, tuple[int, int]]:
    if "=" not in value:
        raise argparse.ArgumentTypeError("Use CAMINHO=LARGURAxALTURA.")
    raw_path, raw_size = value.rsplit("=", 1)
    return str(resolve_path(raw_path)), parse_size(raw_size)


def load_manifest(manifest_path: str | None) -> dict[str, dict[str, Any]]:
    """Lê um manifest opcional de referências aprovadas.

    Formatos aceitos:
    {"assets": [{"path": "Content/...png", "reference": "...", "size": "1280x1920"}]}
    ou {"assets": {"Content/...png": {"reference": "...", "size": [1280, 1920]}}}
    """
    if not manifest_path:
        return {}
    path = resolve_path(manifest_path)
    if not path.is_file():
        raise ValueError(f"Manifest não encontrado: {path}")
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"Manifest inválido: {path}: {exc}") from exc

    entries = payload.get("assets", payload)
    result: dict[str, dict[str, Any]] = {}
    if isinstance(entries, dict):
        iterator: Iterable[tuple[str, Any]] = entries.items()
    elif isinstance(entries, list):
        iterator = ((str(item.get("path", "")), item) for item in entries if isinstance(item, dict))
    else:
        raise ValueError("Manifest precisa conter 'assets' como lista ou objeto.")

    for raw_asset_path, record in iterator:
        if not raw_asset_path or not isinstance(record, dict):
            continue
        if not str(record.get("reference", "")).strip():
            continue
        result[str(resolve_path(raw_asset_path))] = record
    return result


def average_rgb(pixels: Iterable[tuple[int, int, int, int]]) -> tuple[float, float, float]:
    values = list(pixels)
    if not values:
        return (0.0, 0.0, 0.0)
    return tuple(sum(pixel[index] for pixel in values) / len(values) for index in range(3))


def luminance(color: tuple[float, float, float]) -> float:
    return 0.2126 * color[0] + 0.7152 * color[1] + 0.0722 * color[2]


def image_metrics(image: Image.Image) -> dict[str, float]:
    rgba = image.convert("RGBA")
    width, height = rgba.size
    sample_step = max(1, int(math.sqrt((width * height) / 65536)))
    samples = [rgba.getpixel((x, y)) for y in range(0, height, sample_step) for x in range(0, width, sample_step)]
    total = max(1, len(samples))
    transparent = sum(pixel[3] <= 8 for pixel in samples)
    opaque = sum(pixel[3] >= 247 for pixel in samples)
    chroma = sum(
        (pixel[1] > 180 and pixel[0] < 90 and pixel[2] < 90)
        or (pixel[0] > 180 and pixel[1] < 90 and pixel[2] > 180)
        for pixel in samples
    )
    patch_size = max(1, min(width, height) // 24)
    corners = []
    for origin_x, origin_y in ((0, 0), (width - patch_size, 0), (0, height - patch_size), (width - patch_size, height - patch_size)):
        patch = [
            rgba.getpixel((x, y))
            for y in range(origin_y, origin_y + patch_size, max(1, patch_size // 8))
            for x in range(origin_x, origin_x + patch_size, max(1, patch_size // 8))
        ]
        corners.append(average_rgb(patch))
    corner_luminances = [luminance(corner) for corner in corners]
    return {
        "transparent_ratio": transparent / total,
        "opaque_ratio": opaque / total,
        "chroma_ratio": chroma / total,
        "corner_luminance_span": max(corner_luminances) - min(corner_luminances),
        "corner_luminance_mean": sum(corner_luminances) / len(corner_luminances),
    }


def expected_size_for(kind: str, size: tuple[int, int], explicit: tuple[int, int] | None, manifest: dict[str, Any] | None) -> tuple[bool, str]:
    if explicit:
        return size == explicit, f"explicit={explicit[0]}x{explicit[1]}"
    manifest_size = (manifest or {}).get("size")
    if manifest_size:
        if isinstance(manifest_size, str):
            expected = parse_size(manifest_size)
        elif isinstance(manifest_size, (list, tuple)) and len(manifest_size) == 2:
            expected = (int(manifest_size[0]), int(manifest_size[1]))
        else:
            return False, "manifest-size-invalid"
        return size == expected, f"manifest={expected[0]}x{expected[1]}"
    width, height = size
    if kind == "unit":
        valid = width == UNIT_COLUMNS * UNIT_CELL and height >= UNIT_CELL and height % UNIT_CELL == 0
        return valid, f"unit-grid={UNIT_COLUMNS * UNIT_CELL}x(N*{UNIT_CELL})"
    if kind == "field":
        return size == FIELD_SIZE, f"field-grid={FIELD_SIZE[0]}x{FIELD_SIZE[1]}"
    aspect = width / height if height else 0
    valid = width >= 960 and height >= 540 and abs(aspect - ARENA_ASPECT) <= ARENA_ASPECT_TOLERANCE
    return valid, f"arena=landscape-16:9±{ARENA_ASPECT_TOLERANCE:.2f}, min=960x540"


def validate_asset(request: AssetRequest, explicit_sizes: dict[str, tuple[int, int]], manifest: dict[str, dict[str, Any]]) -> list[str]:
    path = resolve_path(request.raw_path)
    errors: list[str] = []
    if not path.is_file():
        return [f"ASSET_NOT_FOUND kind={request.kind} path={path}"]
    if path.suffix.lower() != ".png":
        return [f"ASSET_NOT_PNG kind={request.kind} path={path}"]

    try:
        with Image.open(path) as opened:
            opened.load()
            image = opened.copy()
    except (OSError, UnidentifiedImageError) as exc:
        return [f"ASSET_UNREADABLE kind={request.kind} path={path} error={exc}"]

    manifest_record = manifest.get(str(path))
    style_locked = "stylelocked" in path.stem.casefold()
    has_reference = bool(manifest_record)
    mode = image.mode
    size = image.size
    metrics = image_metrics(image)
    explicit = explicit_sizes.get(str(path))
    dimensions_ok, expected_label = expected_size_for(request.kind, size, explicit, manifest_record)

    print(
        "ART_STYLE_ASSET "
        f"kind={request.kind} path={path} mode={mode} size={size[0]}x{size[1]} "
        f"styleLocked={str(style_locked).lower()} manifestReference={str(has_reference).lower()} "
        f"transparent={metrics['transparent_ratio']:.3f} opaque={metrics['opaque_ratio']:.3f} "
        f"chroma={metrics['chroma_ratio']:.3f}"
    )
    print(f"ART_STYLE_DIMENSION expected={expected_label} passed={str(dimensions_ok).lower()}")

    if not (style_locked or has_reference):
        errors.append(
            f"STYLE_LOCK_MISSING path={path.name} reason=use-StyleLocked-name-or-approved-reference-manifest"
        )
    if not dimensions_ok:
        errors.append(f"DIMENSION_INVALID kind={request.kind} actual={size[0]}x{size[1]} expected={expected_label}")
    if metrics["chroma_ratio"] > 0.20:
        errors.append(f"CHROMA_KEY_DOMINANT path={path.name} ratio={metrics['chroma_ratio']:.3f}")

    if request.kind in {"unit", "field"}:
        if mode != "RGBA":
            errors.append(f"RGBA_REQUIRED kind={request.kind} mode={mode}")
        if metrics["transparent_ratio"] <= 0.005:
            errors.append(f"ALPHA_REQUIRED kind={request.kind} transparent={metrics['transparent_ratio']:.3f}")
        if metrics["opaque_ratio"] <= 0.001:
            errors.append(f"OPAQUE_CONTENT_MISSING kind={request.kind}")
    else:
        # Cenário pode ser RGB/RGBA, mas não pode depender de chroma-key nem ter
        # uma borda inviável (preta total, branca total ou invisível) como fundo.
        plausible = (
            metrics["chroma_ratio"] <= 0.20
            and 2.0 < metrics["corner_luminance_mean"] < 253.0
            and metrics["corner_luminance_span"] < 220.0
        )
        print(
            "ART_STYLE_ARENA_BACKGROUND "
            f"plausible={str(plausible).lower()} meanLum={metrics['corner_luminance_mean']:.1f} "
            f"spanLum={metrics['corner_luminance_span']:.1f}"
        )
        if not plausible:
            errors.append(f"ARENA_BACKGROUND_IMPLAUSIBLE path={path.name}")
    return errors


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Checagem técnica não destrutiva do contrato de arte 2D."
    )
    parser.add_argument("paths", nargs="*", help="Assets com tipo detectado pelo caminho/nome.")
    parser.add_argument("--unit-atlas", action="append", default=[], metavar="PNG")
    parser.add_argument("--field-atlas", action="append", default=[], metavar="PNG")
    parser.add_argument("--arena", action="append", default=[], metavar="PNG")
    parser.add_argument(
        "--reference-manifest",
        help="JSON opcional que aprova um arquivo por referência e pode fixar dimensão.",
    )
    parser.add_argument(
        "--expected-size",
        action="append",
        default=[],
        type=parse_expected_size,
        metavar="PNG=LARGURAxALTURA",
        help="Exige dimensão exata para um asset específico; pode ser repetido.",
    )
    return parser


def infer_kind(raw_path: str) -> str:
    lowered = raw_path.casefold().replace("\\", "/")
    if "/fields/" in lowered or "field" in lowered:
        return "field"
    if "/board/" in lowered or "arena" in lowered:
        return "arena"
    return "unit"


def main() -> int:
    parser = build_parser()
    args = parser.parse_args()
    requests = [AssetRequest("unit", path) for path in args.unit_atlas]
    requests += [AssetRequest("field", path) for path in args.field_atlas]
    requests += [AssetRequest("arena", path) for path in args.arena]
    requests += [AssetRequest(infer_kind(path), path) for path in args.paths]
    if not requests:
        parser.error("Informe ao menos um --unit-atlas, --field-atlas, --arena ou caminho.")

    try:
        manifest = load_manifest(args.reference_manifest)
    except ValueError as exc:
        print(f"ART_STYLE_CONTRACT_ERROR {exc}")
        return 31
    explicit_sizes = dict(args.expected_size)
    errors: list[str] = []
    for request in requests:
        errors.extend(validate_asset(request, explicit_sizes, manifest))

    print(
        "ART_STYLE_HUMAN_REVIEW_REQUIRED: validação automática não mede semelhança "
        "de traço, nível de detalhe, perspectiva ou paleta; compare com referências aprovadas."
    )
    if errors:
        print(f"ART_STYLE_CONTRACT_FAILED assets={len(requests)} errors={len(errors)}")
        for error in errors:
            print(f"ART_STYLE_ERROR {error}")
        return 31
    print(f"ART_STYLE_CONTRACT_SUCCESS assets={len(requests)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
