"""Reempacota os atlas de unidades sem permitir que uma pose invada outra.

Os PNGs V1 possuem 24 personagens conectados (4 poses x 6 unidades), mas a arte
atravessa as celulas nominais de 256 px. Este utilitario encontra os 24 componentes
conectados completos no atlas, atribui cada um a sua pose e o copia para uma celula
de 320 px com padding transparente real. Os fontes V1 nunca sao sobrescritos.
"""

from collections import deque
from pathlib import Path
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
SOURCES = (
    ROOT / "Content/Art/Units/Pharaoh/Units_Pharaoh_Animation_V1.png",
    ROOT / "Content/Art/Units/Steam/Units_Steam_Animation_V1.png",
)
SOURCE_CELL = 256
OUTPUT_CELL = 320
PADDING = 24


def connected_components(image: Image.Image):
    alpha = image.getchannel("A")
    width, height = image.size
    pixels = alpha.load()
    seen = bytearray(width * height)
    components = []
    for y in range(height):
        for x in range(width):
            index = y * width + x
            if seen[index] or pixels[x, y] == 0:
                continue
            stack = [(x, y)]
            seen[index] = 1
            points = []
            while stack:
                px, py = stack.pop()
                points.append((px, py))
                for nx, ny in ((px - 1, py), (px + 1, py), (px, py - 1), (px, py + 1)):
                    if 0 <= nx < width and 0 <= ny < height:
                        neighbor = ny * width + nx
                        if not seen[neighbor] and pixels[nx, ny] != 0:
                            seen[neighbor] = 1
                            stack.append((nx, ny))
            if len(points) >= 5000:
                components.append(points)
    return components


def repack(source: Path):
    image = Image.open(source).convert("RGBA")
    components = connected_components(image)
    if len(components) != 24:
        raise RuntimeError(f"{source.name}: esperado 24 personagens, encontrado {len(components)}")
    output = Image.new("RGBA", (OUTPUT_CELL * 4, OUTPUT_CELL * 6), (0, 0, 0, 0))
    audit = []
    occupied = set()
    for points in components:
        min_x = min(point[0] for point in points)
        max_x = max(point[0] for point in points) + 1
        min_y = min(point[1] for point in points)
        max_y = max(point[1] for point in points) + 1
        center_x = (min_x + max_x) * 0.5
        center_y = (min_y + max_y) * 0.5
        column = max(0, min(3, int(center_x // SOURCE_CELL)))
        row = max(0, min(5, int(center_y // SOURCE_CELL)))
        if (column, row) in occupied:
            raise RuntimeError(f"{source.name}: dois componentes atribuidos a ({column},{row})")
        occupied.add((column, row))
        width, height = max_x - min_x, max_y - min_y
        if width > OUTPUT_CELL - 2 * PADDING or height > OUTPUT_CELL - 2 * PADDING:
            raise RuntimeError(f"{source.name}: pose {column},{row} excede area segura: {width}x{height}")
        crop = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        source_pixels = image.load()
        crop_pixels = crop.load()
        for px, py in points:
            crop_pixels[px - min_x, py - min_y] = source_pixels[px, py]
        destination_x = column * OUTPUT_CELL + (OUTPUT_CELL - width) // 2
        destination_y = row * OUTPUT_CELL + OUTPUT_CELL - PADDING - height
        output.alpha_composite(crop, (destination_x, destination_y))
        crossed_x = min_x < column * SOURCE_CELL or max_x > (column + 1) * SOURCE_CELL
        crossed_y = min_y < row * SOURCE_CELL or max_y > (row + 1) * SOURCE_CELL
        audit.append((row, column, min_x, min_y, max_x, max_y, crossed_x, crossed_y))
    destination = source.with_name(source.stem.replace("_V1", "_Isolated_V2") + ".png")
    output.save(destination, optimize=True)
    print(f"REPACK_SUCCESS {source.name} -> {destination.name} components=24 cell=320 padding={PADDING}")
    for item in sorted(audit):
        print("POSE_AUDIT row=%d col=%d old=(%d,%d)-(%d,%d) crossedX=%s crossedY=%s" % item)


def repack_fields():
    source = ROOT / "Content/Art/Fields/Fields_All.png"
    image = Image.open(source).convert("RGBA")
    components = connected_components(image)
    if len(components) != 8:
        raise RuntimeError(f"{source.name}: esperado 8 campos, encontrado {len(components)}")
    cell_w, cell_h = 416, 512
    source_w, source_h = 384, 512
    output = Image.new("RGBA", (cell_w * 4, cell_h * 2), (0, 0, 0, 0))
    occupied = set()
    for points in components:
        min_x, max_x = min(x for x, _ in points), max(x for x, _ in points) + 1
        min_y, max_y = min(y for _, y in points), max(y for _, y in points) + 1
        column = max(0, min(3, int(((min_x + max_x) * 0.5) // source_w)))
        row = max(0, min(1, int(((min_y + max_y) * 0.5) // source_h)))
        if (column, row) in occupied:
            raise RuntimeError(f"campo duplicado em {column},{row}")
        occupied.add((column, row))
        width, height = max_x - min_x, max_y - min_y
        if width > cell_w - 48 or height > cell_h - 48:
            raise RuntimeError(f"campo {column},{row} excede area segura: {width}x{height}")
        crop = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        src, dst = image.load(), crop.load()
        for px, py in points:
            dst[px - min_x, py - min_y] = src[px, py]
        dx = column * cell_w + (cell_w - width) // 2
        dy = row * cell_h + (cell_h - height) // 2
        output.alpha_composite(crop, (dx, dy))
        print(f"FIELD_AUDIT row={row} col={column} old=({min_x},{min_y})-({max_x},{max_y})")
    destination = source.with_name("Fields_All_Isolated_V2.png")
    output.save(destination, optimize=True)
    print(f"REPACK_SUCCESS {source.name} -> {destination.name} components=8 cell={cell_w}x{cell_h} padding>=24")


if __name__ == "__main__":
    for source_path in SOURCES:
        repack(source_path)
    repack_fields()
