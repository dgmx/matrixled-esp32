#!/usr/bin/env python3
"""Genera logo.png (100x100) y logo.h para el firmware.

Uso: python3 tools/make_logo.py
Requiere Pillow (pip install pillow). El logo es generico: una matriz
de puntos con una "M" (Matriz), NO el logo del centro.
"""

from pathlib import Path

from PIL import Image, ImageDraw

SIZE = 100
HERE = Path(__file__).resolve().parent
FIRMWARE = HERE.parent / "firmware" / "matrixled-esp32"
PNG = FIRMWARE / "logo.png"
HEADER = FIRMWARE / "logo.h"

# 7x7: una "M" hecha con LEDs
PATTERN = [
    "1000001",
    "1100011",
    "1010101",
    "1001001",
    "1000001",
    "1000001",
    "1000001",
]


def make_png() -> None:
    img = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)

    draw.rounded_rectangle(
        [1, 1, SIZE - 2, SIZE - 2],
        radius=16,
        fill=(13, 19, 38, 255),
        outline=(91, 140, 255, 255),
        width=2,
    )

    for row, bits in enumerate(PATTERN):
        for col, bit in enumerate(bits):
            if bit != "1":
                continue
            x, y = 20 + col * 10, 20 + row * 10
            draw.ellipse([x - 6, y - 6, x + 6, y + 6], fill=(125, 255, 208, 35))
            draw.ellipse([x - 3, y - 3, x + 3, y + 3], fill=(125, 255, 208, 255))

    img.save(PNG, "PNG", optimize=True)
    print(f"Generado {PNG} ({img.size[0]}x{img.size[1]})")


def make_header() -> None:
    data = PNG.read_bytes()
    lines = [
        "#ifndef LOGO_H",
        "#define LOGO_H",
        "",
        "// Generado desde logo.png (100x100) con tools/make_logo.py. No editar a mano.",
        "#include <stdint.h>",
        "",
        "static const uint8_t LOGO_PNG[] PROGMEM = {",
    ]
    for offset in range(0, len(data), 16):
        chunk = data[offset : offset + 16]
        lines.append("  " + ",".join(f"0x{b:02X}" for b in chunk) + ",")
    lines += [
        "};",
        "",
        "static const uint16_t LOGO_PNG_LEN = sizeof(LOGO_PNG);",
        "",
        "#endif // LOGO_H",
        "",
    ]
    HEADER.write_text("\n".join(lines))
    print(f"Generado {HEADER} ({len(data)} bytes)")


if __name__ == "__main__":
    make_png()
    make_header()
