#!/usr/bin/env python3
"""Turns an equirectangular panorama (JPEG or PNG) into the six faces of a cube map for msc::load_cube_map().

The faces follow the OpenGL cube map convention (rows from the top; posx, negx, posy, negy, posz, negz), with Y up
and the middle of the panorama towards -Z. Load them with bottom_up = false.

    python3 equirect_to_cube.py panorama.jpg ../data/cubemaps/name --size 1024 --quality 88

Needs numpy and Pillow.
"""

import argparse
import pathlib

import numpy as np
from PIL import Image

# The direction through (s, t), -1..1 from the first texel to the last, for each face.
FACES = {
    "posx": lambda s, t: (np.ones_like(s), -t, -s),
    "negx": lambda s, t: (-np.ones_like(s), -t, s),
    "posy": lambda s, t: (s, np.ones_like(s), t),
    "negy": lambda s, t: (s, -np.ones_like(s), -t),
    "posz": lambda s, t: (s, -t, np.ones_like(s)),
    "negz": lambda s, t: (-s, -t, -np.ones_like(s)),
}


def sample(panorama, u, v):
    """Bilinear lookup; u wraps around, v is clamped."""
    height, width, _ = panorama.shape
    x = u * width - 0.5
    y = np.clip(v * height - 0.5, 0.0, height - 1.0)
    x0 = np.floor(x).astype(int)
    y0 = np.floor(y).astype(int)
    fx = (x - x0)[..., None]
    fy = (y - y0)[..., None]
    x0 %= width
    x1 = (x0 + 1) % width
    y1 = np.minimum(y0 + 1, height - 1)
    top = panorama[y0, x0] * (1.0 - fx) + panorama[y0, x1] * fx
    bottom = panorama[y1, x0] * (1.0 - fx) + panorama[y1, x1] * fx
    return top * (1.0 - fy) + bottom * fy


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("panorama")
    parser.add_argument("output_directory")
    parser.add_argument("--size", type=int, default=1024, help="width and height of a face in pixels")
    parser.add_argument("--quality", type=int, default=88, help="JPEG quality")
    arguments = parser.parse_args()

    Image.MAX_IMAGE_PIXELS = None
    panorama = np.asarray(Image.open(arguments.panorama).convert("RGB"), dtype=np.float32)
    output = pathlib.Path(arguments.output_directory)
    output.mkdir(parents=True, exist_ok=True)

    coordinates = (np.arange(arguments.size, dtype=np.float32) + 0.5) / arguments.size * 2.0 - 1.0
    s, t = np.meshgrid(coordinates, coordinates)
    for name, direction in FACES.items():
        x, y, z = direction(s, t)
        length = np.sqrt(x * x + y * y + z * z)
        x, y, z = x / length, y / length, z / length
        u = 0.5 + np.arctan2(x, -z) / (2.0 * np.pi)
        v = 0.5 - np.arcsin(np.clip(y, -1.0, 1.0)) / np.pi
        face = np.clip(sample(panorama, u, v) + 0.5, 0, 255).astype(np.uint8)
        Image.fromarray(face).save(output / f"{name}.jpg", quality=arguments.quality, optimize=True)


if __name__ == "__main__":
    main()
