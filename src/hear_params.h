#ifndef BLUEBOX_HEAR_PARAMS_H
#define BLUEBOX_HEAR_PARAMS_H
/* Hear Inputs (HEAR_INPUTS.md, step 137): a User Settings row (settings.tml,
 * key hearinputs). Auto, as stock: a track that has no take to play lets its
 * input through, armed or not (stopped, after its last take, no takes).
 * Armed: only an armed track does. Id free in stock and Cobalt. The M7 gets
 * it as LINE_ARMED in LOOP_LINE->on (loop_params.h). */
#define HEAR_ID 0x158u
/* Gate Learn's link and phases (gate_learn.h): while it listens, the inputs
 * of unarmed tracks are let through, or it would measure silence. The phase
 * is the first word of its block. */
#define GL_LINK ((volatile uint32_t *)0x388001d0u)   /* magic, address: M4 only, after gate_accel */
#define GL_MAGIC 0x474c524eu
enum {GL_IDLE,GL_LISTEN,GL_UNDO,GL_STOP,GL_NONE};
#define GL_ROW  0x16cu   /* step 140: its row in User Settings, never stored. Id free in stock and Cobalt */
#define GL_CELL 0x1cu    /* the User Settings page (PC_CELL_USER) */
#endif
