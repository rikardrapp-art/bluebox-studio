# MIDI Controls

TOOLS → **MIDI Settings** → raden **MIDI Controls** (tryck på den, eller B
med raden vald; B på sidan går tillbaka): transport, spårval, loop och
markers från vilken MIDI-kontroller som helst. Steg 73: egen sida, raderna i
grupper under rubrikrader (TRANSPORT, TRACK, MOVE), inlärning bara med
**Learn**-knappen. Globalt (settings.tml), inte per
projekt, så en kontroller lärs in en gång.

| Rad | Gör |
|---|---|
| Ctrl Ch | kanal för alla kontroller: All, None (av), 1–16 |
| Play / Stop / Rec | som maskinens knappar |
| Track − / Track + | valt spår (mixern, EDIT, det som redigeras) |
| Select 1-12 | väljer spår direkt, en egen knapp per spår (lärs in i följd, se nedan) |
| Loop | LOOP av/på (som EDIT-knappen) |
| Marker − / Marker + | hoppa till föregående / nästa marker (som < och >) |
| Set Marker | MARK vid markören |
| Rewind / Forward | markören en takt; hålls knappen spolar det (efter 300 ms, var 80:e ms; 4 takter per steg efter 1,5 s) |
| Punch | PUNCH av/på (som EDIT-knappen) |
| Metronome | projektets Metronome: Off → Rec → Play |
| Auto | volymautomationen på / av (AUTOMATION.md, id 0x2ac); lampan lyser när den är på |
| Mute / Solo / Arm Sel | valt spår av/på (som dess knappar) |
| Undo / Redo / Split / Copy / Paste | som EDIT-knapparna (valt spår, ALL och RIPL som på EDIT) |
| To Start / To IN / To OUT | markören dit |
| Set IN / Set OUT | IN eller OUT vid markören, på SNAP-rutnätet (som IN/OUT-knapparna) |
| Zoom − / Zoom + | tidslinjens zoom (inte i klippvyn) |
| Scene − / Scene + | förra/nästa sparade scen |
| Save Scene | nästa lediga scen (som snabbsparningen, håll A på MAIN) |
| MAIN / TRACK / FX / EDIT | som frontknapparna (TRACK ↔ Sidechain, FX-varvet, EDIT ↔ fillistan) |
| Clip View | klippvyn av/på på EDIT; från en annan sida först EDIT |

Steg 74: de 25 nya raderna har lediga id 0x18d–0x19a och 0x1c1–0x1cb (`mc_id()`),
rubrikerna 0x1d7–0x1d9 och 0x1cd–0x1cf (lagras inte). Tryck- och hållbitarna är 64 bitar.

Värden: Off, CC 0–127, Note 0–127. **Lära in:** välj raden, tryck
**Learn** (bandet säger LEARN: PRESS A CONTROL) och tryck på knappen på
kontrollern: raden får meddelandet och Ctrl Ch dess kanal (LEARNT). En
tryckning per Learn. Värdet kan också vridas fram. Medan sidan visas gör
kontrollerna ingenting.

Tryck = CC med värde > 0 eller Note On med anslag; släpp (CC 0, Note Off,
anslag 0) avslutar spolningen; kommer inget släpp (kabeln drogs ut) slutar den
efter 10 s, eller när raden ändras. Meddelandet går vidare till stock som förut
(stockens MIDI-karta påverkas inte).

**Select 1-12 (steg 83):** välj raden och tryck **Learn**. Bandet säger PRESS TRACK 1:
tryck knappen för spår 1, sedan den för spår 2 och så vidare. Vilka CC eller noter
som helst, de behöver inte ligga i följd. Tryck Learn igen när du är klar (eller lämna
sidan; efter den tolfte slutar det av sig självt). Första trycket glömmer de gamla
knapparna. En knapp som redan är tagen hoppas över. Raden visar knappen för spår 1.
Ett nummer som har en egen rad (Play på CC 41) gör bara det. En rad i stället för
tolv: stockens lista rymmer 47 rader. Spår 2–12 lagras tre per inställning
(0x2a3–0x2a6, mcselb–mcsele, 9 bitar var).

**Lampor (steg 79):** med **CC Echo** On och Map CC Sync på USB (MIDI Settings)
skickas 127 / 0 på Ctrl Ch (All: kanal 1) till de inlärda knapparna: valt spår
(övriga S släcks), Play, Rec (begärd eller pågående inspelning), Loop, Punch,
Metronome och Mute / Solo / Arm Sel. Bara det som ändras skickas; allt skickas
när kontrollern kopplas in eller ett projekt laddas. nanoKONTROL2 måste ha LED
Mode External (Korg Kontrol Editor). Övriga kontroller (Track, Marker, Set, Rewind, Forward, Stop och så vidare) lyser
medan de hålls in (steg 84), om knappen har en lampa.

## Kod

- `src/pc_m4.c`: id 0x295 (Ctrl Ch) och 0x296–0x2a0 (Play … Forward),
  enum med `src/midi_ctrl_names.h` (257 namn). Rader på MIDI-sidan.
- Fångst i `mo_next` (Cobalts ersättning för stockens sammanslagning av
  ingångarna, TIM4-avbrottet: DIN, USB-värd och dator): `mc_irq` sätter
  tryck- och hållbitar i `struct sc_bank` mot en kopia av inställningarna.
- `mc_main` i huvudloopen (efter `mo_main`): kopierar inställningarna var
  250:e ms; Play/Stop/Rec anropar stockens knapphanterare `0x08123c04` med
  händelse 0xf5 / 0xf6 / 0xf4; Track med `0x08121c90`; Loop, markers och
  spolning med `edit_action` i edit4 (bygget länkar edit4 före pcm4).
- Definitionstabellen växte från 0x295 till 0x2a1 poster (allokering
  0x499c, gränser 0x2a0, namnsökningens slut). Scen-sidans Select-knapp
  flyttade från id 0x2a0 till 0x2b0. Inställningarna använder 158 platser;
  kapaciteten höjdes från 160 till 200 (`0x08120a56`).
- Kostnad: en jämförelse per inkommande not/CC mot elva värden i avbrottet,
  och en kort koll per varv i huvudloopen.

Test: `tests/test_midi_out.py` (MIDI Controls-delen), `tests/test_scenes.py`.

- Steg 79: `mc_select` (nummer till spår), `mc_lights` (lamporna, efter `mo_live`).
  Id 0x2a2 ligger efter stockens tabell (0x2a7 poster sedan steg 83). 0x176 ser ledigt ut men
  stocken läser och skriver 0x175 i dess ställe. MIDI Controls ligger nu i pcm4:s
  andra område (0x080CA000, 6 kB).

## Teststeg på maskinen

1. MIDI Settings visar Ctrl Ch och elva rader, alla Off.
2. Välj Play, tryck PLAY på kontrollern: raden visar CC (eller Note) och
   Ctrl Ch kanalen. Gör samma för de andra.
3. Lämna sidan: Play, Stop, Rec gör som knapparna; Rec spelar in.
4. Track − / + byter spår (syns på mixern och i EDIT-tidslinjen).
5. Loop, Marker −/+ och Set Marker gör som EDIT-knapparna.
6. Håll Forward / Rewind: markören spolar, snabbare efter en stund,
   stannar när knappen släpps; även under uppspelning.
7. Starta om: inlärningen finns kvar, även i ett annat projekt.
