"""Monta o atlas runtime da Máfia dos Ratos a partir de quatro folhas aprovadas.

Cada fonte possui quatro Guerreiros nas linhas e as poses Idle A, Idle B,
Walk A e Walk B nas colunas. O processo não redesenha a arte: apenas recorta,
normaliza o padding e concatena as 16 identidades em uma grade 4 x 16.
"""

from __future__ import annotations

import hashlib
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
ART_ROOT = ROOT / "Content" / "Art" / "Units" / "PowerfulFamily"
CELL = 320
COLUMNS = 4
ROWS_PER_BATCH = 4
OUTPUT_ROWS = 16
SAFE_PADDING = 24

BATCHES = tuple(
    ART_ROOT / f"RatAtlas_Batch{index:02d}_RGBA_V2.png"
    for index in range(1, 5)
)
OUTPUT = ART_ROOT / "Units_PowerfulFamily_Rats_Animation_StyleLocked_V2.png"

UNIT_IDS = (
    "unit_powerful_family_base_soldier",
    "powerful_family_don",
    "powerful_family_bodyguard",
    "powerful_family_giant",
    "powerful_family_caporegime",
    "powerful_family_executor",
    "powerful_family_alley_brawler",
    "powerful_family_infiltrator",
    "powerful_family_shadow_rat",
    "powerful_family_professional_killer",
    "powerful_family_medic",
    "powerful_family_loan_shark",
    "powerful_family_consigliere",
    "powerful_family_gunslinger",
    "powerful_family_shotgunner",
    "powerful_family_dock_gunner",
)


def _bounds(index: int, divisions: int, extent: int) -> tuple[int, int]:
    return round(index * extent / divisions), round((index + 1) * extent / divisions)


def _clean_alpha(image: Image.Image) -> Image.Image:
    rgba = image.convert("RGBA")
    pixels = rgba.load()
    width, height = rgba.size
    for y in range(height):
        for x in range(width):
            red, green, blue, alpha = pixels[x, y]
            if alpha <= 8:
                pixels[x, y] = (0, 0, 0, 0)
    return rgba


def _load_frames() -> list[list[Image.Image]]:
    rows: list[list[Image.Image]] = []
    for source in BATCHES:
        if not source.exists():
            raise RuntimeError(f"Fonte ausente: {source}")
        image = _clean_alpha(Image.open(source))
        width, height = image.size
        if width < 512 or height < 512:
            raise RuntimeError(f"Fonte pequena demais: {source.name} {width}x{height}")
        for row in range(ROWS_PER_BATCH):
            top, bottom = _bounds(row, ROWS_PER_BATCH, height)
            row_frames: list[Image.Image] = []
            for column in range(COLUMNS):
                left, right = _bounds(column, COLUMNS, width)
                frame = image.crop((left, top, right, bottom))
                bbox = frame.getchannel("A").getbbox()
                if bbox is None:
                    raise RuntimeError(
                        f"Célula vazia: {source.name} linha={row} coluna={column}"
                    )
                row_frames.append(frame.crop(bbox))
            rows.append(row_frames)
    if len(rows) != OUTPUT_ROWS:
        raise RuntimeError(f"Esperadas {OUTPUT_ROWS} identidades; encontradas {len(rows)}")
    return rows


def _global_scale(rows: list[list[Image.Image]]) -> float:
    max_width = max(frame.width for row in rows for frame in row)
    max_height = max(frame.height for row in rows for frame in row)
    safe = CELL - SAFE_PADDING * 2
    return min(safe / max_width, safe / max_height)


def _compose(rows: list[list[Image.Image]]) -> Image.Image:
    scale = _global_scale(rows)
    atlas = Image.new("RGBA", (CELL * COLUMNS, CELL * OUTPUT_ROWS), (0, 0, 0, 0))
    baseline = CELL - SAFE_PADDING
    for row_index, row in enumerate(rows):
        for column, frame in enumerate(row):
            resized = frame.resize(
                (
                    max(1, round(frame.width * scale)),
                    max(1, round(frame.height * scale)),
                ),
                Image.Resampling.LANCZOS,
            )
            x = column * CELL + (CELL - resized.width) // 2
            y = row_index * CELL + baseline - resized.height
            atlas.alpha_composite(resized, (x, y))
    return atlas


def _validate(atlas: Image.Image) -> None:
    if atlas.size != (CELL * COLUMNS, CELL * OUTPUT_ROWS):
        raise RuntimeError(f"Atlas com tamanho inválido: {atlas.size}")
    all_hashes: set[str] = set()
    for row, unit_id in enumerate(UNIT_IDS):
        row_hashes: set[str] = set()
        for column in range(COLUMNS):
            rect = (column * CELL, row * CELL, (column + 1) * CELL, (row + 1) * CELL)
            frame = atlas.crop(rect)
            bbox = frame.getchannel("A").getbbox()
            if bbox is None:
                raise RuntimeError(f"Frame vazio: {unit_id} pose={column}")
            left, top, right, bottom = bbox
            padding = (left, top, CELL - right, CELL - bottom)
            if min(padding) < SAFE_PADDING - 2:
                raise RuntimeError(
                    f"Padding inseguro: {unit_id} pose={column} padding={padding}"
                )
            digest = hashlib.sha256(frame.tobytes()).hexdigest()
            row_hashes.add(digest)
            all_hashes.add(digest)
            print(
                f"RAT_ATLAS_FRAME unit={unit_id} pose={column} "
                f"bounds={bbox} padding={padding}"
            )
        if len(row_hashes) != COLUMNS:
            raise RuntimeError(f"Poses duplicadas: {unit_id} unique={len(row_hashes)}")
    if len(all_hashes) != OUTPUT_ROWS * COLUMNS:
        raise RuntimeError(f"Frames globais duplicados: unique={len(all_hashes)}")


def main() -> None:
    rows = _load_frames()
    atlas = _compose(rows)
    _validate(atlas)
    atlas.save(OUTPUT, optimize=True)
    alpha = atlas.getchannel("A")
    print(
        "POWERFUL_FAMILY_RAT_ATLAS_SUCCESS: "
        f"output={OUTPUT} size={atlas.width}x{atlas.height} "
        f"units={len(UNIT_IDS)} frames={len(UNIT_IDS) * COLUMNS} "
        f"alpha={alpha.getextrema()} cell={CELL} padding>={SAFE_PADDING - 2}"
    )


if __name__ == "__main__":
    main()
