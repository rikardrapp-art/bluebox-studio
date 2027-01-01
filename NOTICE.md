# Notice

bluebox:studio, by Riko Mods, is an unofficial modification of the 1010music
bluebox desktop firmware 1.5.2. It is based on Cobalt 1.3 by sbsmnt. It is not
made, endorsed or supported by 1010music, and not affiliated with 1010music.

The official firmware is proprietary to 1010music and is not distributed
here. The patchers only work on a copy of the original firmware that you
supply, and they verify it before writing anything. No licence over 1010music
firmware is granted or implied.

## Licence

Copyright (C) 2026 sbsmnt and the Cobalt contributors.
Changes for bluebox:studio, made in December 2026: Copyright (C) 2026 Riko Mods.

bluebox:studio is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License, version 3, as published by the Free
Software Foundation. It is distributed without any warranty; without even the
implied warranty of merchantability or fitness for a particular purpose. The
full text is in [LICENSE](LICENSE).

Cobalt and BlueLex are both licensed under the GPL-3.0. The licence does not
cover 1010music's firmware, including the short original byte sequences the
patchers hold so that they can check and restore your file.

A patched `BLUEBOX.BIN` contains 1010music's firmware, so don't share it. Share
the patcher instead.

## Attribution

bluebox:studio starts from **Cobalt 1.3**, the bluebox desktop mod by sbsmnt:
https://github.com/sbsmnt/bluebox-cobalt-mod. The effects, inserts, scenes,
Out 2 clock, meters, themes, patchers and most of the MIDI features are
Cobalt's work. Added here: the EDIT timeline and clips, punch and loop
recording, automation, LFOs, FX return ducking, the external insert, Post
Bypass, MIDI Controls, Hear Inputs and Gate Learn. Cobalt's synth tracks and DJ
EQ are removed. Please report problems with bluebox:studio here, not to Cobalt.

The rest of this section is Cobalt's own notice.

Parts of Cobalt were adapted from **BlueLex**, the modded firmware for the
1010music Bluebox Euro by lexnels:
https://github.com/lexnels/bluelex-bluebox-euro (reviewed at commit
`c30be5586ec5e81bdeeebfcf7027697e6cb56619`).

Adapted from BlueLex, with every desktop address, hook and call site traced
independently:

- the CPU load indicator (M7 profiler hook and header meter);
- the MAIN → B compressor level and the compressor meter UI approach;
- master saturation (curve and block ramp);
- delay pitch and the delay send to reverb, including the FX-panel placement
  and native list construction.

BlueLex is licensed under the GNU General Public License v3.0.

Cobalt's own work includes the compressor gain-reduction meters, the FX1
delay modes (Delay, Granular, Tape, Ducked, Reverse), the FX2 Gazer reverb,
the per-track noise gate, tape-style master saturation, the overdub recording
fix, the theme editor and the browser and Python patchers.

Cobalt's own work also includes the track
inserts (drive, filter, frequency shifter and resonator bank), the Out 2
clock, scenes, the MIDI features and the User Settings page.

## Contributions

- Phones Src AUTO, cue icons and greyed unconfigured tracks (v1.2): Milan
  Wulf, [pull request #1](https://github.com/sbsmnt/bluebox-cobalt-mod/pull/1).
- SAT insert type: the per-track saturation (Soft curve morphing into an
  overdriven hard clip, with its drive and level compensation) by Alex
  Bonhomme, [pull request #7](https://github.com/sbsmnt/bluebox-cobalt-mod/pull/7),
  integrated as a DRV insert type (Tone is its Curve).
