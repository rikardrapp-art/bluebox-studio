# Hear Inputs (steg 137)

TOOLS → **User Settings** → **Hear Inputs**: `Auto` (standard, som stock) eller `Armed`.

- **Auto:** ett spår utan tagning att spela släpper igenom sin ingång, armat eller inte: när låten står, efter spårets sista tagning och på tomma spår.
- **Armed:** ingången hörs bara på armade spår. Annars är spåret tyst när det inte spelar en tagning.

Global inställning (settings.tml, nyckel `hearinputs`), inte per projekt.

## Så fungerar det

- Stockens spårspelare (M7, 0x08057208) låter ingången ligga kvar på spårets buss när ingen röst spelar (P+0x94 = 0). Läsningen av den flaggan (0x08057334) går via `hear_hook` / `hear_input` (`src/loop_m7.c`). Arm är spelarens egen flagga, P+0x96.
- Övergången är en toning över ett block. P+0x97 (oanvänd i stock) minns om spåret är stängt.
- Spelaren ligger efter ingången, den externa inserten på Input och inspelaren, men före EQ, insert, gate, sends, cue och Main. Allt efter den är alltså också tyst, även nivåmätaren och en ducking eller sidechain som styrs av ett oarmat spårs ingång.
- En extern insert med Ins Pos Track lägger på sin retur efter spelaren. Det som kommer in på returen hörs även oarmat.
- M4 → M7: bit 1 i `LOOP_LINE->on` (`LINE_ARMED`), skrivs av `loop_sync`. Bit 0 är Loop som förut.
- Gate Learn mäter efter spelaren. Medan den lyssnar (3 s) släpps därför ingångarna igenom.
- Parameter-id 0x158. Inställningsminnet använder nu 194 av 200 platser.

Test: `tests/test_hear_inputs.py`.
