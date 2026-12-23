#ifndef BLUEBOX_DISARM_PARAMS_H
#define BLUEBOX_DISARM_PARAMS_H
/* Auto Disarm (DISARM.md): a User Settings row (settings.tml, key
 * autodisarm). On: when a recording stops, every armed track is disarmed.
 * Id free in stock and Cobalt (tools/duck_free_ids.py). */
#define DISARM_ID 0x157u   /* 0 Off, 1 On; outside the transport ids, never sent to a node it means anything to */
/* Step 93: a punch take done while playing saves the take list once, at the
 * next Stop, not twice during playback. [0] a save is owed (the magic);
 * [1] bit 0: the stock record stop runs from disarm_tick (its own save is
 * put off); bits 8-15 (step 95): the track selected when the recording
 * started, plus 1 (0: none), where the Main recording goes. M4 only;
 * free backup SRAM between the scene pointer (0xfd0..0xfd7) and the PC
 * state (0xfe0); cleared at boot (pc_m4.c). */
#define DISARM_SAVE ((volatile uint32_t *)0x38800fd8u)
#define DISARM_SAVE_MAGIC 0x53415645u
#define DISARM_DEFER 1u
/* step 104 (diagnosis, shown on EDIT): bits 16-19 stops from the transport
 * (play-state change), 20-23 from disarm_tick, 24-27 the loop's wait stops,
 * 28-31 the last reload: 1 asked, 2 no engine, 3 not playing, 4 bad tick,
 * 5 busy (no loop line or a jump pending). Kept by every mask (DISARM_KEEP). */
#define DISARM_RELOAD 4u   /* step 105: a reload is owed (sent when the transport plays) */
#define DISARM_KEEP  (DISARM_DEFER|DISARM_RELOAD|0xffff0000u)
#define DISARM_SEEN  2u   /* step 101: this recording was seen writing (past PUNCH IN, before OUT) */
#define DISARM_START(d) ((unsigned)((d)[1]>>8&255u))   /* track+1, 0 none */
#endif
