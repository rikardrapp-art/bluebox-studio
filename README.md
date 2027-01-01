
<p align="center">
  <a href="https://rikardrapp-art.github.io/riko-mods/bluebox.html"><img src="assets/readme/hero.svg" alt="bluebox:studio, a firmware mod for the 1010music bluebox desktop" width="900"></a>
</p>

<p align="center">
  <b>A full multitrack studio inside your 1010music bluebox desktop. By Riko Mods.</b>
</p>

<p align="center">
  <a href="https://rikardrapp-art.github.io/riko-mods/bluebox-patcher.html"><b>Open the patcher</b></a> ·
  <a href="MANUAL.md">Manual</a> ·
  <a href="BRUKSANVISNING.md">Bruksanvisning (svenska)</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="#faq">FAQ</a>
</p>

bluebox:studio is a free firmware mod. Record, cut, arrange and automate a whole
song on the box itself, and keep every original take. The patcher runs in your
browser: it takes your own copy of the official 1.5.2 firmware and writes a new
`BLUEBOX.BIN`. Nothing is uploaded, no firmware is distributed here, and the
same page turns the modded file back into the exact official one.

> [!WARNING]
> Unofficial, based on [Cobalt](https://github.com/sbsmnt/bluebox-cobalt-mod),
> and not affiliated with 1010music. Keep a copy of your original firmware and
> back up your projects before installing.

## What it adds

| Area | Features |
|---|---|
| **Arranging** | [Timeline and clips](MANUAL.md#edit-timeline-and-clips): split, copy, cut, paste, trim, move, slip, repeat, fade and mute, with markers and up to 1024 steps of undo |
| **Recording** | [Punch and loop](MANUAL.md#recording) · [Post Bypass](MANUAL.md#rec-source-post-bypass), so effects are not heard twice · takes of the master · Hear Inputs and Auto Disarm |
| **Movement** | [Automation](MANUAL.md#automation) of four knobs per track · [four LFOs](MANUAL.md#lfos) · [ducking on FX1 and FX2](MANUAL.md#fx-return-ducking) |
| **Hardware** | [Outboard effects as inserts](MANUAL.md#external-insert-on-out-2) on Out 2 · MIDI Controls for a controller, with its lights · [Gate Learn](MANUAL.md#gate-learn) for noisy machines |
| **Projects** | A [DEFAULT template](MANUAL.md#user-settings-and-the-default-template) that Save leaves alone · safe saving |

**From Cobalt**, by sbsmnt: [track inserts](MANUAL.md#track-inserts),
[noise gate](MANUAL.md#noise-gate), [delay modes and spectral
effects](MANUAL.md#fx1-delay-modes), the [Gazer reverb](MANUAL.md#fx2-gazer-reverb),
[master saturation](MANUAL.md#master-saturation), [meters](MANUAL.md#meters),
[scenes](MANUAL.md#scenes), [Phones AUTO cue](MANUAL.md#phones-auto-cue),
[MIDI Learn](MANUAL.md#midi), the [Out 2 clock](MANUAL.md#out-2-clock) and
[themes](MANUAL.md#themes). Cobalt's synth tracks and DJ EQ are removed: this is
a mixer and recorder for external gear. If you want them, use Cobalt.

<p align="center">
  <img src="assets/readme/screens-synthwave.svg" alt="MIXER, EQ and MAIN screens in the Synthwave theme (patcher preview)" width="100%">
  <br><sub>The Synthwave theme, as previewed in the patcher</sub>
</p>

## Install

1. Open the [patcher](https://rikardrapp-art.github.io/riko-mods/bluebox-patcher.html), or
   `patch_bluebox.html` from this repository, in any modern browser.
2. Drop the **original official desktop 1.5.2 `BLUEBOX.BIN`** on the drop zone.
   Other versions and already patched files are refused.
3. Pick a theme or build your own, then **Verify and prepare download**.
4. On the bluebox, choose TOOLS → DiskMode, or use a card reader, and copy the
   new `BLUEBOX.BIN` to the card.
5. Eject the card, switch the power off, then hold A while you switch it on.
6. Check the version: the start-up screen reads **1.5.2 Studio 1.0**, and the
   middle field at the top of TOOLS shows **STUD 1.0**.

**Going back:** tick **Restore the original** on the same page and choose your
modded `BLUEBOX.BIN`. The page rebuilds the exact official 1.5.2 file.

<details>
<summary>Command-line patcher</summary>

```sh
python3 patch_bluebox.py /path/to/BLUEBOX.BIN --check
python3 patch_bluebox.py /path/to/BLUEBOX.BIN --output /path/to/new/BLUEBOX.BIN
python3 patch_bluebox.py /path/to/BLUEBOX.BIN --theme themes/synthwave.json --output /path/to/new/BLUEBOX.BIN
python3 patch_bluebox.py /path/to/studio/BLUEBOX.BIN --restore --output /path/to/original/BLUEBOX.BIN
```

</details>

## FAQ

**Which bluebox does it work with?**
The bluebox desktop with the official firmware 1.5.2 only. For the bluebox Euro,
see [BlueLex](https://github.com/lexnels/bluelex-bluebox-euro).

**Where do I get the 1.5.2 firmware?**
From [1010music's downloads](https://1010music.com/downloads).

**How do I come from Cobalt, or from an older build of this mod?**
Patch your original 1.5.2 `BLUEBOX.BIN` with the new page. If you no longer have
it, use **Restore the original** on the page your current file was made with.

**It beeps, restarts or loses audio.**
Use a power adapter of at least 3 A and a fast card (A2).

**Something doesn't work. Where do I report it?**
Open an [issue](https://github.com/rikardrapp-art/bluebox-cobalt-riko/issues) with what you did, what you expected and the version
from the start-up screen. Please don't report it to Cobalt.

## Contributing

[CONTRIBUTING.md](CONTRIBUTING.md) explains how to build from source with the
Arm GNU Toolchain 13.2.Rel1 and how to run the emulator tests.

## Credits

bluebox:studio is built on **[Cobalt](https://github.com/sbsmnt/bluebox-cobalt-mod)**
1.3 by sbsmnt, and much of what you get is Cobalt's work. Cobalt in turn builds
on **[BlueLex](https://github.com/lexnels/bluelex-bluebox-euro)** by lexnels.
Phones AUTO cue is by [Milan Wulf](https://github.com/milanwulf), and the SAT
saturation by [Alex Bonhomme](https://github.com/alexbonhomme).
[NOTICE.md](NOTICE.md) has the full attribution and disclaimer.

## Licence

bluebox:studio is free software under the [GNU General Public License v3.0](LICENSE),
like Cobalt and BlueLex. It comes without any warranty, and you use it at your own
risk. 1010music's firmware is not covered and not included. Don't share a patched
`BLUEBOX.BIN`: share the patcher instead.
