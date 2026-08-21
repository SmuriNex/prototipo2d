"""Converte uma folha gerada com chroma em um atlas RGBA 4xN seguro.

O gerador de imagens nem sempre entrega alpha real, mesmo quando solicitado.
Este utilitario preserva a fonte gerada, remove somente o chroma informado,
normaliza cada pose para celulas 320x320 e valida padding/duplicacao antes de
gravar um novo arquivo versionado. Nenhum arquivo de entrada e sobrescrito.
"""

from __future__ import annotations

import argparse
from collections import deque
import hashlib
import math
from pathlib import Path

from PIL import Image


CELL = 320
COLUMNS = 4
SAFE_PADDING = 24
MAX_WIDTH = CELL - SAFE_PADDING * 2
MAX_HEIGHT = CELL - SAFE_PADDING * 2


def _parse_rgb(value: str) -> tuple[int, int, int]:
    normalized = value.strip().lstrip("#")
    if len(normalized) != 6:
        raise argparse.ArgumentTypeError("Use chroma em RRGGBB, por exemplo FF00FF.")
    try:
        return tuple(int(normalized[index:index + 2], 16) for index in (0, 2, 4))
    except ValueError as exc:
        raise argparse.ArgumentTypeError("Chroma hexadecimal invalido.") from exc


def _distance(color: tuple[int, int, int], key: tuple[int, int, int]) -> float:
    return math.sqrt(sum((color[index] - key[index]) ** 2 for index in range(3)))


def _remove_chroma(
    image: Image.Image,
    key: tuple[int, int, int],
    transparent_distance: float,
    opaque_distance: float,
) -> Image.Image:
    if opaque_distance <= transparent_distance:
        raise ValueError("opaque-distance precisa ser maior que transparent-distance")
    # Algumas gerações entregam alpha real; nesse caso, o fundo transparente
    # não pode virar preto opaco só porque o conversor antigo descartava o
    # canal alpha antes da normalização. Mantemos esse alpha e apenas aplicamos
    # a remoção de chroma às fontes totalmente opacas.
    source_rgba = image.convert("RGBA")
    source_alpha = source_rgba.getchannel("A")
    if source_alpha.getextrema()[0] < 255:
        return source_rgba.copy()

    source = source_rgba.convert("RGB")
    output = Image.new("RGBA", source.size, (0, 0, 0, 0))
    source_pixels = source.load()
    output_pixels = output.load()
    width, height = source.size
    for y in range(height):
        for x in range(width):
            color = source_pixels[x, y]
            distance = _distance(color, key)
            if distance <= transparent_distance:
                output_pixels[x, y] = (0, 0, 0, 0)
                continue
            alpha_ratio = min(1.0, (distance - transparent_distance) /
                              (opaque_distance - transparent_distance))
            alpha = max(0, min(255, round(alpha_ratio * 255.0)))
            if alpha == 0:
                output_pixels[x, y] = (0, 0, 0, 0)
                continue
            # Retira contaminacao do chroma nas bordas antialiasadas.
            foreground = []
            for channel in range(3):
                value = (
                    color[channel] - (1.0 - alpha_ratio) * key[channel]
                ) / max(alpha_ratio, 1.0 / 255.0)
                foreground.append(max(0, min(255, round(value))))
            output_pixels[x, y] = (*foreground, alpha)
    return output


def _harden_alpha(image: Image.Image, cutoff: int) -> Image.Image:
    """Remove halo de chroma e remapeia a faixa restante para alpha completo."""
    if cutoff <= 0:
        return image
    output = image.copy()
    pixels = output.load()
    width, height = output.size
    denominator = max(1, 255 - cutoff)
    for y in range(height):
        for x in range(width):
            red, green, blue, alpha = pixels[x, y]
            if alpha <= cutoff:
                pixels[x, y] = (0, 0, 0, 0)
            else:
                remapped = max(0, min(255, round((alpha - cutoff) * 255 / denominator)))
                pixels[x, y] = (red, green, blue, remapped)
    return output


def _despill_magenta(image: Image.Image) -> Image.Image:
    """Converte resquicios do chroma em contorno carvao, sem afetar violeta escuro."""
    output = image.copy()
    pixels = output.load()
    width, height = output.size
    for y in range(height):
        for x in range(width):
            red, green, blue, alpha = pixels[x, y]
            magenta_floor = min(red, blue)
            if alpha > 0 and magenta_floor > 45 and magenta_floor - green > 25:
                if alpha < 96:
                    pixels[x, y] = (0, 0, 0, 0)
                else:
                    pixels[x, y] = (20, 28, 36, alpha)
    return output


def _bounds(index: int, divisions: int, extent: int) -> tuple[int, int]:
    return round(index * extent / divisions), round((index + 1) * extent / divisions)


