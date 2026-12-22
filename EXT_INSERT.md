# Extern insert på Out 2 (steg 76, 77)

Ett spår går ut på Out 2, genom en hårdvarueffekt och tillbaka in på en ingång, i spårets ställe.

## Inställningar

Huvudkanalens inställningssida, direkt under **OUT2 Mode**:

| OUT2 Mode | Rader |
|---|---|
| Stereo | OUT2 Insert (Off, Track 1–12), OUT2 Ins Pos (Input, Track), OUT2 Return (In1, In1L, In1R, In1 L+R … In6 L+R) |
| Mono | dessutom OUT3 Insert, OUT3 Ins Pos och OUT3 Return. OUT2 = Out 2 vänster, OUT3 = Out 2 höger |

- Sparas i projektet (`o2instrk`, `o2inspos`, `o2insret`, `o3instrk`, `o3inspos`, `o3insret`). Gamla projekt får Off, Input, retur In6 och In6R.
- Ingår inte i scener.
- Returen är fri per insert. En stereoingång räcker till två mono-inserts (In6L och In6R).

| Spår | Insert | Ut | Tillbaka |
|---|---|---|---|
| mono | mono | spåret | L- eller R-ingång: spåret förblir mono |
| mono | stereo | samma signal på båda | stereo |
| stereo | stereo | L och R var för sig | stereo |
| stereo | mono | (L+R)/2 | L- eller R-ingång: samma på båda sidor. Stereoingång: effektens stereobild |

L+R är (L+R)/2 av ingången, samma på båda sidor. Ett monospår förblir mono.

## Plats (Ins Pos)

- **Input** (förval): på spårets ingång, efter ingångens gain men före inspelningen. Effekten hörs i medhörningen
  och spelas in. Det inspelade går inte genom effekten igen, inte heller vid PUNCH. Det torra ljudet sparas inte.
  Spåret måste ha en Source.
- **Track**: hela spåret, även det inspelade: efter spårets gate, inbyggda insert och EQ, före duck, pan, sends och volym.
  Med Rec Source Pre Fader kommer effekten inte med på tagningen.

Tagningen i läget Input:

| Source | Retur | Tagning |
|---|---|---|
| mono | In6 (par) | stereo |
| mono | In6L, In6R eller In6 L+R | mono |
| stereo | vilken som helst | stereo (samma på båda sidor vid monoretur) |

- Ändras kanalantalet på ett armat spår stängs den tomma filen och en ny görs.
- Under inspelning går insertens inställningar inte att ändra, och inte OUT2 Mode om en insert är på.
- Rec Source Post Fader på ett monospår spelar in (L+R)/2. Originalet tog bara vänster sida. Gäller även utan insert.

## Övrigt

- Samma spår på båda (Mono): två effekter i serie.
- OUT2/OUT3-sends gråas, visar INS (insertens spår i färg, CLK om klockan tagit utgången) och hörs inte på den utgång som inserten använder. OUT2:s (OUT3:s) volym är effektens sändnivå.
- Clk Out vinner sin sida: inserten stängs av och spåret låter som vanligt. I Stereo räcker det att en klocka är på.
- Returen tillhör inserten medan den kör: ingångsväljaren (TRACK B) visar INS och knapparna går inte att välja. Ett spår som redan har den som Source tystas (bara den sidan, om returen är L eller R). Sourcen sparas.
- Inget inkopplat på returen: spåret blir tyst.
- Ändringar tonas (5 ms ut, 5 ms in).
- Latens: minst 64 sampel (1,3 ms) plus omvandlarna och effekten. Inte uppmätt på lådan.

## Teknik

| Fil | Vad |
|---|---|
| `src/ext_insert_params.h` | id 0x1d1, 0x1d2, 0x1da, 0x1d3, 0x1bf, 0x1db |
| `src/ext_insert_m7.c` | ljudet, i duck7-området |
| `src/ext_insert_m4.h` | rader, namn, förval, sidans ombyggnad när OUT2 Mode ändras, tagningens kanalantal (cm4) |
| `src/cue_m4.c`, `src/gate_m4.h` | gråning, rattarna på TRACK |
| `tests/test_ext_insert.py` | testet |

- `ext_duck_process` ersätter sidechain-nodens processpekare (0x0806a998). Noden är den första efter EQ och
  analysator, så `gate_process` (som har en snäv instruktionsgräns) är orörd. Ett spår utan insert kostar 17 instruktioner per block.
- `ext_input_process` ersätter ingångsnodens processpekare (0x0806a924): stockens nod, sedan inserten på spårets buss,
  sedan inspelningsnoden. Med stereoretur sätts typen 3 (stereo) i inspelningsnoden (+0x22) och i mixerns spår (+0x26).
- `ext_channels` (från 0x08124912) ger filens kanalantal vid armning. M4 och M7 räknar ut det ur samma inställningar.
- `ext_post_mono` (från 0x0804fb8a): Post Fader på ett monospår.
- `ext_output` skriver sändningen över buss 16 (och 17 i Mono) i utgångsnodens omslag, före klockan och stockens nivå.
- Värdena kommer på kö 12, som alla huvudkanalens inställningar. OUT2 Mode läses där stockens utgångskod läser det (ctx+0x16552).
- Minne: inställningar i backup-SRAM 0x38800648–0x3880065f, 544 byte ur stockens DTCM-pool vid start (steg 91; i SDRAM-arenan kraschade lådan senare). Utan plats: alltid Off.

## Klockan i OUT2 Mode Mono (rättad i samma steg)

I Mono skickar stocken (L+R)/2 av buss 16 till vänster och av buss 17 till höger. Klockan skrev båda
kanalerna i buss 16, så Clk Out R hamnade på vänster utgång med halv nivå, och Clk Out L blandades med
OUT2-ljudet. Nu går Clk Out L till buss 16 och Clk Out R till buss 17.
