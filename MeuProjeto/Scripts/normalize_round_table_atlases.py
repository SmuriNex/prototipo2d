"""Normaliza os artefatos da Távola em atlas previsíveis para UMG/Paper2D.

As fontes de arte são geradas em folhas livres, porém o runtime exige células
quadradas 4xN com padding físico. Este utilitário não redesenha arte: ele só
remove espaços mortos, preserva a proporção e empacota cada pose/estrutura.
"""

from pathlib import Path
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
REFERENCE_ROOT = ROOT.parent / "Docs" / "ArtReferences"
UNIT_CELL = 320
UNIT_PADDING = 24
FIELD_W = 416
FIELD_H = 512
FIELD_PADDING = 24

UNIT_SHEETS = (
    (REFERENCE_ROOT / "RoundTable_Animation_A_StyleLocked_Transparent_V3.png",
     ROOT / "Content" / "Art" / "Units" / "RoundTable" /
     "Units_RoundTable_Animation_StyleLocked_V3.png", 6),
    (REFERENCE_ROOT / "RoundTable_Animation_B_StyleLocked_Transparent_V3.png",
     ROOT / "Content" / "Art" / "Units" / "RoundTable" /
     "Units_RoundTable_NewWarriors_StyleLocked_V3.png", 5),
)

FIELD_SOURCE = REFERENCE_ROOT / "RoundTable_Fields_StyleLocked_Transparent_V3.png"
FIELD_DESTINATION = ROOT / "Content" / "Art" / "Fields" / "RoundTable" / \
    "Fields_RoundTable_StyleLocked_V3.png"


def _connected_components(image: Image.Image):
    """Retorna as poses inteiras, mesmo quando uma lança cruza a célula nominal."""
    alpha = image.getchannel("A")
    width, height = image.size
    pixels = alpha.load()
    seen = bytearray(width * height)
    components = []
    for y in range(height):
        for x in range(width):
            index = y * width + x
            if seen[index] or pixels[x, y] <= 12:
                continue
            stack = [(x, y)]
            seen[index] = 1
            points = []
            while stack:
                px, py = stack.pop()
                points.append((px, py))
                for nx, ny in ((px - 1, py), (px + 1, py), (px, py - 1), (px, py + 1)):
                    if 0 <= nx < width and 0 <= ny < height:
                        neighbour = ny * width + nx
                        if not seen[neighbour] and pixels[nx, ny] > 12:
                            seen[neighbour] = 1
                            stack.append((nx, ny))
            if len(points) >= 100:
                components.append(points)
    return components


def _component_sprite(image: Image.Image, points):
    min_x = min(x for x, _ in points)
    max_x = max(x for x, _ in points) + 1
    min_y = min(y for _, y in points)
    max_y = max(y for _, y in points) + 1
    sprite = Image.new("RGBA", (max_x - min_x, max_y - min_y), (0, 0, 0, 0))
    source = image.load()
    destination = sprite.load()
    for x, y in points:
        destination[x - min_x, y - min_y] = source[x, y]
    return sprite, (min_x, min_y, max_x, max_y)


def _trimmed_grid_cell(image: Image.Image, col: int, row: int, columns: int, rows: int):
    """Campos podem ter faíscas desconectadas; mantenha-as no seu retângulo."""
    left = round(col * image.width / columns)
    top = round(row * image.height / rows)
    right = round((col + 1) * image.width / columns)
    bottom = round((row + 1) * image.height / rows)
    cell = image.crop((left, top, right, bottom))
    bbox = cell.getchannel("A").getbbox()
    if not bbox:
        raise RuntimeError(f"Campo vazio col={col}")
    return cell.crop(bbox)


