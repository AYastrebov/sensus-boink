#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Front-facing bodice panels. Local y points out of the chest, z down.
Sort once for the fixed camera; no depth buffer on the tile.
"""
import math
from pathlib import Path

AROUND = 80
SCALE = 2.0
EYE = (0.0, 6.0, 0.0)
BESIDE = 0.69
ROOT = Path(__file__).resolve().parents[1]

# A rounded lower cup and a longer, gently sloping upper panel.
ROWS = 40


def point(row, angle):
    a = (min(ROWS - 1, max(0, row)) - 9) * math.pi / 60
    r, y = 0.65 * math.cos(a), 0.55 + 0.55 * math.sin(a)
    z = r * math.sin(angle)
    # Lower the apex and flatten the slope towards the collarbone.
    return r * math.cos(angle), y, z + 0.19 - 0.32 * (1.1 - y) - 0.22 * min(z, 0)**2


def sub(a, b): return [p - q for p, q in zip(a, b)]
def dot(a, b): return sum(p * q for p, q in zip(a, b))
def cross(a, b): return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]
def unit(a):
    n = math.sqrt(dot(a, a))
    return [p / n for p in a]


verts, normals = [], []
for j in range(ROWS):
    for i in range(AROUND):
        a = 2 * math.pi * i / AROUND
        verts.append(point(j, a))
        if j == ROWS - 1:
            normals.append([0, 1, 0])
        else:
            normals.append(unit(cross(sub(point(j + 0.5, a), point(j - 0.5, a)), sub(point(j, a + 0.01), point(j, a - 0.01)))))

def triangles(eye):
    faces = []
    for j in range(ROWS - 1):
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
