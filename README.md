<img src="docs/icon.png" width="128" height="128" alt="A deer skull with one green eye over a green whirl">

# KMEN

Free tekno firmware for the **M-VAVE FM-1** groovebox. It plays the moment you switch it on.

- Eight tracks: kick, bass, hat, clap, percussion, acid, stab, drone. 24 sounds each, all of them worked out by the machine, no samples inside.
- A kick on four knobs, six sets of them.
- Eight styles, 142 to 195 BPM, and dice that put them together differently each time.
- Sixteen ways to build a drop.
- Everything stays in key. Eight scenes to a project, sixteen projects.
- A being on the screen that dances to what is playing.

**[Play it in the browser](https://kmen.app)** · **[Watch the film](https://kmen.app/#film)** · **[Manual](docs/MANUAL.md)** · **[Cheat sheet, one A4](docs/cheatsheet.pdf)** · **[Download](https://github.com/oliverstej-ux/kmen-fm1/releases/latest)** · **[Instagram](https://www.instagram.com/kmen.app/)** · **[YouTube](https://www.youtube.com/@kmen_app)**

| Before you press PLAY | It dances | Before a drop | Sixteen drops |
|---|---|---|---|
| ![Quick guide on the main screen](docs/guide.png) | ![The being dances while the groove plays](docs/dance.png) | ![Its bones lie down into a figure](docs/drop.png) | ![The DROPS page](docs/drops.png) |

## How to play

![The FM-1 panel with what every control does in KMEN](docs/controls.png)

1. **Press PLAY.** The groove is ready. Hold PLAY and the autopilot plays for you.
2. **White keys 1 to 8** bring tracks in and out: kick, bass, hat, clap, perc, acid, stab, drone.
3. **Turn ALGORITHM** to take a track in your hand. The four knobs shape it, white keys 9 to 16 change its pattern.
4. **Press ENV** for a whole new groove. Hold SAVE to get the old one back.
5. **Hold black keys 1 to 10** for effects, as long as you hold.
6. **Hold black key 11**, the tension climbs. Let go and the drop lands.

Lost? **HOME** is the main screen, always. **Hold SEL** and the screen says what the keys do. The rest is in the [manual](docs/MANUAL.md) and on the [cheat sheet](docs/cheatsheet.pdf).

## Install

Step by step, over USB from Chrome or Edge: https://kmen.app/install/

**Make a full backup of the flash first**, with [M-Flasher](https://thefirmwarehub.com/kb/). KMEN keeps its projects and settings in the flash from 0xBA000 to 0xFDFFF and may write over what another firmware saved there. It does not read other firmwares' projects. Your backup brings all of it back.

To leave KMEN, install any other firmware over it, or M-VAVE's own. If it does not start: safe mode comes after two failed starts, update mode after four or with REC held at power-on.

It knows both flash chips, `856014` and the newer `B36014`. It answers with the identity `FM-1_236900`.

## Questions

**Will it eat my projects?** What other firmwares saved, possibly. That is what the backup is for.

**Does it use samples?** No. Every sound is worked out while it plays, the voices on the radio too.

**Can I use it without knowing scales?** Yes. Everything stays in key.

**Something moves and I didn't touch it.** The screen says what, in green at the top. SEL + HOME stops all of it.

**It crashed.** Don't switch it off. Open https://kmen.app/install/, "Report a problem" reads the crash record. Send it in an [issue](https://github.com/oliverstej-ux/kmen-fm1/issues) with what you were doing.

## Build

You need Python 3 with Pillow and JieLi's toolchain. `base/tools/setup_toolchain.sh` fetches the toolchain; on macOS it runs in Docker or podman ([fm1-base's README](base/README.md) has the details).

```sh
./build.sh     # the package: kmen/build/kmen.fwsc
./test.sh      # the simulator on your computer and all test scripts
```

`kmen/` is KMEN. `base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) at commit `f5a9d4f` with [felucca-bsp](https://github.com/hugelton/felucca-bsp) at `3b42718` in `base/bsp`, both unchanged.

## Licence and thanks

KMEN is under the [MPL-2.0](LICENSE). It stands on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments); every part and its licence is in [base/LICENSING.md](base/LICENSING.md).

KMEN is by spiralshawty. The code is written and tested together with Claude, an AI made by Anthropic. Direction, taste and the last word belong to the human who plays KMEN.

This is independent firmware, not M-VAVE's. You install it at your own risk.

Questions, broken things: spiralshawty@gmail.com

Videos and new drops: [Instagram @kmen.app](https://www.instagram.com/kmen.app/) and [YouTube @kmen_app](https://www.youtube.com/@kmen_app)
