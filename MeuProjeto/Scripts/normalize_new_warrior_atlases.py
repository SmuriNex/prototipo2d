"""Normaliza as folhas aprovadas para atlas 4x5 com padding real."""

from pathlib import Path
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
CELL = 320
MAX_W = 252
MAX_H = 270
BOTTOM = 24

SHEETS = (
    (ROOT.parent / "Docs/ArtReferences/Pharaoh_NewWarriors_Transparent_V2.png",
     ROOT / "Content/Art/Units/Pharaoh/Units_Pharaoh_NewWarriors_Isolated_V2.png"),
    (ROOT.parent / "Docs/ArtReferences/Steam_NewWarriors_Transparent_V2.png",
     ROOT / "Content/Art/Units/Steam/Units_Steam_NewWarriors_Isolated_V2.png"),
)


def normalize(source: Path, destination: Path):
    image = Image.open(source).convert("RGBA")
    atlas = Image.new("RGBA", (CELL * 4, CELL * 5), (0, 0, 0, 0))
    for row in range(5):
        y0 = round(row * image.height / 5)
        y1 = round((row + 1) * image.height / 5)
        for col in range(4):
            x0 = round(col * image.width / 4)
            x1 = round((col + 1) * image.width / 4)
            crop = image.crop((x0, y0, x1, y1))
            bbox = crop.getchannel("A").getbbox()
            if not bbox:
                raise RuntimeError(f"Célula vazia row={row} col={col} em {source.name}")
            crop = crop.crop(bbox)
            scale = min(MAX_W / crop.width, MAX_H / crop.height, 1.35)
            size = (max(1, round(crop.width * scale)), max(1, round(crop.height * scale)))
            crop = crop.resize(size, Image.Resampling.LANCZOS)
            dx = col * CELL + (CELL - crop.width) // 2
            dy = row * CELL + CELL - BOTTOM - crop.height
            atlas.alpha_composite(crop, (dx, dy))
            print(f"CELL_AUDIT {destination.stem} row={row} col={col} size={crop.width}x{crop.height} offset={dx-col*CELL},{dy-row*CELL}")

    alpha = atlas.getchannel("A")
    for row in range(5):
        for col in range(4):
            cell = alpha.crop((col * CELL, row * CELL, (col + 1) * CELL, (row + 1) * CELL))
            border = 20
            if (cell.crop((0, 0, CELL, border)).getbbox() or \
               cell.crop((0, CELL - border, CELL, CELL)).getbbox() or \
               cell.crop((0, 0, border, CELL)).getbbox() or \
               cell.crop((CELL - border, 0, CELL, CELL)).getbbox()):
                raise RuntimeError(f"Padding inválido row={row} col={col} em {destination.name}")
    opaque = [pixel for pixel in atlas.getdata() if pixel[3] > 128]
    fringe = sum(1 for r, g, b, _ in opaque if r > 150 and b > 150 and g < 80)
    if fringe > len(opaque) * 0.002:
        raise RuntimeError(f"Franja magenta excessiva: {fringe}/{len(opaque)}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(destination, optimize=True)
    print(f"NEW_WARRIOR_NORMALIZE_SUCCESS: {destination.name} Size={atlas.width}x{atlas.height} Cells=20 Fringe={fringe}")


if __name__ == "__main__":
    for source_path, destination_path in SHEETS:
        normalize(source_path, destination_path)
