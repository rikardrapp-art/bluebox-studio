# Synk till SOMA Pulsar-23 (steg 138)

PROJ → B: **Clk Out L** och **Clk Out R** (Out 2 vänster och höger) har fem nya val efter 24 PPQ:

| Val | Pulser |
|---|---|
| Pulsar 1x | 8 per fjärdedel: 128 på fyra takter, ett varv i Pulsars looper |
| Pulsar 2x, 3x, 4x | 16, 24 och 32 per fjärdedel: Pulsar går 2, 3 eller 4 varv på fyra takter |
| LRST 4 Bars | en puls var fjärde takt (takt 1, 5, 9 …), oberoende av 1x–4x |

Valen är fria per kanal, så klocka och LRST kan byta sida. Sparas med projektet.

## Koppling

- Klockan → **CLK**, med Pulsars omkopplare INT/MIDI i **mittläget** (annars är CLK en utgång). CLK kräver minst 3 V.
- LRST → **LRST**. Jorden → **GND** (eller via en av Pulsars jackadaptrar).
- OUT2 på MAIN styr pulshöjden (OUT3 för höger i OUT2 Mode Mono).
- Räcker inte nivån: ena signalen genom den **styrda** INV (den med CV-pinne). Den ger 0/+10 V och vänder inte så länge CV är okopplad. Vänds pulsen reagerar Pulsar på dess slut, 5 ms sent. Den ostyrda INV räknar 10 V minus insignalen och hjälper inte en svag puls.

## Bra att veta

- Pulserna går bara när låten spelar.
- LRST följer låtens position. Startar man mitt i en fyrtaktersgrupp kommer den vid nästa. En loop som börjar på takt 1, 5, 9 … ger LRST varje varv; en loop inom till exempel takt 3–4 ger ingen.
- LRST startar om loopern, inte klockdelarna. Tryck **RST** på Pulsar när låten står, före Play från början.

## Kod

`src/clock_m7.h`: `CLK_RATES` 12, `clk_ticks` 120/60/40/30 och 15360. LRST som en loop hoppar förbi (positionen landar en tick efter starten) spelas i början av blocket. En puls spärras som redan spelad bara medan den fortfarande är hög, annars skulle en loop med en enda puls i ge den bara första varvet (gällde även 1 PPQ).

Källa: Pulsar-23 User Manual (128 ticks, CLK, LRST, INV). Test: `tests/test_clock_out.py`.