def _content_spans(
    image: Image.Image,
    expected: int,
    alpha_threshold: int = 12,
    bridge_gap: int = 6,
) -> list[tuple[int, int]]:
    """Encontra personagens pelos vazios do chroma, sem cortar poses descentralizadas."""
    alpha = image.getchannel("A")
    width, height = image.size
    pixels = alpha.load()
    active = [
        any(pixels[x, y] > alpha_threshold for y in range(height))
        for x in range(width)
    ]

    # Liga pequenos vazios internos (entre arma, mao e corpo), mas preserva o
    # espaco amplo que separa duas poses distintas.
    x = 0
    while x < width:
        if active[x]:
            x += 1
            continue
        gap_start = x
        while x < width and not active[x]:
            x += 1
        if gap_start > 0 and x < width and x - gap_start <= bridge_gap:
            for fill in range(gap_start, x):
                active[fill] = True

    spans: list[tuple[int, int]] = []
    x = 0
    while x < width:
        while x < width and not active[x]:
            x += 1
        if x >= width:
            break
        start = x
        while x < width and active[x]:
            x += 1
        spans.append((start, x))

    # Componentes soltos de uma mesma pose podem criar mais de quatro grupos.
    # Une sempre o menor intervalo vazio até chegar ao contrato 4xN.
    while len(spans) > expected:
        merge_index = min(
            range(len(spans) - 1),
            key=lambda index: spans[index + 1][0] - spans[index][1],
        )
        spans[merge_index:merge_index + 2] = [
            (spans[merge_index][0], spans[merge_index + 1][1])
        ]

    if len(spans) != expected:
        raise RuntimeError(
            "Nao foi possivel separar as poses pelo chroma "
            f"found={len(spans)} expected={expected} spans={spans}"
        )
    return spans


def _separate_pose_layers(
    image: Image.Image,
    expected: int,
    alpha_threshold: int = 12,
    min_pixels: int = 120,
) -> list[Image.Image]:
    """Agrupa componentes 2D por pose para permitir silhuetas sobrepostas em X."""
    alpha = image.getchannel("A")
    width, height = image.size
    pixels = alpha.load()
    seen = bytearray(width * height)
    components: list[tuple[list[tuple[int, int]], float]] = []
    for y in range(height):
        for x in range(width):
            offset = y * width + x
            if seen[offset] or pixels[x, y] <= alpha_threshold:
                continue
            queue = deque([(x, y)])
            seen[offset] = 1
            points: list[tuple[int, int]] = []
            sum_x = 0
            while queue:
                px, py = queue.popleft()
                points.append((px, py))
                sum_x += px
                for nx in range(max(0, px - 1), min(width, px + 2)):
                    for ny in range(max(0, py - 1), min(height, py + 2)):
                        neighbour = ny * width + nx
                        if not seen[neighbour] and pixels[nx, ny] > alpha_threshold:
                            seen[neighbour] = 1
                            queue.append((nx, ny))
            if len(points) >= min_pixels:
                components.append((points, sum_x / len(points)))

    if len(components) < expected:
        raise RuntimeError(
            "Componentes insuficientes para separar poses "
            f"found={len(components)} expected={expected}"
        )

    # As folhas geradas mantêm a ordem esquerda->direita. K-means 1D ponderado
    # pela área agrupa escudo/arma destacados com o corpo correto e não exige
    # uma coluna inteiramente vazia entre poses vizinhas.
    centers = [(index + 0.5) * width / expected for index in range(expected)]
    assignments = [0] * len(components)
    for _ in range(12):
        for component_index, (_, center_x) in enumerate(components):
            assignments[component_index] = min(
                range(expected), key=lambda index: abs(center_x - centers[index])
            )
        changed = False
        for cluster in range(expected):
            members = [
                component_index
                for component_index, assigned in enumerate(assignments)
                if assigned == cluster
            ]
            if not members:
                raise RuntimeError(f"Pose sem componente cluster={cluster}")
            total_pixels = sum(len(components[index][0]) for index in members)
            next_center = sum(
                components[index][1] * len(components[index][0])
                for index in members
            ) / total_pixels
            changed = changed or abs(next_center - centers[cluster]) > 0.25
            centers[cluster] = next_center
        if not changed:
            break

    source_pixels = image.load()
    layers = [Image.new("RGBA", image.size, (0, 0, 0, 0)) for _ in range(expected)]
    layer_pixels = [layer.load() for layer in layers]
    for component_index, (points, _) in enumerate(components):
        destination = layer_pixels[assignments[component_index]]
        for x, y in points:
            destination[x, y] = source_pixels[x, y]

    ordered = sorted(layers, key=lambda layer: layer.getchannel("A").getbbox()[0])
    return ordered


def _remove_small_components(frame: Image.Image, min_pixels: int = 160) -> Image.Image:
    """Descarta ruido de chroma desconectado sem tocar no componente do personagem."""
    alpha = frame.getchannel("A")
    width, height = frame.size
    pixels = alpha.load()
    seen = bytearray(width * height)
    components: list[list[tuple[int, int]]] = []
    for y in range(height):
        for x in range(width):
            offset = y * width + x
            if seen[offset] or pixels[x, y] <= 12:
                continue
            queue = deque([(x, y)])
            seen[offset] = 1
            points: list[tuple[int, int]] = []
            while queue:
                px, py = queue.popleft()
                points.append((px, py))
                for nx in range(max(0, px - 1), min(width, px + 2)):
                    for ny in range(max(0, py - 1), min(height, py + 2)):
                        neighbour = ny * width + nx
                        if not seen[neighbour] and pixels[nx, ny] > 12:
                            seen[neighbour] = 1
                            queue.append((nx, ny))
            components.append(points)
    if not components:
        return frame
    largest = max(len(points) for points in components)
    keep_threshold = max(min_pixels, round(largest * 0.008))
    output = Image.new("RGBA", frame.size, (0, 0, 0, 0))
    source_pixels = frame.load()
    output_pixels = output.load()
    for points in components:
        if len(points) < keep_threshold:
            continue
        for x, y in points:
            output_pixels[x, y] = source_pixels[x, y]
    return output


