# FX return ducking: implementation notes

Branch `duck`. Self-contained so it can be reverted as one commit.

## Files

| File | Role |
|---|---|
| `src/duck_params.h` | Parameter ids (FX1 0x1e1..0x1e5, 0x1f5; FX2 0x1f6, 0x151..0x154, 0x156), source list, ranges, defaults |
| `src/duck.h` | DSP: envelope (linear attack, hold, exponential release), gain ramp per block. No hardware access |
| `src/duck_m7.h` | M7 glue shared by the payloads: state layout, backup-SRAM link, key / MIDI helpers |
| `src/duck_engine_m7.c` | Engine called by the delay payload: settings, allocation, FX1 duck, FX2 proxy node. Own M7 payload (`src/duck7.ld`, 0x0808A100) |
| `tools/duck_free_ids.py` | Lists parameter ids free in stock and Cobalt |
| `tests/duck_host.c` | Host test of the DSP (run by `tests/run_checks.py`) |

## SIDE on the FX pages (step 132)

`DUCK_SIDE` (0x15b) is the ducking's On / Off as a switch on every effect of FX1
and FX2, top right (`place()`, delay_m4.h). It is not stored: On is what the
Src id says. A press or a CC goes through `fx_side` (pc_m4.c), which keeps the
trigger. On Warp and Ducked it has the PITCH switch's place: a turn of Pitch
turns the pitch on there, 0 is off; a project with a pitch that was off stays
so until then. Tape's WILD and Delay's PING moved to free places.

## The pages (step 131): stock's view of a track's duck

FX1 Duck and FX2 Duck are stock's own view (constructor 0x081284f0, the one
instance at app+0x54138), opened by its UI event 0x8f {cell, 0 curve or 1 list}
with cell 0x1d or 0x1e. It reads and writes a track's ids 31..40; `pc_m4.c`
(end of the file) translates:

| Where | What |
|---|---|
| 0x08121b64 | values for a cell stock has no table for: `pc_duck_read`, `duck_value` |
| `pc_knob` (event 0x6e) | `duck_edit`: stores the FX's setting, sends it, event 0x66 redraws |
| vtable 0x0814b47c +0 / +52 | `pc_duck_tick` (dot along the curve, lamp in the list), `pc_duck_notify` (a tap on a meter keeps our cell) |
| 0x08123a42 | `pc_fx_b`: B is On / Off there; elsewhere stock's list of FX types |
| 0x08123902 (`pc_button_a`) | A: curve or list |
| 0x08126b32 | `pc_learn_cc`: a learnt CC goes to the FX's own id |

Values: Attack, Hold and Release are 10000 + tenths of a ms (0..200, 0..5000,
0..5000, as stock). Smaller values are whole ms from before step 131 (up to
500, 1000, 2000); they sound as they did, the screen shows the knob at its
end, and the first turn goes on from there. Threshold is still milli-dB, shown
as % of full level. Src: 0..33 as before, 64 + channel*128 + note for a MIDI
trigger with a note (18..33: every note), negative: Off, with what it goes back
to. The trigger kinds not in use are remembered in `sc_bank.duck_mem` until the
box is turned off. The note is not in the settings kept for a cleared block.

Bits 14 and 15 of the link's flags (0x38800e68) change at every trigger of FX1
and FX2; the M7 cleans the line, the M4 only reads.

Not as stock: while a track key stays above the threshold the duck stays down
(stock ducks once per crossing). Kept, so that old projects sound the same.

Tests: `tests/test_duck_view.py` (`PREVIEW=` for pictures), `test_duck_proxy.py`
(MIDI note), `duck_host.c`.

## Hooks (no new patch points)

All inside functions Cobalt already owns:

