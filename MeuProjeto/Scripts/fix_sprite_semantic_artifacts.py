"""Cria um atlas de unidade versionado a partir de uma correção já revisada.

O script nunca sobrescreve a fonte aprovada. Esta etapa contém somente a
correção visual explícita do soldado da Era do Vapor.
"""

from pathlib import Path

from PIL import Image


PROJECT = Path(__file__).resolve().parents[1]


def correct_steam_soldier() -> Path:
    source = PROJECT / "Content/Art/Units/Steam/Units_Steam_Animation_Isolated_V2.png"
    target = PROJECT / "Content/Art/Units/Steam/Units_Steam_Animation_StyleLocked_V4.png"
    atlas = Image.open(source).convert("RGBA")
    if atlas.size != (1280, 1920):
        raise ValueError(f"unexpected Steam atlas size: {atlas.size}")

    # O escudo aprovado do Idle0 é transferido para o Idle1. O recorte contém
    # apenas o equipamento frontal; transparência e antialias originais são
    # preservados, sem redesenhar rosto, corpo ou paleta.
    shield_box = (28, 112, 151, 282)
    shield = atlas.crop(shield_box)
    atlas.alpha_composite(shield, (320 + shield_box[0], shield_box[1]))
    atlas.save(target)
    return target


def main() -> None:
    output = correct_steam_soldier()
    print(f"SPRITE_SEMANTIC_SOURCE_FIXED path={output}")


if __name__ == "__main__":
    main()
