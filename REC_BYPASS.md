# Rec Source Post Bypass

Ett tredje val i **Rec Source** (SETTINGS, gäller hela projektet): Pre Fader, Post Fader, **Post Bypass**.

- **Inspelningen** tar spårets EQ, inbyggda insert, gate, kompressor, externa insert och volym, men inte pan.
- **Uppspelningen** av tagningarna går förbi EQ, insert, gate och kompressor. Volym, pan och FX-sends gäller som vanligt.
- Ställ fadern på 0 dB efter inspelningen, så låter det som när du spelade in. Volym och pan går att mixa efteråt.
- FX1 och FX2 spelas aldrig in. De räknas live, i alla tre lägena.
- Valet gäller alla tagningar i projektet. Byter man mitt i får gamla tagningar effekterna en gång till (Post Fader) eller tappar dem (Post Bypass).
- Firmware utan Post Bypass läser värdet som Post Fader.

## Hur (M7, `src/rec_bypass_m7.c`, i duck7)

- Spårspelaren (vtable 0x0806b5a4, process 0x08057208) tömmer spårets buss och renderar rösterna (0x08057098):
  - **en röst** (det vanliga): direkt i spårets buss, anropen vid 0x08057590 och 0x0805759e (`rb_voice`);
  - **två röster** (övertoning mellan tagningar): i en tillfällig buss som läggs på spårets buss med 0x0804ce80
    (anropet vid 0x080573c0, `rb_play_hook`).
  I Post Bypass går rösten i stället till en egen buss per spår. Spelarens port (+30) är spårets nummer.
  Renderaren markerar bussen full (0x0804ce64: n = cap), så den egna bussen får blockets längd som kapacitet.
  Steg 89 tog bara vägen med två röster: på lådan gick tagningarna fortfarande genom effekterna (rättat i steg 90).
- Mixerns omslag (`cue_mixer_process`, cue7) anropar `rb_mix` före stockens mixer: bussen läggs på spårets buss, som
  remsan sedan läser (`0x0805331c(ctx, i)`). Pre-fader-sends, fader, pan, post-fader-sends och mätare får tagningen.
  Ett spår som är nyckel för FX-duck får tagningens topp i duckens `peak[]`.
- Remsan (0x0804f774): fadern 0x08052198(remsa+40, in, remsa+0x14), sedan pan (float vid remsa+0) på remsans buss,
  sedan inspelningen av remsans buss (mono 0x0804fb8a, stereo 0x0804fa38). `rb_fader` sparar en kopia efter fadern
  när spåret är armat (remsa+9) och pannat. De två inspelningsanropen tar kopian.
- Rec Source är id 0x18b på kanal 12. Stockens M7 sparar `värde != 0` (mixer +0xe65, inspelarnod +0x54), så 2 är Post
  Fader för stocken. Cobalt läser värdet i utgångsnodens kö (`ext_event`).
- Minne: cirka 6 600 byte ur stockens DTCM-pool vid start (steg 91, 32 samplingar per buss), efter den externa insertens block, och bara om 16 kB av poolen blir kvar efteråt. Annars spelar Post Bypass som Post Fader. Länken i backup-SRAM 0x3880065c
  (sista ordet i insertens rad). Utan plats spelar Post Bypass som Post Fader.
- M4: `rec_source_def` (cm4) ersätter stockens definitionsanrop vid 0x08135bf8 med tre namn.

Test: `tests/test_rec_bypass.py`.

## Armat spår (steg 92)
Ett armat spår hör sin ingång i stället för tagningen: stillastående, under uppspelning, och inom punch-fönstret vid inspelning. Stocken kopierar ingången över spårets buss efter rösterna (0x080575e6 vänster, 0x08057600 höger, 0x08055c5c(src, n, dst)). I Post Bypass ligger tagningen på sidobussen, så `rb_input_copy` tystar samma del av den. Annars hördes både ingång och tagning.