- `dly_process` (delay7): FX1 duck events; `duck_fx1` before the node calls its next node (both the plain Delay path and the full path).
- `delay_reverb_process` (delay7): `duck_reverb` reads FX2 duck events and, while FX2 ducks, links a proxy node in the reverb's `obj+8` so the reverb's bus is ducked after the reverb (stock styles and Gazer).
- `dly_construct` (delay7): `duck_allocate`, one block from the stock DTCM pool (`block_take`, step 91; in the shared SDRAM arena, steps 86–90, it made the box crash later when inputs were changed).
- `gate_process` (gate7): measures a key track's peak (the Gate's scan).
- `duck_midi_dispatch` (duck7, hooked at 0x0804f5dc in front of the stock MIDI mappings): counts note-ons per channel.
- `learn_m7.h`: MIDI learn ranges for the twelve ids.

M4: `pc_m4.c` (definitions, Duck pages, the FX button through them, step 61: pc_button_fx), `sat_m4.h` (FX1 / FX2 defaults), `delay_m4.h` (duck ids kept off the FX knob panels).

## Idle cost

- `duck_flags()` is one halfword load from the backup-SRAM link, without a
  magic check. Each flag only gates a call that validates the link and the
  bank itself (`duck_peak`, `duck_fx1`), so stale bits after a cold boot cost
  at most a scan, never wrong audio; `duck_allocate` clears them.
- The gate node reads the key bit at an offset (0xa68) from the gate-bank
  pointer it already holds (`ng_duck_key`), after the Gate/metering tests:
  four instructions per track and block when the Gate is off.
- `test_insert_shared` (real stereo, CLIP 35 %): 3429 instructions against a
  limit of 3430 (I4 3331 × 1.03). Little headroom: any new work in
  `gate_process` must be paid for elsewhere.

## Cost against the stock track duck (tools/duck_cost.py)

Executed instructions per 32-frame block under Unicorn, same settings
(Track 1 key, Depth 80 % = -14 dB dip in both):

| | Cobalt duck | stock duck node (0x0804dc80) |
|---|---|---|
| Off / Bypass | 5 + 4 per track in the gate node | 53 per node |
| Active, Track key, Gate off on the key | 569 + 482 (gate scan) = 1051 | 914 |

A block is ~320k cycles at 480 MHz, so either is about 0.3 % CPU per FX;
the difference is ~0.04 %. Stock is a little cheaper while ducking (it scans
the key itself), Cobalt while idle. Clock and MIDI sources not measured.

## Memory

- Backup SRAM line 0xe60..0xe7f (M7 only): link + a copy of the twelve settings, so a cleared block is set up again.
- DTCM pool: `struct duck_bank`, about 250 bytes.
- Flash: engine in its own cave 0x0808A100..0x0808C000 (zero in stock), about 3 KB; delay7 and gate7 grow by about 30 and 330 bytes (clang estimate). The cm7 payload is untouched (tests pin it).

## To check on the official image / hardware

1. `tests/run_checks.py`: duck ids free in stock (new check in `test_saturation.py`), defaults, cave sizes.
2. FX (step 62): FX1 → FX2 → XY (19) → FX1 Duck → FX2 Duck → FX1. A on FX1 / FX2 only changes the knob group, as stock (before step 61 A also opened Duck and moved the group).
3. Scenes capacity (`SC_MAX` 768) still holds all items with the twelve new ones.
4. Sound: Track, Clock and MIDI sources on both FX; no clicks; CPU meter.

## Proxyn redan länkad (steg 94)
Med FX2 Duck på ett spår och 8 stereospår kraschade lådan vid start av uppspelning, där den utan duck bara pep (SD-kortet hinner inte; pipen fanns redan i steg 85). Hittat i koden: om ett block börjar innan det förra är klart, eller proxyn ligger kvar, hittar `duck_reverb` proxyn redan i reverbens `obj+8` och länkade den igen, med sig själv som nästa nod: en oändlig loop. Nu: redan länkad → reverben körs med proxyn som den är; proxyn anropar aldrig sig själv. Test: `tests/test_duck_proxy.py` (första emulatortestet av FX2-proxyn).