def _normalize(source: Image.Image, rows: int) -> Image.Image:
    atlas = Image.new("RGBA", (CELL * COLUMNS, CELL * rows), (0, 0, 0, 0))
    for row in range(rows):
        top, bottom = _bounds(row, rows, source.height)
        row_image = source.crop((0, top, source.width, bottom))
        pose_layers = _separate_pose_layers(row_image, COLUMNS)
        column_spans = [layer.getchannel("A").getbbox() for layer in pose_layers]
        print(
            "[Visual-P2] SPRITE_BATCH_SEGMENTS "
            f"row={row} spans={column_spans}"
        )
        for column in range(COLUMNS):
            frame = _remove_small_components(pose_layers[column])
            bbox = frame.getchannel("A").getbbox()
            if bbox is None:
                raise RuntimeError(f"Celula vazia row={row} column={column}")
            sprite = frame.crop(bbox)
            scale = min(MAX_WIDTH / sprite.width, MAX_HEIGHT / sprite.height)
            size = (max(1, round(sprite.width * scale)),
                    max(1, round(sprite.height * scale)))
            sprite = sprite.resize(size, Image.Resampling.LANCZOS)
            x = column * CELL + (CELL - sprite.width) // 2
            y = row * CELL + CELL - SAFE_PADDING - sprite.height
            atlas.alpha_composite(sprite, (x, y))
    return atlas


def _validate(atlas: Image.Image, rows: int) -> None:
    if atlas.mode != "RGBA" or atlas.size != (CELL * COLUMNS, CELL * rows):
        raise RuntimeError(
            f"Atlas invalido mode={atlas.mode} size={atlas.width}x{atlas.height}"
        )
    global_hashes: set[str] = set()
    for row in range(rows):
        row_hashes: set[str] = set()
        for column in range(COLUMNS):
            rect = (column * CELL, row * CELL,
                    (column + 1) * CELL, (row + 1) * CELL)
            frame = atlas.crop(rect)
            bbox = frame.getchannel("A").getbbox()
            if bbox is None:
                raise RuntimeError(f"Frame vazio row={row} column={column}")
            left, top, right, bottom = bbox
            margins = (left, top, CELL - right, CELL - bottom)
            if min(margins) < SAFE_PADDING - 2:
                raise RuntimeError(
                    f"Padding inseguro row={row} column={column} margins={margins}"
                )
            digest = hashlib.sha256(frame.tobytes()).hexdigest()
            row_hashes.add(digest)
            global_hashes.add(digest)
            print(
                "[Visual-P2] SPRITE_BATCH_FRAME "
                f"row={row} column={column} bounds={bbox} margins={margins}"
            )
        if len(row_hashes) != COLUMNS:
            raise RuntimeError(f"Poses duplicadas na linha {row}")
    if len(global_hashes) != rows * COLUMNS:
        raise RuntimeError(
            f"Frames duplicados no lote unique={len(global_hashes)} expected={rows * COLUMNS}"
        )


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Remove chroma e normaliza uma folha 4xN para atlas RGBA."
    )
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--rows", type=int, required=True)
    parser.add_argument("--chroma", type=_parse_rgb, default=_parse_rgb("FF00FF"))
    parser.add_argument("--transparent-distance", type=float, default=34.0)
    parser.add_argument("--opaque-distance", type=float, default=96.0)
    parser.add_argument("--alpha-cutoff", type=int, default=56)
    args = parser.parse_args()

    source = args.source.resolve()
    destination = args.destination.resolve()
    if not source.is_file():
        raise SystemExit(f"Fonte ausente: {source}")
    if destination.exists():
        raise SystemExit(f"Destino ja existe; versao nova obrigatoria: {destination}")
    if args.rows <= 0:
        raise SystemExit("--rows precisa ser positivo")

    cleaned = _remove_chroma(
        Image.open(source), args.chroma,
        args.transparent_distance, args.opaque_distance,
    )
    cleaned = _harden_alpha(cleaned, max(0, min(254, args.alpha_cutoff)))
    cleaned = _despill_magenta(cleaned)
    atlas = _normalize(cleaned, args.rows)
    _validate(atlas, args.rows)
    destination.parent.mkdir(parents=True, exist_ok=True)
    atlas.save(destination, optimize=True)
    print(
        "[Visual-P2] SPRITE_BATCH_PROCESS_SUCCESS "
        f"source={source} destination={destination} "
        f"size={atlas.width}x{atlas.height} rows={args.rows} alpha=true"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
