# How the two meet

The springs of one body, the bending, the shaders, the camera, the smooth edges and the quality steps are Jelly's, and
[its explanation](https://github.com/AYastrebov/sensus-jelly/blob/main/docs/how-it-works.md) holds here. This is what a second body adds.
All of it was tuned by eye and in a PC simulator. No car has run it.

## The hit (`host/springs.h`)

- The feet stand at x = -0.69 and 0.69; each body is 0.64 in radius. Only the upper parts can meet.
- Every step of 4 ms, `contact()` compares the skins at four heights, from the bending, the second mode and the width of both. Where they overlap, the force is `1300 * depth + 9 * closing speed`, never a pull.
- The force acts on each spring as much as that spring moves the skin at this height (its mode). So a hit at the top bends, and one lower down hardly does. It also feeds `bulge`: what is squashed gets wider.
- The radii there are a little smaller than the flutes, so that they are seen to touch before they push.
- **A boink** is a first touch after at least 60 ms apart, faster than 0.6. It is counted, and throws both up a little and turns them apart.
- **Damping goes from 0.075 to 0.22 while they touch.** Without it, a body held against the other never came to rest: each small hit fed the next.
- The right one's springs are 7 % faster, or both would dance in step.

## The flat side (`wall()` in `host/shaders.h`)

A force alone lets the bodies go through each other in the picture. So there is a surface between them, half way between their skins at each height: the mean of both bendings, moved by the difference of their widths.
Each body stops at it, softly (`0.0003` sets how round the edge of the flat is; at 0.0025 a gap was seen). The normals come from bent neighbours, so the flat side is lit as a flat side.

Because each body stays on its own side, no depth buffer is needed: the one on whose side the camera is, comes last. Each has its own list of triangles, sorted for its place (`tools/gen_mesh.py`).

The skin gets darker near the surface (`v_rest.w`), as each stands in the other's shade.

## Cost

Three draw calls, about 9,400 triangles, against Jelly's two and 6,800. The bodies cover about as many pixels as the single one.

## To change

| To get | Change |
|---|---|
| A harder or softer hit | 1300 in `contact()`. Much more needs shorter steps |
| Easier or rarer boinks | `BESIDE`, in `springs.h` and `gen_mesh.py`, then run the generator |
| Other flavours | the pairs in `mix(..., u_push.w)`, and `GLOW`, `CAST` and their `2` |

Then `make test`: `tests/springs.c` checks the physics alone. And look at the pictures of `make shots`.
