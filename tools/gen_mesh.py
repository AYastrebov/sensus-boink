#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Generate the fluted moulded jelly that host/boink.c draws twice.

This is a development-time generator, not part of the app package. The jelly stands
on y = 0. There is one set of vertices and two lists of triangles, for the left and the
right one, which the fixed camera sees from two sides: triangles that can never face it
are left out, and the rest are sorted far to near once, here. So the host needs neither
a depth buffer nor a sort of its own.
"""
import math
from pathlib import Path

LOBES, PER_LOBE = 10, 10
AROUND = LOBES * PER_LOBE
SCALE = 2.0                         # positions are shorts, 32767 = 2.0; the shader multiplies
EYE = (0.0, 2.6, 5.6)
BESIDE = 0.69                       # as in host/springs.h; EYE: the same camera as in host/shaders.h and touch_body() in host/boink.c
ROOT = Path(__file__).resolve().parents[1]

# the outline, bottom to top: (radius, height)
outline = []
for i in range(6):                  # rounded foot
    a = math.radians(-75 + 85 * i / 5)
    outline.append((0.54 + 0.08 * math.cos(a), 0.08 + 0.08 * math.sin(a)))
for i in range(1, 10):              # side, a little convex
    t = i / 9
    outline.append((0.619 - 0.072 * t + 0.02 * math.sin(math.pi * t), 0.094 + 0.70 * t))
for i in range(1, 12):              # a round shoulder
    a = math.radians(9 + 81 * i / 11)
    outline.append((0.27 + 0.28 * math.cos(a), 0.74 + 0.36 * math.sin(a)))
for i in range(1, 6):               # top, a shallow dimple
    t = i / 5
    outline.append((0.27 * (1 - t), 1.10 - 0.025 * t * t * (3 - 2 * t)))


def smooth(a, b, x):
    t = min(1, max(0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def point(row, angle):
    row = min(len(outline) - 1, max(0, row))
    k = min(len(outline) - 2, int(row))
    f = row - k
    r = outline[k][0] * (1 - f) + outline[k + 1][0] * f
    y = outline[k][1] * (1 - f) + outline[k + 1][1] * f
    lobe = math.sqrt(math.cos(LOBES * angle / 2) ** 2 + 0.04)      # round outside, a crease between
    r *= 1 + 0.13 * smooth(0.15, 0.52, r) * (lobe - 0.72)
    return r * math.cos(angle), y, r * math.sin(angle)


def sub(a, b): return [p - q for p, q in zip(a, b)]
def dot(a, b): return sum(p * q for p, q in zip(a, b))
def cross(a, b): return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]
def unit(a):
    n = math.sqrt(dot(a, a))
    return [p / n for p in a]


verts, normals = [], []
for j in range(len(outline)):
    for i in range(AROUND):
        a = 2 * math.pi * i / AROUND
        verts.append(point(j, a))
        if j == len(outline) - 1:
            normals.append([0, 1, 0])
        else:
            normals.append(unit(cross(sub(point(j + 0.5, a), point(j - 0.5, a)), sub(point(j, a + 0.01), point(j, a - 0.01)))))

def triangles(eye):
    faces = []
    for j in range(len(outline) - 1):
        for i in range(AROUND):
            a, b = j * AROUND + i, j * AROUND + (i + 1) % AROUND
            for f in ((a, a + AROUND, b), (b, a + AROUND, b + AROUND)):
                if len({tuple(round(x, 6) for x in verts[k]) for k in f}) < 3:
                    continue                                        # at the pole
                mid = [sum(verts[k][c] for k in f) / 3 for c in range(3)]
                n = [sum(normals[k][c] for k in f) for c in range(3)]
                if dot(cross(sub(verts[f[1]], verts[f[0]]), sub(verts[f[2]], verts[f[0]])), n) < 0:
                    f = (f[0], f[2], f[1])                          # counter-clockwise from outside
                to_eye = sub(eye, mid)
                if dot(unit(n), unit(to_eye)) > -0.55:              # room for leaning and twisting
                    faces.append((dot(to_eye, to_eye), f))
    return [f for _, f in sorted(faces, key=lambda f: -f[0])]


number, used, indices, counts = {}, [], [], []
for at in (-BESIDE, BESIDE):
    side = triangles((EYE[0] - at, EYE[1], EYE[2]))
    counts.append(len(side))
    for f in side:
        for k in f:
            if k not in number:
                number[k] = len(used)
                used.append(k)
            indices.append(number[k])

lines = [
    '/* SPDX-License-Identifier: MIT */',
    '/* Written by tools/gen_mesh.py; do not edit by hand. */',
    f'#define BOINK_VERTEX_COUNT {len(used)}',
    f'#define BOINK_TRIANGLE_COUNT {sum(counts)}',
    f'#define BOINK_LEFT_TRIANGLES {counts[0]}         /* they come first; the rest are the right one\'s */',
    '/* The last four vertices are the corners of the viewport, for the ground. */',
    'static const BoinkVertex boink_vertices[BOINK_VERTEX_COUNT + 4] = {',
]
rows = []
for k in used:
    p = [round(c / SCALE * 32767) for c in verts[k]]
    n = [round(c * 127) for c in normals[k]]
    rows.append('{{%d,%d,%d,0},{%d,%d,%d,0}}' % (*p, *n))
for x, y in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
    rows.append('{{%d,%d,0,0},{0,0,0,0}}' % (x * 32767, y * 32767))
for i in range(0, len(rows), 4):
    lines.append('  ' + ', '.join(rows[i:i + 4]) + ',')
lines += ['};', 'static const unsigned short boink_indices[BOINK_TRIANGLE_COUNT * 3] = {']
for i in range(0, len(indices), 24):
    lines.append('  ' + ','.join(map(str, indices[i:i + 24])) + ',')
lines += ['};', '']
(ROOT / 'host/mesh.h').write_text('\n'.join(lines), encoding='utf-8')
print(f'wrote host/mesh.h: {len(used)} vertices, {len(indices) // 3} triangles')
