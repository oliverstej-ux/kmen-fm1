# KMEN

![KMEN on the FM-1](docs/card.png)

Free tekno firmware for the **M-VAVE FM-1** groovebox. It plays the moment you switch it on.

- Eight tracks: kick, bass, hat, clap, percussion, acid, stab, drone. 24 sounds each, all of them worked out by the machine, no samples inside.
- A kick on four knobs, six sets of them.
- Eight styles, 142 to 195 BPM, and dice that put them together differently each time.
- Sixteen ways to build a drop.
- Everything stays in key. Eight scenes to a project, sixteen projects.
- A being on the screen that dances to what is playing.

**Play it in the browser:** https://kmen.app · **How to play:** https://kmen.app/play

| | | |
|---|---|---|
| ![Quick guide](docs/guide.png) | ![Before a drop](docs/drop.png) | ![Drops](docs/drops.png) |

## Install

Step by step, over USB from Chrome or Edge: https://kmen.app/install/

**Make a full backup of the flash first**, with [M-Flasher](https://thefirmwarehub.com/kb/). KMEN keeps its projects and settings in the flash from 0xBA000 to 0xFDFFF and may write over what another firmware saved there. It does not read other firmwares' projects. Your backup brings all of it back.

To leave KMEN, install any other firmware over it, or M-VAVE's own. If it does not start: safe mode comes after two failed starts, update mode after four or with REC held at power-on.

It knows both flash chips, `856014` and the newer `B36014`. It answers with the identity `FM-1_236900`.

## Build

You need Python 3 with Pillow and JieLi's toolchain. `base/tools/setup_toolchain.sh` fetches the toolchain; on macOS it runs in Docker or podman ([fm1-base's README](base/README.md) has the details).

```sh
./build.sh     # the package: kmen/build/kmen.fwsc
./test.sh      # the simulator on your computer and all test scripts
```

`kmen/` is KMEN. `base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) at commit `f5a9d4f` with [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `3b42718` in `base/bsp`, both unchanged.

## Licence and thanks

KMEN is under the [MPL-2.0](LICENSE). It stands on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments); every part and its licence is in [base/LICENSING.md](base/LICENSING.md).

The code is written and tested together with Claude, an AI made by Anthropic. Direction, taste and the last word belong to the human who plays KMEN.

This is independent firmware, not M-VAVE's. You install it at your own risk.

Questions, broken things: spiralshawty@gmail.com
