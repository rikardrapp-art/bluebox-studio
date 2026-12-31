# User manual

Every feature **bluebox:studio 1.0**, by Riko Mods, adds to the bluebox desktop
(firmware 1.5.2), control by control. It builds on Cobalt 1.3 by sbsmnt; EDIT, recording, automation, LFOs, FX ducking,
the external insert, Hear Inputs, Gate Learn and MIDI Controls are new here. For installing, see the [README](README.md#install); for what changed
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
- [EDIT: timeline and clips](#edit-timeline-and-clips)
- [Recording](#recording)
- [External insert on Out 2](#external-insert-on-out-2)
- [Automation](#automation)
- [LFOs](#lfos)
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

The FX1 (delay) and FX2 (reverb) returns can each duck, like the stock track
sidechain: the return is turned down when a kick, a clock step or a MIDI note
arrives, then swells back. It works on every delay and reverb type and comes
after the effect, so tails keep running underneath.

- **SIDE CHAIN** on every FX1 and FX2 page turns it on and off.
- The **Duck** pages come after XY on the **FX** button: FX1 → FX2 → XY →
  FX1 Duck → FX2 Duck. They are the same view as a track's Sidechain: the
  curve, **A** for the list with every value, **B** for on and off.
- The trigger is a track (its input level), the clock (while the song plays)
  or a MIDI note.
- Depth, Attack (0–20 ms), Hold and Release (0–500 ms each) as on a track. A
  track trigger also has a threshold.
- The settings are saved with the project and in scenes, and can be
  MIDI-learned.
- Unlike a track's own duck, the return stays down for as long as the trigger
  track is over the threshold.

On Warp and Ducked the SIDE CHAIN button sits where the PITCH switch was:
turn Pitch to switch the pitch on, 0 is off.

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

## Noise gate

A gate on every track, set with the GATE knob on TRACK. The threshold runs
from −96 dB to −12 dB; the lowest setting is Off. It takes fine steps when
turned slowly and speeds up when spun. It closes 6 dB under the threshold.
The threshold can be MIDI-learned, and TRACK shows the gate's state
(OPN / CLS) as it moves.

### Gate Learn

Listens to the noise of your machines and sets every track's gate just above
it. It is the last row in TOOLS → **User Settings**.

1. Stop the song. Leave the machines on, but silent.
2. Tap **Gate Learn: Start**. The row counts 3, 2, 1. A tap while it counts
   cancels.
3. The row reads **Undo**: tap it to get the old thresholds back. It is there
   until you leave the page.

- The threshold lands 9 dB above the loudest noise heard.
- Tracks under −80 dB or over −36 dB are left alone.
- **Stop Song** means the song is playing, **No Hum** that there was nothing
  to set.

## Phones AUTO cue

MAIN → B → **Phones Src** has a third choice, **AUTO**, next to CUE and MAIN.
It works like PFL on a DJ mixer: the phones play the cue mix while any track
has its cue on (CUE Style Toggle) or turned up (CUE Style Fader), and the
main mix otherwise. Only the cue setting counts, not whether the track is
playing or has an input, so a cued track that is stopped still gives you its
(silent) cue. After the last cue goes off, the phones return to Main within
0.1 s. CUE Send (Pre/Post Fader) works as before. CUE and MAIN are unchanged.

**Track headers** on every page with the track strip:

- A small headphone icon in the top-right corner marks each track with its
  cue on, in any Phones Src mode. It uses the theme's active button fill
  with a background-colour outline. On narrow headers it can cover the last
  letter of the name.
- Tracks with no input selected are greyed out with a stipple, so
  unconfigured tracks stand out. Tracks with a recorded clip are not greyed.

Both follow the track count, Single/Double Row and renamed tracks.

Thanks to [Milan Wulf](https://github.com/milanwulf) for this feature ([pull request #1](https://github.com/sbsmnt/bluebox-cobalt-mod/pull/1)).

## Master saturation

MAIN → B adds four rows after the compressor:

| Control | What it does |
|---|---|
| Saturate | Amount of saturation on the master. 0 is a true bypass |
| Sat Mode | **Soft** or **Tape** |
| Tape Tone | Tape mode only: the treble roll-off, from darker (about 5 kHz) to brighter (about 18 kHz). Default 50 % is about 11.5 kHz |
| Sat Out | Output level after saturation, −12 to +6 dB, to match levels when comparing. Has no effect while Saturate is 0 |

- **Soft** is a smooth, symmetric saturation (adapted from BlueLex). Drive is
  level-compensated, so turning it up adds harmonics rather than volume.
- **Tape** is a tape-style voicing, not a model of a specific machine. Like
  tape it boosts treble going in and cuts it coming out, so highs saturate
  first. Loud passages also lose a little more treble (the treble roll-off is
  linked across both channels). More Saturate adds a gentle low-end bump. Very
  low frequencies and DC are removed. **Tape Tone** sets where the treble
  starts to roll off. Turn it down for warm, darker tape; turn it up to keep
  the top end open.

## Meters

**CPU load bar.** The thin bar right of the clock shows how busy the audio
engine is. It is green up to 70 %, amber to 90 % and red above. A white mark
shows the recent peak.

**Compressor gain reduction.** When the master compressor is on, the mod
shows how much it is turning the level down:

- **Header bar:** the bar just left of the CPU bar. Half height is 10 dB of
  reduction; full height is 40 dB.
- **Thresh row (MAIN → B):** a strip along the bottom of the Thresh row. It
  fills from the left as gain reduction rises. Full width is 40 dB. The three
  scale markers are at **5 dB, 10 dB and 20 dB**.

Both use a square-root scale, so small amounts of compression are easy to
see. They show the larger of the two channels, held over about 20 ms. The
fill colour is set in the theme editor (Compressor GR meter).

## Out 2 clock

![Clk Out L at 4 PPQ and Clk Out R at 1 PPQ](assets/readme/clock.svg)

PROJ → B has two rows, **Clk Out L** and **Clk Out R** (stock calls them
Clock In and Clock Out). Each is Off or **1, 2, 4, 8, 12 or 24 PPQ**.

**What a clock channel does**
- A channel that is on sends 5 ms positive pulses on Out 2 left or right,
  in place of that channel's audio.
- A channel that is Off keeps Out 2's audio.
- Pulses follow the bluebox tempo and run only while the transport plays,
  including when the bluebox follows external MIDI clock.
- The OUT2 level on MAIN sets the pulse height (see below).

Two channels give two clocks at different rates, for example 4 PPQ for a
module's clock input and 1 PPQ for another.

**How the screens show it**
- On MIXER, the send that a clock channel has taken over is greyed:
  - in OUT2 Mode Mono, Clk Out L takes the OUT2 send and Clk Out R the
    OUT3 send;
  - in Stereo, either channel takes the OUT2 send.
- While Clk Out R is on, TRACK treats OUT3 as absent.

**Saving.** The rates are saved with the project. Stock projects
start with both Off, so no project loses its Out 2 audio.

**Pulse level.** At full level the pulses can be too hot for some gear: a
Korg SQ-1, for example, jumped and skipped steps until the level came down.
The pulses go through the OUT2 level, so if a device misbehaves, turn the
**OUT2** fader down on **MAIN** before you reach for an attenuator.

**Tested gear.** Tested with an O_C, an Endorphin.es Ghost, a Korg SQ-1 (with
OUT2 turned down) and a Korg Volca Modular. Out 2 is a line output, so check
that your module accepts its pulse level.

## Overdub recording fix

Stock 1.5.2 can stop with an error while overdubbing long takes because the
storage task falls behind. The mod converts recorded and played-back audio in
word-sized bursts instead of byte by byte. The audio is bit-identical.

## EDIT: timeline and clips

EDIT has two pages of buttons under the timeline. **A** changes page, **B** goes
round: timeline, [automation](#automation), clip view.

```
 both pages     [ IN  ][<CLP>][ OUT ][ BAR  ]
 1 recording    [PUNCH][ LOOP][ UNDO][ REDO ]
                [ <  ][ S  ][ M  ][ >  ][ AUTO ]
 2 editing      [ ALL ][ RIPL][ UNDO][ REDO ]
                [SPLIT][ COPY][ CUT ][PASTE ]
```

- **IN, OUT:** set the point at the cursor, on the SNAP grid. With the cursor
  already there, it goes away. Two quick taps open the box for an exact time.
- **<CLP>:** IN and OUT exactly around the clip at the cursor.
- **BAR:** SNAP, the grid for the cursor, IN, OUT and edits: Off, 1/16, 1/8,
  1/4, Bar.
- **S:** where playback starts, instead of at the cursor.
- **M:** a marker at the cursor, or removes the one there. Eight per project.
- **< and >:** to the marker before and after. While playing, the jump waits for
  the next bar and keeps the place in it, so the beat and the MIDI clock run on.
- **SPLIT:** divides the clip at the cursor.
- **COPY, CUT, PASTE:** what is between IN and OUT, put at the cursor.
  **Press PASTE again** and the next copy lands right after the last one: copy
  four bars, press three times, and you have twelve. The cursor moves to the end
  of the copy. UNDO takes away one and moves the cursor back.
- **ALL:** the edit takes every track.
- **RIPL:** CUT closes the gap, PASTE pushes what comes after later. With ALL,
  markers and S move too.
- **UNDO, REDO:** edits and recordings, up to 1024 steps. An undone take is
  switched off; its file stays.

**Knobs:** zoom (upper left), cursor (lower left), track (upper right) and hop
between markers and clip edges (lower right). A tap on a row selects the track.

### Clips

A clip points into a recording. It remembers where in the file it starts, how
long it is and how often it repeats, so cutting and moving never changes the
recording and can always be undone.

The **clip view** opens with B when the cursor is on a clip, or with two quick
taps on it. **A** switches the knobs:

| Set | Upper left | Lower left | Upper right | Lower right |
|---|---|---|---|---|
| 1 | START | REPEAT | END | ZOOM |
| 2 | MOVE | SLIP (the sound inside the clip) | FADE IN | FADE OUT |

- Two quick taps on a knob put it back.
- **< and >** go to the clip before and after. **MUTE** silences just this clip,
  also while playing.
- A clip that grows over another lies on top. When you leave the view the
  covered part is cut away, in the same UNDO step.

### The file list

Press **EDIT** again for one row per file and track, with how many clips play
it. The File menu has Add (a WAV file at the cursor), Remove (from the project),
Rename, Delete (from the card) and Clean (every file no clip uses).

## Recording

- **Straight:** arm the track, press REC and PLAY, and Stop.
- **Punch:** set IN and OUT, switch PUNCH on and start before IN. It records
  between them and the song plays on.
- **Loop and punch:** with both on, one lap is recorded. Started inside the
  loop, the PUNCH lines blink and it waits for the next lap. The new take is
  heard from the next bar.
- **An armed track** plays its input, not its takes. Disarm it to hear them.
- **An unarmed track** with no take to play lets its input through, as stock:
  while stopped, after its last take and on empty tracks. Set **Hear Inputs** to
  Armed in [User Settings](#user-settings-and-the-default-template) to hear
  inputs on armed tracks only.
- **The master:** select the track the mix should land on, arm the master and
  record. The take lies at its place on that track, switched off. Turn it on
  in the file list.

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

## Automation

Records up to four knobs per track while the song plays, and plays them back.
Level is always there, Pan can be exchanged, and two are free.

**AUTO** is on EDIT, page 1, and in the automation view. It can also be learnt
to a MIDI button (MIDI Controls, **Auto**). Each press goes one step:

| AUTO | What it does |
|---|---|
| **READ** (cyan, after start and after loading a project) | The automation plays. A knob you move is yours until Stop; nothing is written |
| **WRITE** (red) | As READ, but a knob you move is written from that moment until Stop, over what was there. Knobs you don't touch play on |
| **OFF** (grey) | The automation does not play |

- In a loop the writing ends when the loop starts over; move again to go on.
- A knob turned in WRITE while the song is stopped is written from Play.
- The knob, the screen and a mapped MIDI CC all count the same. So does a scene
  that changes the value.
- A track with automation has a row of small dots on the timeline.
- The level automation is the fader: Post Fader and Post Bypass takes are
  recorded with it.

**The automation view:** **B** on EDIT opens it for the selected track. B again
goes on to the clip view (with a clip at the cursor) and then back.

```
 [LEVEL][ PAN ][ ... ][ ... ]     the four boxes, over the curve
 [ IN  ][<CLP>][ OUT ][ BAR ]
 [COPY ][PASTE][ DRW ][ UNDO][ CLR ]
 [  <  ][  S  ][  M  ][  >  ][ AUTO]
```

- **Tap a box** to choose its curve. The line in the box is yellow when it has
  automation and red while it is written.
- **Tap it again, or tap a free one: LEARN.** The box blinks. Turn the knob
  that should be there, on any page or on a controller. Pan, FX1, FX2, CUE,
  OUT2, OUT3, Gain, Comp, Gate, the EQ bands and the insert's knobs can be
  used. Level's box is fixed.
- **DRW:** draw the curve with a finger. A drag that starts in the ruler moves
  the cursor.
- **CLR** clears the chosen curve between IN and OUT, or all of it without a
  range. Two quick presses clear all four.
- **COPY** takes the curve between IN and OUT, **PASTE** puts it at the cursor,
  also on another knob or track. Press PASTE again for one more after it. The
  cursor moves to the end of the copy, except while the song plays.
- **UNDO** takes back the last change here; again puts it back.
- The knobs are the timeline's: zoom, cursor, track and hop.

**With the clips:** COPY, CUT, PASTE, RIPL and MOVE take the automation along,
and so do UNDO and REDO.

## LFOs

Four LFOs, each on any parameter the automation can have. Press **A** on MAIN
for the page; A or B goes back. (Holding A for 2 s still saves a scene.)

- **The four boxes** at the top show what each LFO moves, with a cyan line
  while it is on. Tap one to choose it.
- **LEARN:** tap the chosen box again, or a free one. It blinks. Turn the knob
  the LFO should move, or choose with TRACK and TARGET on the two left knobs.

| Control | What it does |
|---|---|
| RATE | 1/32 to 16 bars, triplets too; with FREE 0.02 to 20 Hz |
| DEPTH | How far it moves |
| SHAPE | Sine, Triangle, Fall, Rise, Square, Random |
| PHASE | Where in the wave it starts, 0–360° |
| ON | Off keeps the settings |
| CLEAR | Makes the LFO a free one. Again at once: back as it was |
| SYNC / FREE | With the song's position, or by itself |
| RETRIG | Every Play starts the wave from the top. Unlit with SYNC, it follows the song's position |
| COPY / PASTE | Copies the wave to another LFO, which keeps its own target |

- A Level goes down from the fader, never above it, and is not recorded in
  takes. Other parameters swing around where the knob stands.
- Turning the knob, or automating it, moves the middle of the swing.
- Saved in the project.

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
| Hear Inputs | `Auto` (default): inputs are heard as in stock, armed or not. `Armed`: an input is heard on armed tracks only, also while stopped and after the last take |
| Gate Learn | Sets every track's gate just above the noise it hears. See [Gate Learn](#gate-learn) |

**New-project template.** A project named `DEFAULT` (any case; a
computer-made `_DEFAULT` works too) is the template. While there is one, PROJ → File → **New**
starts from it: its settings, routing and effects are kept, and clips and
recordings are cleared. Without a `DEFAULT` project, New works as stock. Its automation curves are cleared too; which knobs they
belong to is kept.

To make the template:

1. Load a project that is set up the way you want to start.
2. PROJ → File → **SaveAs Template**, and save.
3. File → **Rename** the new project to `DEFAULT`.

**Save while DEFAULT is loaded** opens the keyboard:

- Type a name for the song. It is saved there with its recordings and the
  template is left as it was (`SONG SAVED, DEFAULT KEPT`).
- Type `DEFAULT` to change the template itself (`DEFAULT SAVED`). Do that with
  no recordings in the project.

**Safe saving.** Save keeps the previous project file as `.bak` until the new
one is written, and puts it back if the writing fails.

## Themes

The patcher page has a theme editor with 20 presets and 22 colours, a live
preview of 27 device screens, hold-to-compare with stock and an RGB565
preview. Themes export and import as JSON (`themes/` holds the presets).
