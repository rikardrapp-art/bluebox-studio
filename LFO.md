# The four LFOs (step 130; one volume LFO in steps 120 to 129)

A short press of A on MAIN opens the LFO page; A or B there goes back. Holding A
for 2 s on MAIN still saves a scene.

- **The four boxes at the top** (step 134): LFO 1 to 4 and what each moves, a
  cyan line in those that are on. A tap chooses one; on the chosen one again, or
  on a free one, it is LEARN.
- **LEARN** (the box blinks): turn the knob or fader to control, on any page or
  on a mapped controller. Or the page's two left knobs choose TRACK and TARGET.
  A tap on the box ends it. Same parameters as the automation: Level, Pan,
  sends, Gain, Comp, Gate, EQ, insert.
- **RATE**: with SYNC 1/32 to 16 bars (triplets 1/16T, 1/8T, 1/4T, 1/2T), with FREE
  0.02 to 20 Hz. **DEPTH**, **SHAPE** (Sine, Triangle, Fall, Rise, Square,
  Random), **PHASE** 0 to 360 degrees. Two quick taps on a knob: its start value.
- **SYNC / FREE**: with the song's position (the same every time it passes; runs
  on at the last tempo while stopped), or by itself.
- **RETRIG**: every Play starts the wave from the top (where PHASE says). With
  SYNC (step 132) the cycle is then counted from where Play was pressed, a loop
  does not start it again; unlit it follows the song's position.
- **ON**: off keeps the settings. **CLEAR**: a free one again, as in a new project.
- **COPY** and **PASTE** (step 135): the wave (rate, depth, shape, phase, SYNC, RETRIG) to
  another LFO, which keeps what it moves. On a free one LEARN waits at once.
- CLEAR once more, straight after: back as it was.

A Level goes down from the fader by up to DEPTH, never above it, and is not in
a take. Other parameters swing around the knob, half their range each way at
100 %, and stop at its ends. The knob on the screen shows the middle; turning
it, or automation on it, moves the middle. WRITE writes the hand, not the LFO.
Several LFOs on one parameter: a Level multiplies, others add.

## In the code

- `src/lfo_params.h`: one 32 byte line per LFO in SDRAM, written by the
  interface core (seq/seq2 around it), read by the audio core. The block's
  address is in `auto_box.lfo`, where the audio core already looks.
- `src/lfo_m4.c` (0x080D2000, room 0x2000): settings, Learn, the wave and the
  knobs' picture, `<lfos>` in the project. A project with step 120's settings
  (0x2a8 to 0x2ab) gets them as LFO 1. Leaving a parameter: 30 ms off with the
  knob's value as it is then, before the next one.
- `src/lfo_m7.c` (in auto7): once per block from the graph's first node, after
  the automation's events. Level: a gain ramp in `rb_fader`. Others: events as
  a knob's; mixer parameters every block, EQ and insert every fourth.
- `src/edit_page_m4.c`: page 5 of the EDIT view. `edit_page_flip(3)` opens it;
  it returns 1 when MAIN is to be shown.
- `src/pc_m4.c`: `pc_open_lfo`, from `pc_quicksave` when A is let go within
  0.6 s. An A that was down when MAIN came up does not count.
- Tests: `tests/test_lfo.py` (audio), `tests/test_lfo_page.py` (page, project),
  with automation in `tests/test_automation.py`, the press in `tests/test_scenes.py`.
