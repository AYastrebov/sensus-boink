# Booboink

An interactive 3D bust in a bikini top for Volvo Sensus head units (IHU, Windows Embedded Compact 7 with Qt 5.1): drag one side of the bodice into the other and it boinks. **It has run in one car, an IHU 3.2** (0.2.0-beta; 0.2.0 is the same program). No report from a car yet names 0.2.1-beta or 0.2.1. Nobody has tried it on a 3.0 or 3.1.

> [!CAUTION]
> For adults. Unofficial software can permanently damage a head unit. You use this at your own risk, and only while parked.

| At rest | Boink | Liquid metal | Stress map |
|---|---|---|---|
| ![Red satin halter top](images/boink-full.png) | ![Left panel pressed into the right](images/boink-hit.png) | ![Silver and gold](images/boink-metal.png) | ![Stress map](images/boink-stress.png) |

The pictures are from the simulator on a PC, and so is the speed in them.

- Drag one into the other, or away and let go: it swings back and hits. Up or down lifts or lowers it, a poke makes a dent. One finger.
- It counts the boinks since it was opened.
- **Next look** goes through Studio, soap bubble, liquid metal and a stress map, which shows where the skin is pulled and pressed.
- If the unit is too slow, it leaves out smooth edges, then the satin sheen, then resolution. The line at the bottom says how fast it is and what is left out.
- It makes no sound, does not go online, and asks the car nothing. It cannot tell whether the car drives: **do not use it while driving.**

[How the two meet](docs/how-it-works.md). The single one is [Jelly](https://github.com/AYastrebov/sensus-jelly).

## Install

With [Homebrew](https://github.com/aaayd/SPAppstore) on the unit: **Repositories**, **Add repository**, type `AYastrebov/sensus-apps`, **Add**. Then **Apps**, **Booboink**, **Install**, while parked. It is listed for the IHU 3.2.
The package of each version is also on the [releases](https://github.com/AYastrebov/sensus-boink/releases) page, as the zip that Homebrew takes. [What changed in each version](CHANGELOG.md).
Read [what to know first](https://github.com/AYastrebov/sensus-apps#readme), above all with an IHU 3.0 or 3.1.

## Building

On Linux, with clang, lld, llvm, make, Python 3 and uv; ImageMagick for the icons. The view program, the build and the simulator are [sensus-kit](https://github.com/AYastrebov/sensus-kit), pinned in `kit/`:

```sh
git clone --recursive https://github.com/AYastrebov/sensus-boink
cd sensus-boink
make            # build/pkg, the package
make test       # the program in the simulator, the page in the PC's Qt: every line must say PASS
make run-local  # by hand in the simulator: F full screen, T tile, H hide
make shots      # the pictures above, in build/shots
make dist       # the package as a zip
```

## Licences

This app: MIT, `LICENSE`. The springs and the finishes owe much to [Booboink](https://github.com/SlimeCodex/Booboink) by SlimeCodex (MIT): `THIRD-PARTY.md`, which also has the other people's parts. `tools/ihu-tile-sim.py`, for the tests only, is GPL 3.0. Not affiliated with Volvo.
