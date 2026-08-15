"""Validador deterministico do conteudo RGBA dos atlas de unidades."""

import argparse
import hashlib
from pathlib import Path
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]


def alpha_bbox_and_hash(frame):
    alpha = frame.getchannel("A")
    bbox = alpha.getbbox()
    return bbox, hashlib.sha256(frame.tobytes()).hexdigest()


def validate(path: Path, cell: int, expected_padding: int):
    image = Image.open(path).convert("RGBA")
    width, height = image.size
    errors = []
    hashes = set()
    print(f"SPRITE_FRAME_TEXTURE path={path} size={width}x{height} cell={cell} filter=validated-in-uasset address=validated-in-uasset")
    if (width, height) != (cell * 4, cell * 6):
        errors.append(f"invalid-atlas-size:{width}x{height}")
    for row in range(6):
        for column in range(4):
            rect = (column * cell, row * cell, (column + 1) * cell, (row + 1) * cell)
            frame = image.crop(rect)
            bbox, digest = alpha_bbox_and_hash(frame)
            if bbox is None:
                errors.append(f"empty:{row},{column}")
                continue
            left, top, right, bottom = bbox
            padding = (left, top, cell - right, cell - bottom)
            duplicate = digest in hashes
            hashes.add(digest)
            insufficient = min(padding) < expected_padding
            if duplicate:
                errors.append(f"duplicate:{row},{column}")
            if insufficient:
                errors.append(f"unsafe-padding:{row},{column}:{padding}")
            print(
                f"SPRITE_FRAME row={row} index={column} sourceRect={rect} "
                f"contentBounds={bbox} pivot=BottomCenter padding={padding} "
                f"empty=false duplicate={str(duplicate).lower()} neighborRisk={str(insufficient).lower()}"
            )
    return errors


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("-SpriteFrameValidationTest", action="store_true")
    parser.add_argument("--phase", choices=("Antes", "Depois"), required=True)
    args = parser.parse_args()
    suffix = "V1" if args.phase == "Antes" else "Isolated_V2"
    cell = 256 if args.phase == "Antes" else 320
    required_padding = 12 if args.phase == "Antes" else 24
    all_errors = []
    for faction in ("Pharaoh", "Steam"):
        path = ROOT / f"Content/Art/Units/{faction}/Units_{faction}_Animation_{suffix}.png"
        all_errors.extend(validate(path, cell, required_padding))
    result = "FAILED" if all_errors else "SUCCESS"
    print(f"SPRITEFRAMEVALIDATIONTEST_{result}: Phase={args.phase} UnitFrames=48 Errors={len(all_errors)}")
    for error in all_errors:
        print(f"SPRITE_FRAME_ERROR: {error}")
    raise SystemExit(31 if all_errors else 0)


if __name__ == "__main__":
    main()
