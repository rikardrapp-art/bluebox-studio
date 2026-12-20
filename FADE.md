# Fade in / fade out per klipp (steg 59)

Fades räknas i realtid i ljudkärnan (M7). Inga nya filer skapas, och WAV-filerna
ändras inte. Fadens längd är ett fält på tagningen och sparas i `assets.xml`.

## Fältet

| id | nyckel | värde |
|---|---|---|
| 0x89 | `trackfade` | bit 0–14 fade in, bit 15–29 fade out, i steg om 15 ticks (1/64 not) |

Högst 16 takter vardera (ljudkärnan tar 16 bitar ticks). Ledigt i stock och Cobalt.
Tagningarna har nu plats för 9 fält (`0x0811e1aa`, `0x0811e2b4`, `0x08126d20`; 8 byte per
fält i M4-heapen, som är 52 MB i SDRAM).

## Klippvyn

Grupp 3, övre högra: **FADE IN**, nedre högra: **FADE OUT**. Ratten flyttar i SNAP-steg från OFF
upp till klippets längd. Fadens form ritas som en linje över klippet. En inspelad tagning
ändras inte, utan dess klipp ändras, som med de andra rattarna. Det blir ett UNDO-steg per vridning.
Bara när transporten står still.

- SPLIT: fade in stannar på första delen, fade out följer med den andra.
- UNDO och REDO sparar fältet (`struct clip_undo.fade`).
- COPY och PASTE (steg 60): en kopierad bit tar med fade in om den börjar där klippet börjar, och
  fade out om den slutar där klippet slutar, högst bitens längd (`struct clip_piece.fade`). CUT +
  PASTE flyttar alltså ett klipp med sina fades.
- Bounce (steg 65): fadesen renderas in i filen som de hörs, raka linjer över alla varv, även när
  IN eller OUT ligger mitt i en fade (`struct clip_piece.lead`: var biten ligger i klippets fades).
  Den nya tagningen får inga egna fades. PASTE ger som förut bara fades som börjar/slutar med biten.

## M4: till ljudkärnan

Stockens spårbygge (`0x08124030`) skickar varje bit till M7 som meddelanden: 0x16b (index),
0x16f, 0x166, 0x167, 0x168. Efter 0x168 (anropet vid `0x0812428c`) skickar `clip_fade_send`
två meddelanden till, men bara för en bit som ligger i en fade:

- 0x169: ticks från tagningens början till bitens början (låga 16 bitar) och fadens längd (höga).
- 0x16a: ticks från bitens slut till tagningens slut och fadens längd.

Klipp utan fade ger inga extra meddelanden, eftersom kön till M7 bara rymmer 256. Biten säger
vilken tagning den kommer från: `seg.extra` = `0x4641xxxx` från `clip_list` (med delade filer
pekar `seg.asset` på filens ägare). Annars används `seg.asset`, som hos stock. Båda kontrolleras
mot tagningens spår och gränser.

## M7: spelaren

Stockens spårspelare (0x5a8 byte): bitar på +0x98, 40 byte var, högst 32. Där används +8
(ström), +0x10 start, +0x18 slut och +0x20 offset. +4 och +0xc används inte. Den har två röster
på +0x20 och +0x58, 0x38 byte var: +0 på, +1 slutar, +8 filposition, +0x18 fördröjning,
+0x20 sampel kvar till bitens slut, +0x28 stockens ramp. +2..3 och +0x10..0x17 används inte.

- Meddelandena väljs i tabellen på `0x0805749c`. 0x169 och 0x16a går ingenstans i stock, men
  här sparas de i bitens +0xc och +4. 0x16b nollar dem först, så en bit utan fade aldrig får
  gamla värden.
- När en röst startar en bit (stockens `0x08056e34`, alla fyra anrop) räknar `fade_start` om
  tickarna till sampel med stockens omvandling (`0x0804cba8`, tempot just då). Resultatet sparas
  i rösten: sampel från tagningens början till bitens slut, fade in, sampel från bitens slut
  till tagningens slut och fade out (de tre sista i steg om 16 sampel).
- Efter stockens ramp (`0x0805ce20`, ett anrop per röst och block) multiplicerar `fade_ramp`
  blocket med in(bas − kvar) · ut(svans + kvar). Det är två raka linjer från 0 till 1, linjärt
  över blocket. En röst som slutar behåller förstärkningen från bitens slut under stockens
  256-sampelsövertoning.
- Utan fades är allt som i stock, sampel för sampel (testat).

Koden ligger i `src/fade_m7.c` och länkas in i loop-området (`src/loop7.ld`, 0x0809A000).

## Test

`tests/test_fade.py` (20 kontroller): fält, standardvärde, sparning, meddelandena per bit
(varv, delade filer, en nyare tagning över fadens början). Stockens transport på 120 BPM och
stockens spelare med en ström som läser 1,0: kurvan exakt (fel < 0,001), varv för varv,
med fördröjning, stopp mitt i en fade (ingen uppgång under stockens avtoning), och identiskt med stock utan fades. Klippvyn: `test_clip.py` (rattar, UNDO,
REDO, SPLIT) och `test_edit_page.py` (bilden).

- Steg 66: FADE OUT-ratten vriden åt höger kortar faden (dess början flyttas åt höger).
  Fadelinjerna ritas även på tidslinjen, inom klippets ruta (`clip_paint` → `fade_lines`).
- Steg 69: linjen 1 px. FADE OUT-ratten på skärmen ritas speglad (OFF längst till höger), så den
  vrids åt samma håll som den fysiska ratten.
