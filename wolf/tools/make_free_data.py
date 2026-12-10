#!/usr/bin/env python3
"""Generates an original, freely licensed data set in the Wolfenstein 3D file formats.

Every wall texture, sprite and map is made here from code and a fixed random seed, so the
output contains nothing from the game. It writes VSWAP, MAPHEAD and GAMEMAPS files that the
wolf programs read in place of the original WL6 data.

Usage: make_free_data.py <output directory>
"""
import math
import pathlib
import random
import re
import struct
import sys

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent
SIZE = 64
RNG_SEED = 2006


def load_palette():
    """Reads the 256 colour table the decoder uses, so indices map back to the same colours."""
    source = (HERE.parent / 'wolf_common' / 'vswap_file.cpp').read_text()
    table = source[source.index('COLOR_PALETTE'):source.index('}};')]
    colors = [tuple(map(int, c)) for c in re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+),\s*255\}', table)]
    assert len(colors) == 256
    return np.array(colors, dtype=np.float32)


PALETTE = load_palette()
# Index 0..15 are EGA colours and 255 is a stray magenta: keep them out of the textures.
USABLE = np.array([i for i in range(16, 255)])


def quantize(rgb):
    """Maps an (h, w, 3) float image in 0..255 to palette indices (nearest colour)."""
    flat = rgb.reshape(-1, 3)
    pal = PALETTE[USABLE]
    dist = ((flat[:, None, :] - pal[None, :, :]) ** 2).sum(axis=2)
    return USABLE[dist.argmin(axis=1)].reshape(rgb.shape[:2]).astype(np.uint8)


# ---------------------------------------------------------------- textures

def noise(rng, scale, octaves=3):
    """Tileable value noise in 0..1."""
    out = np.zeros((SIZE, SIZE), np.float32)
    amp, total = 1.0, 0.0
    for o in range(octaves):
        cells = scale * (2 ** o)
        grid = rng.random((cells, cells)).astype(np.float32)
        y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32) * cells / SIZE
        x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
        fx, fy = x - x0, y - y0
        fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
        x1, y1 = (x0 + 1) % cells, (y0 + 1) % cells
        x0, y0 = x0 % cells, y0 % cells
        v = (grid[y0, x0] * (1 - fx) + grid[y0, x1] * fx) * (1 - fy) + \
            (grid[y1, x0] * (1 - fx) + grid[y1, x1] * fx) * fy
        out += v * amp
        total += amp
        amp *= 0.5
    return out / total


def color(c):
    return np.array(c, np.float32)