def _map_components(image: Image.Image, columns: int, rows: int):
    entries = []
    for points in _connected_components(image):
        sprite, bounds = _component_sprite(image, points)
        min_x, min_y, max_x, max_y = bounds
        entries.append(((min_x + max_x) * 0.5, (min_y + max_y) * 0.5, sprite))
    if len(entries) != columns * rows:
        raise RuntimeError(f"Esperadas {columns * rows} poses, encontradas {len(entries)}")
    # Geradores de imagem podem reservar margem extra no rodapé e deslocar uma
    # linha inteira. Ordenar as poses em grupos de quatro preserva a semântica
    # da folha sem cortar uma lança ou escudo que atravesse a célula nominal.
    entries.sort(key=lambda item: (item[1], item[0]))
    cells = {}
    for row in range(rows):
        row_entries = sorted(entries[row * columns:(row + 1) * columns], key=lambda item: item[0])
        for col, (_, _, sprite) in enumerate(row_entries):
            cells[(col, row)] = sprite
    return cells


def _assert_padding(image: Image.Image, width: int, height: int, columns: int, rows: int,
                    edge: int, label: str):
    alpha = image.getchannel("A")
    for row in range(rows):
        for col in range(columns):
            left, top = col * width, row * height
            cell = alpha.crop((left, top, left + width, top + height))
            strips = (
                cell.crop((0, 0, width, edge)),
                cell.crop((0, height - edge, width, height)),
                cell.crop((0, 0, edge, height)),
                cell.crop((width - edge, 0, width, height)),
            )
            if any(strip.getbbox() for strip in strips):
                raise RuntimeError(f"Padding inválido {label} row={row} col={col}")


def normalize_units(source: Path, destination: Path, rows: int):
    image = Image.open(source).convert("RGBA")
    atlas = Image.new("RGBA", (UNIT_CELL * 4, UNIT_CELL * rows), (0, 0, 0, 0))
    cells = _map_components(image, 4, rows)
    for row in range(rows):
        for col in range(4):
            sprite = cells[(col, row)]
            scale = min(252 / sprite.width, 270 / sprite.height, 1.35)
            size = (max(1, round(sprite.width * scale)), max(1, round(sprite.height * scale)))
            sprite = sprite.resize(size, Image.Resampling.LANCZOS)
            dx = col * UNIT_CELL + (UNIT_CELL - sprite.width) // 2
            dy = row * UNIT_CELL + UNIT_CELL - UNIT_PADDING - sprite.height
            atlas.alpha_composite(sprite, (dx, dy))
            print(f"ROUND_TABLE_UNIT_CELL row={row} col={col} size={sprite.width}x{sprite.height}")
    _assert_padding(atlas, UNIT_CELL, UNIT_CELL, 4, rows, 20, destination.name)
    destination.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(destination, optimize=True)
    print(f"ROUND_TABLE_UNIT_ATLAS_SUCCESS {destination.name} size={atlas.width}x{atlas.height}")


def normalize_fields():
    image = Image.open(FIELD_SOURCE).convert("RGBA")
    atlas = Image.new("RGBA", (FIELD_W * 4, FIELD_H), (0, 0, 0, 0))
    for col in range(4):
        sprite = _trimmed_grid_cell(image, col, 0, 4, 1)
        scale = min(340 / sprite.width, 410 / sprite.height, 1.35)
        size = (max(1, round(sprite.width * scale)), max(1, round(sprite.height * scale)))
        sprite = sprite.resize(size, Image.Resampling.LANCZOS)
        dx = col * FIELD_W + (FIELD_W - sprite.width) // 2
        dy = (FIELD_H - sprite.height) // 2
        atlas.alpha_composite(sprite, (dx, dy))
        print(f"ROUND_TABLE_FIELD_CELL col={col} size={sprite.width}x{sprite.height}")
    _assert_padding(atlas, FIELD_W, FIELD_H, 4, 1, 20, FIELD_DESTINATION.name)
    FIELD_DESTINATION.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(FIELD_DESTINATION, optimize=True)
    print(f"ROUND_TABLE_FIELD_ATLAS_SUCCESS {FIELD_DESTINATION.name} size={atlas.width}x{atlas.height}")


if __name__ == "__main__":
    for source_path, destination_path, row_count in UNIT_SHEETS:
        normalize_units(source_path, destination_path, row_count)
    normalize_fields()
