"""Append the UI's Simplified Chinese glyphs to an original FOSFONT.BIN."""
import argparse
from pathlib import Path
import re
import struct

FILMOS = Path(__file__).resolve().parents[1]
SIZES = (13, 16, 20, 26)
LITERAL = re.compile(r'/\*[\s\S]*?\*/|//[^\n]*|"(?:[^"\\\n]|\\.)*"')


def source_characters(paths):
    chars = set()
    for path in paths:
        for match in LITERAL.finditer(path.read_text(encoding='utf-8')):
            if match[0].startswith('"'):
                chars.update(c for c in match[0] if 0x3000 <= ord(c) <= 0xFFFF)
    return chars


def pad4(data):
    return data + b'\0' * (-len(data) % 4)


def pack_coverage(pixels):
    """Pack four 2-bit coverage values per byte, least significant first."""
    data = bytearray((len(pixels) + 3) // 4)
    for i, value in enumerate(pixels):
        data[i // 4] |= round(value / 5) << ((i % 4) * 2)
    return data


def make_extension(chars, rasterize):
    if not 0 < len(chars) <= 1024:
        raise ValueError('Invalid Chinese glyph count')
    blob = bytearray(b'ZH01' + struct.pack('<I', len(chars)))
    blob += pad4(b''.join(struct.pack('<H', ord(c)) for c in chars))
    for size in SIZES:
        bits = bytearray()
        glyphs = bytearray()
        for char in chars:
            x, y, w, h, advance, coverage = rasterize(size, char)
            if not w or not h or not any(coverage):
                raise ValueError(f'Empty glyph for U+{ord(char):04X} at {size}px')
            if len(coverage) != w * h or len(bits) > 65535:
                raise ValueError(f'Invalid glyph or size limit exceeded at {size}px')
            glyphs += struct.pack('<HBBbbH', len(bits), w, h, x, y, advance)
            bits += pack_coverage(coverage)
        if len(bits) > 65535:
            raise ValueError(f'Chinese bitmap exceeds the 16-bit offset at {size}px')
        blob += struct.pack('<I', len(bits)) + pad4(bits) + glyphs
    return bytes(blob)


def append_extension(path, rasterize):
    original = path.read_bytes()
    if not original.startswith(b'FOSF'):
        raise ValueError(f'{path} must be an original FOSFONT.BIN')
    # Find the exact end of the original ten fonts to make regeneration idempotent.
    offset = 12
    count = struct.unpack_from('<I', original, 8)[0]
    if count != 10:
        raise ValueError('Unexpected number of original fonts')
    for _ in range(count):
        bits, glyphs, kern = struct.unpack_from('<III', original, offset)
        offset += 20 + ((bits + 3) & ~3) + glyphs * 8 + 256 + ((kern * 3 + 3) & ~3)
    if offset > len(original) or (offset < len(original) and original[offset:offset + 4] != b'ZH01'):
        raise ValueError('Invalid original font data')
    ui = source_characters(FILMOS.glob('fos_*.c'))
    captions = source_characters([FILMOS / 'fos_captions.h'])
    chars = sorted(ui | captions)

    def rasterize_ui(size, char):
        # Captions use sm (16 px, or 20 px in the big UI). Caption-only
        # characters do not need a 26 px bitmap in the shared codepoint table.
        if size == 26 and char not in ui:
            size = 13
        return rasterize(size, char)

    extension = make_extension(chars, rasterize_ui)
    path.write_bytes(original[:offset] + extension)
    print(f'{path}: {len(chars)} Chinese glyphs, {len(extension):,} extra bytes')


def main():
    from PIL import Image, ImageDraw, ImageFont

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('blob', type=Path)
    parser.add_argument('--font', type=Path, required=True,
                        help='Noto Sans CJK Regular OTF or TTC')
    parser.add_argument('--index', type=int, default=2,
                        help='TTC face index (Simplified Chinese is 2 in Debian Noto CJK)')
    args = parser.parse_args()
    fonts = {size: ImageFont.truetype(str(args.font), size, index=args.index) for size in SIZES}
    # Pillow returns the same .notdef bitmap for unsupported characters.
    missing = {size: (font.getmask('\uffff').size, bytes(font.getmask('\uffff')))
               for size, font in fonts.items()}

    def rasterize(size, char):
        font = fonts[size]
        mask = font.getmask(char)
        if (mask.size, bytes(mask)) == missing[size]:
            raise ValueError(f'Font lacks U+{ord(char):04X}')
        x0, y0, x1, y1 = font.getbbox(char, anchor='ls')
        image = Image.new('L', (x1 - x0, y1 - y0))
        ImageDraw.Draw(image).text((-x0, -y0), char, font=font, anchor='ls', fill=255)
        return x0, y0, image.width, image.height, round(font.getlength(char) * 16), [
            round(p * 15 / 255) for p in image.tobytes()
        ]

    append_extension(args.blob, rasterize)


if __name__ == '__main__':
    main()
