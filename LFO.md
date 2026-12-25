# Track volume LFO (step 120)

The first movement on a track's level, and the base for volume automation.

- `src/lfo_m7.c`: one gain per block (start and end), computed in `rb_mix`
  before the mixer's strips. Phase from the transport (960 ticks per quarter),
  pulled gently to its whole ticks; slew 5 ms for the full range.
- `src/rec_bypass_m7.c`, `rb_fader`: the ramp on the strip's bus after its
  level, before pan and the post-fader sends. A take gets a copy made before
  it (Post Fader with the stock pan, Post Bypass without).
- Settings 0x2a8..0x2ab in the main set (cell 12), rows in `ext_rows`.
- State in the external insert's DTCM block. Without that block: no LFO.
- Tests: `tests/test_lfo.py`.
