# How the two meet

The spring model comes from [Jelly](https://github.com/AYastrebov/sensus-jelly/blob/main/docs/how-it-works.md).
Here the camera looks along negative y, with z pointing down the screen. The backdrop shader draws the fixed dress form and moving shadows.
Two meshes in front of it bend independently. Vertical drags drive the z spring; a poke pushes into the screen.
All of it was tuned by eye and in a PC simulator. It has run in one car, an IHU 3.2; full screen it showed 58 frames per second there, as its owner reports (0.2.0-beta).

## The hit (`host/springs.h`)

- The panels are centred at x = -0.69 and 0.69; each is 0.65 in radius. Only the upper parts can meet.
- Every step of 4 ms, `contact()` compares the skins at four heights, from the bending, the second mode and the width of both. Where they overlap, the force is `1300 * depth + 9 * closing speed`, never a pull.
- The force acts on each spring as much as that spring moves the skin at this height (its mode). So a hit at the top bends, and one lower down hardly does. It also feeds `bulge`: what is squashed gets wider.
- The radii sample the elliptical profile. Extra damping on the bulge spring during contact prevents sustained oscillation.
- **A boink** is a first touch after at least 60 ms apart, faster than 0.6. It is counted, and throws both up a little and turns them apart.
- **Damping goes from 0.075 to 0.22 while they touch.** Without it, a body held against the other never came to rest: each small hit fed the next.
- The right one's springs are 7 % faster, or both would dance in step.

## The flat side (`wall()` in `host/shaders.h`)

A force alone lets the bodies go through each other in the picture. So there is a surface between them, half way between their skins at each height: the mean of both bendings, moved by the difference of their widths.
Each body stops at it, softly (`0.0003` sets how round the edge of the flat is; at 0.0025 a gap was seen). The normals come from bent neighbours, so the flat side is lit as a flat side.

Because each body stays on its own side, no depth buffer is needed: the one on whose side the camera is, comes last. Each has its own list of triangles, sorted for its place (`tools/gen_mesh.py`).

The skin gets darker near the surface (`v_rest.w`), as each stands in the other's shade.

## Cost

Three draw calls, 11,599 panel triangles and two for the backdrop. The quality steps drop multisampling, satin sheen, then resolution.

## To change

| To get | Change |
|---|---|
| A harder or softer hit | 1300 in `contact()`. Much more needs shorter steps |
| Easier or rarer boinks | `BESIDE`, in `springs.h` and `gen_mesh.py`, then run the generator |
| Other flavours | the `finish()` functions in `host/shaders.h` |

Then `make test`: `tests/springs.c` checks the physics alone. And look at the pictures of `make shots`.
