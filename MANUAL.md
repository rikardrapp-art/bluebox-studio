# Cobalt user manual

Every feature Cobalt adds to the bluebox desktop (firmware 1.5.2), control by
control. For installing, see the [README](README.md#install); for what changed
in each version, the [CHANGELOG](CHANGELOG.md).

## Contents

- [FX1 delay modes](#fx1-delay-modes)
- [FX2 Gazer reverb](#fx2-gazer-reverb)
- [FX return ducking](#fx-return-ducking)
- [Track inserts](#track-inserts)
- [Noise gate](#noise-gate)
- [Phones AUTO cue](#phones-auto-cue)
- [Master saturation](#master-saturation)
- [Meters](#meters)
- [Out 2 clock](#out-2-clock)
- [Overdub recording fix](#overdub-recording-fix)
- [EDIT: range, loop and markers](#edit-range-loop-and-markers)
- [External insert on Out 2](#external-insert-on-out-2)
- [Rec Source Post Bypass](#rec-source-post-bypass)
- [Scenes](#scenes)
- [MIDI](#midi)
- [User Settings and the DEFAULT template](#user-settings-and-the-default-template)
- [Themes](#themes)

## FX1 delay modes

Open FX1 and press **B** to choose the mode. The list has two pages: **Delay** (Delay, Warp, Granulr, Tape, Ducked, Reverse) and **Spectral** (Stasis, Flux, Spiral). Press **A** while the list is open to switch pages (the header reads **FX1 / Delay** or **FX1 / Spectral**). The list opens on the page of the current mode. Each mode shows its own
controls on the FX1 panel; switching modes keeps every mode's settings.

### Delay

The stock 1.5.2 delay, unchanged and bit-identical. New projects start here.

| Control | What it does |
|---|---|
| Time | Delay time in ms, or a note division (such as 1/4T) when BEAT is on |
| FEEDB | How much of each repeat is fed back (more repeats) |
| FILT | Turns the delay's filter on |
| CUTOF / WIDTH | Filter frequency and width |
| BEAT | Syncs Time to the project tempo |
| PING | Ping-pong repeats between left and right |
| QUAD | The stock quad delay layout |

### Warp delay (panel title: Warp)

The stock delay with three extra controls:

| Control | What it does |
|---|---|
| Pitch | Shifts every repeat by −12 to +12 semitones (the toggle turns it on), so repeats climb or fall in pitch as they feed back |
| Drift | Tape-style wow: a slow 0.6 Hz wobble plus a random wander, up to about ±2.5 % pitch at full |
| To Rev | Sends the repeats into FX2, so the echoes are reverberated |

### Granulr (Granular)

Records the last 2 seconds into a buffer and replays it as up to four
overlapping grains. When fully wet, the stock delay engine is paused to save
CPU.

The buffer only records while Granulr or Reverse is the FX1 mode, so the other
modes cost no CPU for it. Switching to Granulr or Reverse (also by a scene)
starts with an empty buffer: the grains come in as new audio arrives, within
a fraction of a second at the default Position.

| Control | What it does |
|---|---|
| Position | How far back in the 2-second buffer grains start: 0 % is the most recent audio, 100 % the oldest |
| Size ms | Grain length, 20–250 ms |
| Density | How many grains overlap, 1–4 (more is smoother and denser) |
| Pitch | Grain pitch, −12 to +12 semitones |
| Jitter | Randomises each grain's start position around Position |
| Feedback | Feeds grains back into the buffer (up to 95 %) for evolving clouds |
| To Rev | Send to the FX2 reverb |
| Freeze | Stops recording: grains keep playing from what is already in the buffer |
| Reverse | Grains play backwards |

With jitter or pitch the grains are mixed by power, so jittered settings stay
as loud as plain ones.

### Tape

A tape echo: every repeat passes through saturation and filters inside the
feedback loop, so repeats get darker, thinner and more driven as they decay.

| Control | What it does |
|---|---|
| Time / FEEDB | Delay time and feedback, as on Delay |
| Drift | Wow and flutter, as on Warp |
| Drive | Saturation of each repeat (takes WIDTH's place). Quiet tails are not boosted, so drive adds grit without runaway feedback |
| Lo C | Low cut inside the loop: each repeat loses a little more low end. 20 Hz is Off |
| Hi C | High cut inside the loop, 500 Hz–16 kHz: each repeat gets a little darker |
| To Rev | Send to the FX2 reverb |
| BEAT / PING / QUAD | As on Delay |
| WILD | Adds pre-drive damping and extra regeneration in the loop, for a less polite, more unstable echo |

Tape bypasses the stock filter (no FILT), and your FILT setting is kept for
the other modes.

### Ducked

A delay whose repeats duck while you play and swell back in the gaps.

| Control | What it does |
|---|---|
| Duck | How much the repeats are turned down while the FX1 input is loud (takes WIDTH's place) |
| Release ms | How quickly the repeats come back after the input stops, 20–2000 ms (takes Drift's place) |
| Pitch / To Rev | As on Warp |
| Time / FEEDB / FILT / CUTOF / BEAT / PING / QUAD | As on Delay |

Only what you hear is ducked: the feedback loop keeps running underneath, so
the echoes are all there when they swell back.

### Reverse

Plays the input backwards in overlapping segments.

| Control | What it does |
|---|---|
| Segment ms | Length of each reversed slice, 40–600 ms (a note division when BEAT is on) |
| Feedback | Feeds reversed audio back for repeated reverse echoes |
| Tone | Low-pass on the reversed sound, from dark (200 Hz) to open (10 kHz) |
| Pitch | −12 to +12 semitones |
| To Rev | Send to the FX2 reverb |
| BEAT | Syncs Segment to the project tempo |

### Stasis

![Stasis in SNAP mode: each step holds the sound from just before it](assets/readme/stasis.svg)

FX1 → B → Spectral → **Stasis**: a spectral freeze. It takes a snapshot on every **Time** step, and **Freeze** holds one for as long as it's on. Each snapshot is the sound from just before, held as a smooth, endless sustain. It isn't a repeating grain, so there's no loop buzz. It covers about 150 Hz to 16 kHz: lower and higher frequencies are left out (−6 dB at about 141 Hz and 16 kHz), which saves CPU and keeps the hold out of the bass.

| Control | What it does |
|---|---|
| Freeze | Captures and holds by hand, as on the delays, whatever Time is set to. Pressing again after Off captures again. The hold starts about 40 ms after the press, with the sound from just before it. While it's on, Snap and Chop pause; letting go returns to them |
| Time | 1/64, 1/32, 1/16, 1/8 (the default), 1/4, 1/2 or 1 bar. Stasis runs on its own like a synced delay: on the transport's beats while it plays, at the project tempo while it's stopped. At 1/64 a step is shorter than a capture, so Snap takes a new snapshot about every second step; Chop still chops on every 1/64 |
| Mode | **SNAP**: a new snapshot every step, so the hold always sounds and changes on each boundary (each step holds the sound from just before it). **CHOP**: the hold sounds on every other step and fades out in between, with a new snapshot for each open step |
| Fade | How fast the hold swells in and dies away, 10 ms to 4 s. In Chop mode, a short Fade gives clean chops |
| Wandr | 0 is an exact, still hold. The first half of the knob makes the pitch wander, like a slow ensemble, up to about ±50 cents at the middle. The top half scatters the partials on top of that, into a washy, grainy cloud |
| Tone | Tilts the hold darker (left) or brighter (right), flat in the middle; starts at 3/4 (bright). It changes the colour, not the overall loudness |
| Level | Level of the hold: about the input level in the middle, up to +6 dB. A soft limit keeps peaks under 0 dBFS |
| To Rev | Send to the FX2 reverb, so the hold can be reverberated |

**Encoders:** Fade / Time, Wandr / Tone, Level, Mode / To Rev, top / bottom from the left; the Freeze toggle on the left.

**XY pad:** on the XY screen, the FX1 pad (labelled **SPECTRAL** in the spectral modes, DELAY otherwise) moves **Tone** (X, dark to bright) and **Wandr** (Y, still to scattered).

**How it sounds:**
- Held tones keep their exact pitch.
- A chord holds as steadily as it played.
- Each held note sounds as it did when it was captured: the hold is built from the 43 ms before.

**Silence:** until its first snapshot, Stasis returns silence (the stock delay doesn't play in this mode).

**CPU:** holding costs about 9k emulator instructions per block (about 11.5k with Wandr up). Snap at 1/32, which captures all the time, averages about 16k, peaking at 22k. The work is spread evenly over each block by its measured cost, so there are no spikes.

### Flux

FX1 → B → Spectral → **Flux**: a spectral blur, the moving counterpart to Stasis. It smears what you send into a moving wash, like a spectral reverb: each part of the spectrum glides towards the new sound over the Blur time, so notes melt into each other. It covers the same 150 Hz to 16 kHz band as Stasis, on the same engine and memory.

| Control | What it does |
|---|---|
| Blur | How long the smear is, 20 ms to 10 s. Short sounds come back quieter and longer. At full, the input is ignored and the blurred sound holds forever: turn it up to full to freeze the wash |
| Wandr | As on Stasis: the first half wanders the pitch (up to about ±50 cents), the top half scatters the partials into a diffuse wash |
| Tone | Tilts the wash darker (left) or brighter (right), flat in the middle; starts at 3/4 (bright). It changes the colour, not the overall loudness |
| Level | Level of the wash: about the input level in the middle (starts at −5 %), up to +6 dB. A soft limit keeps peaks under 0 dBFS |
| To Rev | Send to the FX2 reverb |

**Encoders:** Blur / Wandr, Tone / Level, To Rev, top / bottom from the left.

**XY pad:** the SPECTRAL pad moves **Blur** (X, short to a held wash at the right edge) and **Wandr** (Y).

**CPU:** Flux analyses and resynthesises all the time, so it costs more than a Stasis hold: about 15.5k emulator instructions per block, peaking at 19k (18k / 22k with Wandr up). With nothing sent and the tail gone, it costs almost nothing.

### Spiral

![Spiral: every repeat is shifted by the same number of Hz again](assets/readme/spiral.svg)

FX1 → B → Spectral → **Spiral**: a frequency-shift delay. Every repeat is shifted by the same number of Hz again, so the echoes climb (or fall) in an endless barber-pole spiral, turning metallic and bell-like as they go. It's the stock delay with the SPEC insert's frequency shifter inside the feedback loop, so it needs no FFT.

| Control | What it does |
|---|---|
| Time / FEEDB | Delay time and feedback, as on Delay. More feedback, more turns of the spiral |
| Shift | How far each repeat moves, from about 0.1 Hz to 2.5 kHz: right of centre rises, left falls, the centre is no shift (plain repeats). A few Hz gives slow, phasing spirals; tens to hundreds of Hz turn the repeats inharmonic. The value shows in Hz while you turn it. Starts at about +77 Hz |
| SPRD | Stereo spread: the left repeats rise and the right ones fall by the same Shift |
| Drift | Wow and flutter, as on Warp |
| FILT / CUTOF / WIDTH | The stock filter, inside the loop: keeps long spirals from getting harsh |
| To Rev | Send to the FX2 reverb |
| BEAT | Syncs Time to the project tempo, as on Delay |

Spiral has no PING or QUAD: it runs without them, and your PING / QUAD settings come back in the other modes.

**Level:** a soft limit inside the loop keeps the repeats under 0 dBFS, even with Shift at the top and FEEDB at full. At full FEEDB the spiral fades very slowly rather than holding forever.

**XY pad:** the SPECTRAL pad moves **Shift** (X: the centre is no shift, left falls, right rises) and the filter **Cutoff** (Y, heard with FILT on). In the other FX1 modes the pad stays stock: DELAY, moving Cutoff and Width.

**CPU:** about 5k emulator instructions per block more than plain Delay; like Stasis and Flux it skips the Granular history the other delay types keep filling.

## FX2 Gazer reverb

FX2 → B → **Gazer**: a large, modulated shoegaze reverb with a fuzz stage in
front.

| Control | What it does |
|---|---|
| Saturate | Fuzz before the reverb: clean at 0, about 7 dB of drive at 35 %, pedal-style fuzz at the top. Output level stays constant |
| Size | Room size and decay, from about 3 s to about 40 s |
| Diffusion | How much the sound is smeared before it enters the reverb; higher is smoother |
| Mod Depth | Pitch modulation of the reverb tail (chorus-like shimmer) |
| Rate mHz | Modulation speed, 10–2000 mHz (0.01–2 Hz) |
| Hi C / Lo C | High and low cut on the sound going into the reverb |

## FX return ducking

> Not yet tested on hardware (branch `duck`).

The FX1 (delay) and FX2 (reverb) returns can each duck, like the stock
track sidechain: the return is turned down when a kick, a clock step or a
MIDI note arrives, then swells back. It works on every delay mode and every
reverb style, Gazer included, and comes after the FX, so tails keep running
underneath.

The **Duck** pages come after XY on the **FX** button: FX goes FX1 → FX2 → XY →
FX1 Duck → FX2 Duck → FX1. **A** on the FX pages is stock (the knob groups).
The settings are saved with the project, in scenes, and can be MIDI-learned.

| Control | What it does |
|---|---|
| Duck Src | **Off**, **Track 1–12** (that track's input level), **Clock 1/16 … 1 bar** (the transport's steps, while it plays) or **MIDI Ch 1–16** (any note-on on that channel) |
| Thresh | Track sources only: the level, −60 to 0 dB, at which the track ducks the return |
| Depth | How far the return goes down: 100 % is silence, 50 % is −6 dB |
| Attack ms | 0–500 ms to reach full depth |
| Hold ms | 0–1000 ms held at full depth (for a track: after its level falls under Thresh) |
| Release ms | 10–2000 ms back to full level |

**CPU:** one envelope per FX and one multiply per sample. Off costs nothing.
A track source uses the level scan the Gate already does.

## Track inserts

![Where the insert sits in the track chain](assets/readme/chain.svg)

Every track has an insert effect after its EQ and gate. On TRACK, **A**
cycles the native left and right controls, then the insert's left and
right controls. **INSRT** switches the insert on (it is off on a new track).
The group button beside it (**DRV**, **FLTR**, **SPEC**) chooses the group,
and the type knob steps through its types. Changing type or switching off
fades through dry, so nothing clicks.

| Group | Types | Knobs |
|---|---|---|
| **DRV** | **CLIP** (hard clip, dirtier over the top of Drive), **SAT** (soft saturation that **CURVE** morphs into an overdriven hard clip, level-matched), **FOLD** (wavefolder), **WRAP** (wrap-around, anti-aliased) | Drive, Tone (**CURVE** on SAT), Mix, Output |
| **FLTR** | **LP**, **BP**, **HP**: resonant filters. **DJ**: one knob, centre off, left low-pass, right high-pass | Cutoff (shown in Hz), **RES** (resonance, up to squelchy), **ENV** (envelope follower: right opens the filter on loud hits, left closes it), Output |
| **SPEC** | **SHFT**, **SPRD**, **RING**: frequency shifter | **Shift** (0 Hz at the centre, up to about ±2.5 kHz), **FDBK** (feedback, up to 95 %), Mix, Output |
| **SPEC** | **HARM**, **CHRD**, **BELL**: resonator bank | **Pitch** (C1–C7), **Decay** (50 ms–12 s), Mix, Output, and **Chord** for CHRD |

**Frequency shifter.** It moves every partial by the same number of Hz.
Harmonic sounds turn metallic, small shifts swirl and phase, and feedback
gives a rising or falling barber-pole effect.
- **SHFT:** shifts the whole track.
- **SPRD:** shifts left and right in opposite directions. A mono track plays
  it as SHFT.
- **RING:** ring modulation, with both sidebands.

**Resonator bank.** Eight tuned resonators ring at the Pitch note, fed by
the track, spread across the stereo field.
- **HARM:** the harmonic series.
- **CHRD:** a chord. Chord picks MIN9, MAJ9, MIN7, MAJ7, SUS, 5THS, 4THS or
  DIM, on the top-right encoder of the right page.
- **BELL:** bell partials.

![CHRD resonator bank: MIN9 on C2](assets/readme/insert-chrd.svg)

Higher partials decay sooner, and a gentle limiter keeps loud input in
check. Tails ring out naturally after the input stops. Once a tail has
faded completely, the resonator stops using CPU until sound comes back.

**Captions.** The SPEC knobs show their name at rest and their value while
turning or while a mapped CC moves them.

**Saving, scenes and cost**
- Insert settings are saved per track and captured by scenes, and every
  knob except the type can be MIDI-learned.
- A drive or filter costs about 1–2 % CPU per track, a shifter about 3 %
  (stereo) and a resonator about 2 %.

## External insert on Out 2

Sends one track out on Out 2, through a hardware effect, and back in on an
input in the track's place. The settings are on the main channel's settings
page, under **OUT2 Mode**:

| OUT2 Mode | Rows |
|---|---|
| Stereo | **OUT2 Insert** (Off, Track 1–12), **OUT2 Ins Pos** (Input, Track) and **OUT2 Return** (any input: In1, In1L, In1R, In1 L+R … In6 L+R): one stereo insert |
| Mono | also **OUT3 Insert**, **OUT3 Ins Pos** and **OUT3 Return**: two mono inserts, OUT2 on Out 2 left and OUT3 on Out 2 right |

- One input pair is enough for two mono inserts: return them on In6L and In6R.
- **Ins Pos Input** (the default): the effect is on the track's input. You
  hear it while monitoring and it is recorded; takes play back without going
  through it again, also with PUNCH. The dry sound is not kept.
- **Ins Pos Track:** the effect is on the whole track, takes included, after
  its gate, built-in insert and EQ and before its sidechain, pan, sends and
  level. With Rec Source Pre Fader it is not recorded.
- With Ins Pos Input the return decides what a mono track records: a pair
  (In6) makes a stereo take, In6L, In6R and In6 L+R a mono one. L+R is
  (L+R)/2. A stereo track always records in stereo.
- While recording, the insert's settings can't be changed, nor OUT2 Mode if an
  insert is on.
- A mono track on a stereo insert goes to both sides and comes back in stereo.
  A stereo track on a mono insert is sent as (L+R)/2; return it on a pair to
  keep the effect's stereo image.
- While an insert is on, the OUT2 or OUT3 sends it replaces are
  greyed and say **INS**, in colour on the inserted track (**CLK**: Clk Out has
  the output). You don't need to turn them up. The
  OUT2 / OUT3 level sets the level into the effect.
- Clk Out on the same side wins: the insert is off and the track plays as usual.
- The return belongs to the insert while it runs: the input picker (TRACK B)
  shows **INS** on its buttons and they can't be chosen. A track that already
  had it as Source is silent until the insert is off; its Source is kept.
- With nothing on the return the track is silent.
- Saved with the project, not in scenes. The way out and back adds at least
  1.3 ms, plus the converters and the effect.

## Volume automation

Records a track's Level while the song plays, and plays it back.

- **AUTO** is on EDIT, page 1, bottom right. It can also be learnt to a MIDI
  button: MIDI Controls, **Auto**. It is off after start and after a project
  is loaded.
- **AUTO on:** from the first move of a fader its position is written until
  Stop, over what was there. Tracks you don't touch play their automation.
  In a loop the writing ends when the loop starts over; move again to go on.
- **AUTO off:** a move takes the fader over until Stop and nothing is
  written. At the next Play the automation applies again.
- The mixer's knob, the screen and a mapped MIDI CC all work the same. A scene
  that changes a Level counts as a move too.
- **Two quick taps on AUTO** clear the selected track's automation; two more
  bring it back.
- The automation is the fader, so Post Fader and Post Bypass takes are recorded
  with it. It stays at its place in the song when clips are moved.
- Saved in the project.

## Track volume LFO

Moves one track's volume in time with the song. The settings are at the end
of the main channel's settings page, under the OUT2 rows:

- **LFO Vol:** Off or the track.
- **LFO Depth:** how far down it goes from the fader's level; never above it.
- **LFO Rate:** one cycle in 1/16 to 8 bars. A cycle starts on bar 1, so a
  passage sounds the same every time.
- **LFO Shape:** Sine, Triangle, Fall, Rise, Square or Random.

Main and the post-fader sends follow it; pre-fader sends do not. A take of the
track is recorded without it, since it plays on the take too. The settings are
saved in the project. They can't be MIDI-learned.

## Rec Source Post Bypass

SETTINGS → **Rec Source** has a third choice: Pre Fader, Post Fader, **Post Bypass**.
It is for the whole project; choose it when you start.

- The take records the track's EQ, insert, gate, compressor, external insert
  and level, but not its pan.
- Takes play back past EQ, insert, gate and compressor, so nothing is heard
  twice. Level, pan and the FX sends work as usual: set the fader to 0 dB
  after recording and it sounds as it did; mix level and pan afterwards.
- FX1 and FX2 are never recorded, in any of the three.
- Changing it mid-project changes how all takes play: Post Fader adds the
  effects again, Post Bypass leaves them out.

## Scenes

A scene is a snapshot of the mixer (track level, pregain, pan, sends, mute,
solo, compressor, EQ and gate), each track's insert settings, the
master and aux buses, every FX1/FX2 parameter including the effect type, and
the BPM. Each project holds up to
16, saved in the project file. Recalling a scene changes only the values
that differ, without loading anything, so playback and recording carry on.

- **Scene page:** select a project in PROJ and press A. Turn to pick a row
  and a number, then press Select:
  - **Load Scene:** recall that scene.
  - **Save Scene:** save the current state to that scene.
  - **Bank #:** give the project a number (None or 1–128) for MIDI Bank
    Select. A number another project has is refused ("BANK n IN USE").
  Press A to leave. PROJ Save also applies the Bank # chosen there.
- **Quick save:** hold A for 2 s on MAIN. A band at the top shows progress,
  then saves the next empty scene. A new project starts at scene 1.
- **MIDI:** Program Change recalls a scene: program 0 (PC 1 on gear that
  counts from 1) is scene 1. Bank Select loads the project with that Bank #
  (value 0 = Bank 1); a Program Change after it waits for the load. TOOLS > **MIDI Settings** (tap it, or press B with it selected;
  B goes back) sets **Bank CC** (MSB - CC 0 or LSB - CC 32) and **PC Ch** (All, None or
  1–16).
- **PROJ list:** the loaded project is marked with `* `, and a long selected
  name scrolls.

## MIDI

Also in TOOLS > **MIDI Settings**:

- **MIDI Out:** what the MIDI out passes on, besides the bluebox's own MIDI
  output. `Default` passes nothing else (stock). `USB Thru` passes the
  messages (notes, CC, …) coming from USB (computer on USB-B, controller on
  USB-A). `All Thru` also passes MIDI in. Channels are kept. Clock and transport are never
  passed on, so a clocked setup never sees a second clock.
- **Map CC Sync:** where the values of the mapped CCs are sent, so a
  controller with LED rings or motor faders (OXI E16, MIDI Fighter Twister,
  Launch Control XL 3, Roto-Control, Faderfox EC4, …) shows them:
  - `Off`: never.
  - `USB` (default): to the controller on USB-A when it is plugged in, after
    a project load and after a scene recall.
  - `USB+MIDI Out`: as USB, plus the MIDI out after a project load or scene
    recall.
  - `MIDI Out`: the MIDI out only, after a project load or scene recall.
- **CC Echo:** `Off` (default): only the sends above. `On`: between those, a
  mapped value that changes (on the box, from the controller, by a scene) is
  sent on its own at once, where Map CC Sync sends, so a controller's button
  LEDs follow: on a Korg nanoKONTROL2 set the LED mode to External
  (Korg Kontrol Editor) and map its Mute and Rec buttons to the tracks' Mute
  and Arm; they light while the track is muted or armed.
  The controller must listen on the channel and CC it sends (the usual
  default). If the values can't get out, a band says `MAP CC SYNC: USB OUT
  STUCK` or `MAP CC SYNC: MIDI OUT STUCK`.
- **CC Buttons:** how a CC mapped to a Mute, Solo or Arm is taken. `Value`
  (default, stock): 127 is on, 0 is off. `Toggle`: each press (any value over
  0) flips what the bluebox has and the release is ignored. Use it with
  buttons set to Momentary, 0–127: a controller in Toggle keeps an on/off of
  its own, which goes out of step when the track is changed on the box (on a
  nanoKONTROL2 the light follows but the button does not), so the first press
  does nothing. Faders and knobs are not affected; MIDI Learn works as usual.
- **Clock Src:** which input is followed when more than one sends clock.
  `MIDI In` (default): MIDI in, then the computer (USB-B), then the USB-A
  controller. `USB`: USB-B, USB-A, then MIDI in. The preferred input takes
  over at once; a lower one only after 300 ms without clock from the current
  one. Start, stop, continue and song position follow the same input. The
  band shows the order when the setting is changed.
- **USB Clock:** sends the bluebox's clock, start and stop to the device on
  USB-A. `Off` (default): nothing, as stock, which sends clock on the MIDI out
  only. `Port 1` / `Port 2`: which of the device's virtual USB MIDI ports gets
  it. Most devices have only Port 1. A Korg SQ-1 has two and is reported to
  take clock on the second; try both. While it is on, clock and start/stop
  coming from the USB-A device are ignored.

**MIDI Learn** (EDIT → B → Learn) works on every Cobalt control: the FX1
delay modes and Gazer, master saturation, the Gate threshold, the insert
knobs and INSRT. Their CCs
are also sent by Map CC Sync. A mapped CC on an FX1 or Gazer control shows
its value with units (such as `-7 st` on Pitch) for three seconds, as a turn
does.

## User Settings and the DEFAULT template

TOOLS → **User Settings** (tap it, or press B with it selected; B goes back):

| Setting | What it does |
|---|---|
| Dim No Input | `On` (default): tracks with no input selected are greyed on the track headers. `Off`: no greying |
| Track Knob 8 | `Gate` (default): TRACK's eighth knob is the Gate threshold. `OUT3`: it stays the stock OUT3 send. This setting only applies in OUT2 Mode Mono, and there A reaches the other one on a third TRACK page |
| Hide DEFAULT | `On`: the template project (below) is left out of the PROJ list |
| Auto Disarm | `On`: when a recording stops, every armed track is disarmed. That includes a punch take: with PUNCH on, recording ends by itself at OUT (or after one loop lap) and playback goes on. `Off` (default): tracks stay armed, as stock |

**New-project template.** Save a project named `DEFAULT` (any case; a
computer-made `_DEFAULT` works too). From then on, PROJ → File → **New**
starts from it: its settings, routing and effects are kept, and clips and
recordings are cleared. Without a `DEFAULT` project, New works as stock.

## Themes

The patcher page has a theme editor with 20 presets and 22 colours, a live
preview of 27 device screens, hold-to-compare with stock and an RGB565
preview. Themes export and import as JSON (`themes/` holds the presets).
