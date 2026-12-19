"""Writes RGBA pictures as DDS textures the game loads: DXT5 (the format of most of the game's own UI textures, a
byte a pixel) or 32-bit A8R8G8B8 (exact, four bytes a pixel, with or without mip levels).
"""
import struct

from PIL import Image

DDSD_CAPS, DDSD_HEIGHT, DDSD_WIDTH, DDSD_PITCH, DDSD_PIXELFORMAT, DDSD_MIPMAPCOUNT = 0x1, 0x2, 0x4, 0x8, 0x1000, 0x20000
DDPF_ALPHAPIXELS, DDPF_RGB = 0x1, 0x40
DDSCAPS_COMPLEX, DDSCAPS_TEXTURE, DDSCAPS_MIPMAP = 0x8, 0x1000, 0x400000


def mip_chain(image):
    """The picture and each half-size level down to 1x1, each made from the full picture so they stay sharp."""
    levels = [image]
    w, h = image.size
    while w > 1 or h > 1:
        w, h = max(1, w // 2), max(1, h // 2)
        levels.append(image.resize((w, h), Image.LANCZOS))
    return levels


def premultiplied_resize(image, size):
    """Resizes an RGBA picture without dark fringes: colours are weighted by their alpha while filtering."""
    if image.size == tuple(size):
        return image.copy()
    rgba = image.convert('RGBa')
    return rgba.resize(size, Image.LANCZOS).convert('RGBA')


def write(image, path, mips=False, fmt='rgba'):
    image = image.convert('RGBA')
    if fmt == 'dxt5':
        image.save(path, format='DDS', pixel_format='DXT5')
        return
    w, h = image.size
    levels = [image]
    if mips:
        levels = [image] + [premultiplied_resize(image, level.size) for level in mip_chain(image)[1:]]
    flags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_PIXELFORMAT
    caps = DDSCAPS_TEXTURE
    if len(levels) > 1:
        flags |= DDSD_MIPMAPCOUNT
        caps |= DDSCAPS_COMPLEX | DDSCAPS_MIPMAP
    header = struct.pack('<4sIIIIIII', b'DDS ', 124, flags, h, w, w * 4, 0, len(levels))
    header += b'\0' * 44
    header += struct.pack('<II4sIIIII', 32, DDPF_ALPHAPIXELS | DDPF_RGB, b'\0\0\0\0', 32,
                          0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    header += struct.pack('<IIIII', caps, 0, 0, 0, 0)
    assert len(header) == 128
    with open(path, 'wb') as out:
        out.write(header)
        for level in levels:
            r, g, b, a = level.split()
            out.write(Image.merge('RGBA', (b, g, r, a)).tobytes())


def read(path):
    """Reads a 32-bit uncompressed DDS (the first level) back, for checks."""
    data = open(path, 'rb').read()
    h, w = struct.unpack('<II', data[12:20])
    pixels = Image.frombytes('RGBA', (w, h), data[128:128 + w * h * 4])
    b, g, r, a = pixels.split()
    return Image.merge('RGBA', (r, g, b, a))