def blocks(rng, base, mortar, rows, cols, offset=True, jitter=0.18, grain=4):
    """Bricks or stone blocks with mortar lines, bevelled edges and per block tint."""
    img = np.zeros((SIZE, SIZE, 3), np.float32)
    n = noise(rng, grain)
    bh, bw = SIZE // rows, SIZE // cols
    for y in range(SIZE):
        r = y // bh
        shift = (bw // 2) if (offset and r % 2) else 0
        for x in range(SIZE):
            xx = (x + shift) % SIZE
            c = xx // bw
            ly, lx = y % bh, xx % bw
            tint = 1.0 + jitter * (((r * 7 + c * 13) * 2654435761 % 97) / 97.0 - 0.5) * 2
            if ly == 0 or lx == 0:
                img[y, x] = mortar * (0.85 + 0.3 * n[y, x])
            else:
                shade = 1.0
                if ly == 1 or lx == 1:
                    shade = 1.18
                elif ly == bh - 1 or lx == bw - 1:
                    shade = 0.72
                img[y, x] = base * tint * shade * (0.8 + 0.4 * n[y, x])
    return img


def planks(rng, base, count=4):
    img = np.zeros((SIZE, SIZE, 3), np.float32)
    w = SIZE // count
    for x in range(SIZE):
        p = x // w
        tint = 0.85 + 0.3 * rng.random()
        if x % w == 0:
            tint = 0.45
        for y in range(SIZE):
            grain = 0.85 + 0.15 * math.sin((y * 0.9 + p * 11) + 3 * math.sin(x * 0.7 + p))
            img[y, x] = base * grain * (tint if x % w else 0.45)
    for p in range(count):  # nails
        for yy in (6, SIZE - 7):
            cx = p * w + w // 2
            img[yy:yy + 2, cx:cx + 2] = color((60, 50, 40))
    return img


def plates(rng, base):
    n = noise(rng, 6)
    img = base[None, None, :] * (0.8 + 0.3 * n[:, :, None])
    for edge in (0, 31, 32, 63):
        img[edge, :] *= 0.6 if edge in (31, 63) else 1.3
        img[:, edge] *= 0.6 if edge in (31, 63) else 1.3
    for cy in (4, 27, 36, 59):
        for cx in (4, 27, 36, 59):
            img[cy - 1:cy + 2, cx - 1:cx + 2] = base * 1.4
            img[cy + 1, cx - 1:cx + 2] = base * 0.5
    return img


def tiles(rng, base, accent):
    img = blocks(rng, base, base * 0.55, 4, 4, offset=False, jitter=0.08, grain=8)
    for y in range(SIZE):
        for x in range(SIZE):
            if (x // 16 + y // 16) % 2 and 6 <= x % 16 <= 9 and 6 <= y % 16 <= 9:
                img[y, x] = accent
    return img


def marble(rng, base, vein):
    n = noise(rng, 3, 4)
    y, x = np.mgrid[0:SIZE, 0:SIZE].astype(np.float32)
    v = np.abs(np.sin((x + y) * 0.12 + n * 9.0))
    t = (v ** 0.25)[:, :, None]
    return base * t + vein * (1 - t)


def rock(rng, base):
    n = noise(rng, 4, 4)
    m = noise(rng, 8, 2)
    img = base[None, None, :] * (0.5 + 0.8 * n[:, :, None])
    cracks = np.abs(m - 0.5) < 0.03
    img[cracks] *= 0.4
    return img


def window(rng, frame):
    img = np.zeros((SIZE, SIZE, 3), np.float32)
    img[:] = frame
    glass = [color(c) for c in ((60, 120, 200), (200, 60, 60), (230, 190, 60), (70, 160, 90), (140, 80, 180))]
    for y in range(8, 56):
        for x in range(12, 52):
            cx, cy = (x - 12) // 10, (y - 8) // 12
            lead = (x - 12) % 10 == 0 or (y - 8) % 12 == 0
            img[y, x] = color((30, 30, 30)) if lead else glass[(cx * 3 + cy * 2) % len(glass)] * (0.9 + 0.2 * ((x + y) % 3) / 2)
    img[4:8, 8:56] = frame * 1.3
    img[56:60, 8:56] = frame * 0.6
    return img


def panel(rng, base, light):
    img = plates(rng, base)
    for y in range(20, 44):
        for x in range(20, 44):
            d = math.hypot(x - 31.5, y - 31.5)
            if d < 11:
                img[y, x] = light * (1.2 - d / 14)
            elif d < 12.5:
                img[y, x] = base * 0.4
    return img


def make_walls(rng):
    """Returns the list of (name, rgb image) wall types; tile value = position + 1."""
    grey = color((128, 128, 128))
    return [
        ('grey stone', blocks(rng, grey, color((70, 70, 70)), 4, 2)),
        ('grey stone, small', blocks(rng, grey * 0.95, color((64, 64, 64)), 8, 4)),
        ('red brick', blocks(rng, color((150, 60, 40)), color((170, 160, 150)), 8, 4, jitter=0.25)),
        ('wood planks', planks(rng, color((150, 100, 55)))),
        ('blue tiles', tiles(rng, color((60, 90, 170)), color((220, 220, 240)))),
        ('steel plates', plates(rng, color((120, 130, 140)))),
        ('sandstone', blocks(rng, color((190, 160, 110)), color((120, 100, 70)), 4, 2, jitter=0.1, grain=6)),
        ('purple marble', marble(rng, color((150, 90, 160)), color((230, 210, 230)))),
        ('green rock', rock(rng, color((90, 130, 80)))),
        ('stained glass', window(rng, color((110, 90, 70)))),
        ('lamp panel', panel(rng, color((90, 95, 105)), color((255, 230, 150)))),
        ('dark brick', blocks(rng, color((80, 70, 70)), color((40, 35, 35)), 8, 4, jitter=0.3)),
    ]


# ---------------------------------------------------------------- sprites

def sprite_canvas():
    return np.zeros((SIZE, SIZE, 3), np.float32), np.zeros((SIZE, SIZE), bool)


def lathe(profile, base, light=(-0.6, -0.4)):
    """A shaded solid of revolution: profile(y) -> radius in pixels (0 = empty)."""
    img, mask = sprite_canvas()
    for y in range(SIZE):
        r = profile(y)
        if r <= 0:
            continue
        for x in range(SIZE):
            dx = (x - 31.5) / r
            if abs(dx) <= 1:
                nz = math.sqrt(1 - dx * dx)
                lit = max(0.0, -light[0] * dx + 0.8 * nz)
                img[y, x] = base * (0.35 + 0.85 * lit)
                mask[y, x] = True
    return img, mask


def make_sprites():
    sprites = []
    # barrel
    img, mask = lathe(lambda y: 14 + 2 * math.sin((y - 22) / 42 * math.pi) if 22 <= y < 64 else 0, color((120, 80, 40)))
    for band in (27, 42, 57):
        img[band:band + 2][mask[band:band + 2]] *= 0.45
    sprites.append(('barrel', img, mask))
    # column
    img, mask = lathe(lambda y: 7 if 6 <= y < 58 else (11 if y < 64 else 0), color((200, 195, 185)))
    for x in range(SIZE):
        if (x - 25) % 4 == 0:
            img[6:58, x][mask[6:58, x]] *= 0.75
    sprites.append(('column', img, mask))
    # potted plant
    img, mask = lathe(lambda y: 9 + (y - 46) * 0.25 if 46 <= y < 64 else 0, color((170, 90, 50)))
    rng = random.Random(7)
    for _ in range(60):
        a = rng.uniform(math.pi * 1.05, math.pi * 1.95)
        length = rng.uniform(10, 26)
        for t in np.linspace(0, 1, 40):
            x = 31.5 + math.cos(a) * length * t
            y = 46 + math.sin(a) * length * t + 6 * t * t
            xi, yi = int(x), int(y)
            if 0 <= xi < SIZE and 0 <= yi < SIZE:
                img[yi, xi] = color((40, 130 + 60 * t, 50))
                mask[yi, xi] = True
    sprites.append(('plant', img, mask))
    # standing lamp
    img, mask = lathe(lambda y: 12 - (y - 4) * 0.4 if 4 <= y < 18 else (1.5 if y < 60 else (8 if y < 64 else 0)), color((240, 220, 140)))
    img[18:60][mask[18:60]] = color((60, 60, 60))
    img[60:][mask[60:]] = color((70, 70, 70))
    sprites.append(('lamp', img, mask))
    # table
    img, mask = sprite_canvas()
    img[34:38, 8:56] = color((150, 100, 55)); mask[34:38, 8:56] = True
    img[38:40, 8:56] = color((100, 65, 35)); mask[38:40, 8:56] = True
    for lx in (10, 50):
        img[40:64, lx:lx + 4] = color((110, 75, 40)); mask[40:64, lx:lx + 4] = True
    sprites.append(('table', img, mask))
    # glowing orb on a stand
    img, mask = lathe(lambda y: math.sqrt(max(0, 100 - (y - 30) ** 2)) if 20 <= y < 41 else (2 if y < 62 else (9 if y < 64 else 0)), color((90, 200, 255)))
    img[41:][mask[41:]] = color((80, 80, 90))
    sprites.append(('orb', img, mask))
    return sprites


# ---------------------------------------------------------------- maps

def make_map(seed, name, room_walls):
    """Rooms joined by corridors and doors; returns (plane0, plane1)."""
    rng = random.Random(seed)
    w = h = 64
    walls = np.full((h, w), 1, np.uint16)  # solid by default, retextured per room below
    owner = np.full((h, w), -1, int)
    rooms = []
    for _ in range(400):
        rw, rh = rng.randint(5, 12), rng.randint(5, 12)
        x, y = rng.randint(1, w - rw - 2), rng.randint(1, h - rh - 2)
        if any(x - 2 < ox + ow and ox - 2 < x + rw and y - 2 < oy + oh and oy - 2 < y + rh for ox, oy, ow, oh in rooms):
            continue
        rooms.append((x, y, rw, rh))
        if len(rooms) == 14:
            break
    for i, (x, y, rw, rh) in enumerate(rooms):
        owner[y - 1:y + rh + 1, x - 1:x + rw + 1] = i
        walls[y:y + rh, x:x + rw] = 0
    # corridors between consecutive rooms (sorted to snake across the map)
    order = sorted(range(len(rooms)), key=lambda i: (rooms[i][1] // 16, rooms[i][0] if (rooms[i][1] // 16) % 2 == 0 else -rooms[i][0]))
    doors = []
    for a, b in zip(order, order[1:]):
        ax, ay = rooms[a][0] + rooms[a][2] // 2, rooms[a][1] + rooms[a][3] // 2
        bx, by = rooms[b][0] + rooms[b][2] // 2, rooms[b][1] + rooms[b][3] // 2
        path = [(x, ay) for x in range(min(ax, bx), max(ax, bx) + 1)] + [(bx, y) for y in range(min(ay, by), max(ay, by) + 1)]
        for x, y in path:
            if walls[y, x]:
                walls[y, x] = 0
                if owner[y, x] < 0:
                    owner[y, x] = -2  # corridor
        doors.append(path)
    plane0 = np.zeros((h, w), np.uint16)
    for y in range(h):
        for x in range(w):
            if walls[y, x] == 0:
                plane0[y, x] = 108 + max(owner[y, x], 0) % 30  # floor area code
            else:
                # texture from the nearest room that owns this wall, corridors in grey stone
                o = owner[y, x]
                if o < 0:
                    near = [owner[yy, xx] for yy in range(max(0, y - 1), min(h, y + 2)) for xx in range(max(0, x - 1), min(w, x + 2)) if owner[yy, xx] >= 0]
                    o = near[0] if near else -1
                plane0[y, x] = room_walls[o % len(room_walls)] if o >= 0 else 1
    # decorate some walls with special textures (windows, lamps)
    for y in range(1, h - 1):
        for x in range(1, w - 1):
            if plane0[y, x] < 64 and plane0[y, x] != 0 and rng.random() < 0.04:
                open_sides = sum(plane0[y + dy, x + dx] >= 108 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                if open_sides == 1:
                    plane0[y, x] = rng.choice((10, 11))
    # doors where a corridor enters a room
    for y in range(1, h - 1):
        for x in range(1, w - 1):
            if plane0[y, x] >= 108 and owner[y, x] == -2:
                horiz = plane0[y, x - 1] < 64 and plane0[y, x + 1] < 64 and plane0[y - 1, x] >= 108 and plane0[y + 1, x] >= 108
                vert = plane0[y - 1, x] < 64 and plane0[y + 1, x] < 64 and plane0[y, x - 1] >= 108 and plane0[y, x + 1] >= 108
                near_room = any(owner[y + dy, x + dx] >= 0 and plane0[y + dy, x + dx] >= 108 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                if near_room and (horiz or vert) and rng.random() < 0.7:
                    plane0[y, x] = 91 if horiz else 90
    plane1 = np.zeros((h, w), np.uint16)
    sx, sy, srw, srh = rooms[order[0]]
    plane1[sy + srh // 2, sx + srw // 2] = 20  # start, facing east
    for i, (x, y, rw, rh) in enumerate(rooms):  # static objects in room corners (Wolf object codes 23+)
        for cx, cy in ((x + 1, y + 1), (x + rw - 2, y + rh - 2)):
            if plane1[cy, cx] == 0 and rng.random() < 0.6:
                plane1[cy, cx] = rng.choice((24, 30, 32, 37, 39, 68))
    return name, plane0, plane1


def rlew(words, tag):
    out = []
    i = 0
    while i < len(words):
        v = words[i]
        n = 1
        while i + n < len(words) and words[i + n] == v and n < 0xffff:
            n += 1
        if n > 3 or v == tag:
            out += [tag, n, v]
        else:
            out += [v] * n
        i += n
    return out


def write_maps(path, maps):
    tag = 0xABCD
    gamemaps = bytearray(b'TED5v1.0')
    offsets = []
    for name, plane0, plane1 in maps:
        starts, lengths = [], []
        for plane in (plane0, plane1, np.zeros_like(plane0)):
            words = rlew([int(v) for v in plane.flatten()], tag)
            # Carmack layer without compression: the RLEW block's byte count, then the block itself
            # (its expanded byte count, then the words). No word starts with the 0xa7 or 0xa8 tags.
            data = struct.pack('<%dH' % (len(words) + 2), len(words) * 2 + 2, plane.size * 2, *words)
            starts.append(len(gamemaps))
            lengths.append(len(data))
            gamemaps += data
        offsets.append(len(gamemaps))
        gamemaps += struct.pack('<3i3H2H16s', *starts, *lengths, 64, 64, name.encode()[:15])
        gamemaps += b'!ID!'
    (path / 'GAMEMAPS.WL6').write_bytes(bytes(gamemaps))
    head = struct.pack('<H', tag) + struct.pack('<100i', *(offsets + [0] * (100 - len(offsets))))
    (path / 'MAPHEAD.WL6').write_bytes(head)


def encode_sprite(indices, mask):
    cols = [x for x in range(SIZE) if mask[:, x].any()]
    first, last = cols[0], cols[-1]
    ncols = last - first + 1
    pool = bytearray()
    posts = []
    for x in range(first, last + 1):
        col = []
        y = 0
        while y < SIZE:
            if mask[y, x]:
                s = y
                while y < SIZE and mask[y, x]:
                    y += 1
                col.append((s, y))
                pool += bytes(indices[s:y, x])
            else:
                y += 1
        posts.append(col)
    header_len = 4 + 2 * ncols
    pos = header_len + len(pool)
    offsets, body = [], bytearray()
    # pixel_pool_it is consumed in post order; the decoder ignores the pool offset in the posts
    for col in posts:
        offsets.append(pos + len(body))
        for s, e in col:
            body += struct.pack('<3H', e * 2, 0, s * 2)
        body += struct.pack('<H', 0)
    return struct.pack('<2H', first, last) + struct.pack('<%dH' % ncols, *offsets) + bytes(pool) + bytes(body)


def write_vswap(path, walls, sprites):
    chunks = []
    for _, img in walls:
        for face, dim in ((0, 1.0), (1, 0.78)):
            idx = quantize(np.clip(img * dim, 0, 255))
            chunks.append(bytes(idx.T.copy().flatten()))  # columns first
    for _, img, mask in sprites:
        chunks.append(encode_sprite(quantize(np.clip(img, 0, 255)), mask))
    count = len(chunks)
    first_sprite = len(walls) * 2
    header = 6 + count * 6
    offsets, pos = [], header
    for c in chunks:
        offsets.append(pos)
        pos += len(c)
    data = struct.pack('<3H', count, first_sprite, count) + struct.pack('<%dI' % count, *offsets) + \
        struct.pack('<%dH' % count, *[len(c) for c in chunks]) + b''.join(chunks)
    (path / 'VSWAP.WL6').write_bytes(data)


def main():
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(RNG_SEED)
    walls = make_walls(rng)
    write_vswap(out, walls, make_sprites())
    maps = [
        make_map(1, 'Stone halls', [1, 2, 7, 12]),
        make_map(2, 'Old library', [4, 3, 8, 7]),
        make_map(3, 'Workshop', [6, 5, 9, 2]),
    ]
    write_maps(out, maps)
    print('wrote', out, len(walls), 'walls,', len(maps), 'maps')


if __name__ == '__main__':
    main()
