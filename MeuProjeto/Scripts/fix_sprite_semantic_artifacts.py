"""Cria atlases StyleLocked versionados a partir de achados já revisados.

O script nunca sobrescreve uma fonte aprovada. A auditoria é genérica; esta
etapa contém apenas decisões humanas explícitas sobre quais achados são defeito
e quais componentes (por exemplo os brilhos de Excalibur) são intencionais.
"""

from collections import deque
from pathlib import Path

from PIL import Image


PROJECT = Path(__file__).resolve().parents[1]


def connected_components(alpha, threshold=16):
    width, height = alpha.size
    pixels = alpha.load()
    visited = bytearray(width * height)
    result = []
    for y in range(height):
        for x in range(width):
            index = y * width + x
            if visited[index] or pixels[x, y] < threshold:
                continue
            visited[index] = 1
            queue = deque([(x, y)])
            points = []
            while queue:
                px, py = queue.popleft()
                points.append((px, py))
                for nx, ny in ((px - 1, py), (px + 1, py), (px, py - 1), (px, py + 1)):
                    if 0 <= nx < width and 0 <= ny < height:
                        target = ny * width + nx
                        if not visited[target] and pixels[nx, ny] >= threshold:
                            visited[target] = 1
                            queue.append((nx, ny))
            result.append(points)
    return sorted(result, key=len, reverse=True)


def correct_steam_soldier():
    source = PROJECT / "Content/Art/Units/Steam/Units_Steam_Animation_Isolated_V2.png"
    target = PROJECT / "Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png"
    atlas = Image.open(source).convert("RGBA")
    if atlas.size != (1280, 1920):
        raise ValueError(f"unexpected Steam atlas size: {atlas.size}")

    # O próprio escudo aprovado do Idle0 é transferido para o Idle1. O recorte
    # contém apenas o equipamento frontal; transparência e antialias originais
    # são preservados, sem redesenhar rosto/corpo/paleta.
    shield_box = (28, 112, 151, 282)
    shield = atlas.crop(shield_box)
    atlas.alpha_composite(shield, (320 + shield_box[0], shield_box[1]))
    atlas.save(target)
    return target


def correct_round_table_fields():
    source = PROJECT / "Content/Art/Fields/RoundTable/Fields_RoundTable_StyleLocked_V3.png"
    target = PROJECT / "Content/Art/Fields/RoundTable/Fields_RoundTable_StyleLocked_V4.png"
    atlas = Image.open(source).convert("RGBA")
    if atlas.size != (1664, 512):
        raise ValueError(f"unexpected RoundTable field atlas size: {atlas.size}")

    banner = atlas.crop((0, 0, 416, 512))
    components = connected_components(banner.getchannel("A"))
    if len(components) < 2 or len(components[1]) / len(components[0]) < 0.010:
        raise ValueError("reviewed banner fragment was not reproduced")
    # Estandarte deve ser uma peça visual contínua. Todos os componentes fora
    # da peça principal são resíduos. A Pedra de Excalibur não passa por esta
    # limpeza: suas partículas separadas são efeitos intencionais aprovados.
    pixels = banner.load()
    for component in components[1:]:
        for x, y in component:
            pixels[x, y] = (0, 0, 0, 0)
    # ``paste`` substitui também pixels agora transparentes; alpha_composite
    # manteria o resíduo antigo por baixo da transparência corrigida.
    atlas.paste(banner, (0, 0))
    atlas.save(target)
    return target


def main():
    outputs = (correct_steam_soldier(), correct_round_table_fields())
    for output in outputs:
        print(f"SPRITE_SEMANTIC_SOURCE_FIXED path={output}")


if __name__ == "__main__":
    main()
