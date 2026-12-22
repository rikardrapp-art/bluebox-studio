# Tidslinjen på EDIT

Ritas ovanpå stockens tidslinje (`src/timeline_m4.h`, del av edit4-koden):

- **IN–OUT**: hela området är fyllt bakom klippen (mörk cyan med LOOP,
  annars grått), med ett 3 px band i överkant och 2 px linjer vid IN och
  OUT: cyan när LOOP är på, rött när PUNCH är på, ljusgrått annars.
- **Rutnät** (i stället för stockens, som såg lika ut vid varje zoom): slag,
  takter, 4 takter ..., minst 8 px isär; var fjärde linje är ljusare. Efter
  en zoom visas bredden (`8 BARS`, `ALL`) i 1,2 s.
- **Markers**: en liten gul flagga (5×7 px) i överkant med markerns nummer,
  1–8 från vänster till höger. Ingen linje, så de tar lite uppmärksamhet.
- **SNAP** visas nere till höger (vit 3×5-text på svart).
- **Valt spår**: bred vit ruta till vänster och en tunn vit linje längs raden,
  bakom klippen. Övriga spårs rutor är gråa, armade röda.

## Valt spår

Edit-funktionerna (sida 2) gäller ett spår: **stockens valda spår**
(`session+0x7398`, sätts av `0x08121c90`, som skickar notis 0x63 till alla
sidor), alltså spåret man väljer på mixern. Det markeras i tidslinjen.

Stockens rader är bara **4 px höga med 6 px mellan** (cirka 1 mm), för
smala att sikta på. Ett tryck på en rad väljer ändå det spåret (bonus); sedan
flyttar stockens touch markören som förut (till närmaste takt). Den röda
rutan till vänster om raderna är stockens **arm**-markering, inte val.

## Stock (spårat)

Tidslinjewidget: EDIT-vyn +0x98, byggs av 0x0812ff14, vtabell 0x0814b94c
(bara EDIT). Rektangel +4 {x, y nerifrån, b, h}. Synligt område: start
+0x30c0, längd +0x30c8 (int64 ticks); en tick ritas vid
`x = rect.x+10 + (tick-start)/längd*(rect.b-15)` (rita 0x0812f720, touch
0x0812f9a4). Rader: antal +0x30d8 (spårantalet), höjd +0x30dc, rad i vid
`y = topp-(i+1)*(höjd+2)`, arm-flaggor +0x30e0+i. +0x30d0/+0x30d1 = rita om.
Färgindex: 1 grå linje, 4 rosa (klipp), 5 cyan, 6 röd, 9 grå, 15 vit,
20 gul. Fyllning `0x0813647e(rect, färg, yta)`. Touch-punkten är {x, y} i
samma koordinater.

Patchar: vtabell plats 1 (rita, 0x0814b950) och 5 (touch, 0x0814b960).

## Teststeg på maskinen (`~/bluebox/steg/5-edit-timeline`)

1. Markers syns som små numrerade flaggor, IN–OUT som band; färgen följer LOOP/PUNCH.
2. Välj ett spår på mixern, gå till EDIT: raden är markerad.
3. Tryck på en rad i tidslinjen: markören flyttas som förut (och spåret
   väljs om man träffar).

## Varv på upprepade klipp

Ett loopande klipp (Play på) får ett svart streck tvärs över sin rad vid
varje varv, så att det syns att det är upprepat. Ligger varven tätare än 3
px (utzoomat) ritas vart k:te. Strecken ritas även där en nyare tagning
döljer klippet. Test: `tests/test_edit_page.py`.

## Arm och mute uppdateras direkt (2026-12-13)

Stock kopierar arm-rutorna (+0x30e0+i) bara när vyn byggs, så en arm via
MIDI syntes först efter sidbyte. Nu läses arm (0x162) och mute (0x160) för
varje spår från sessionen varje gång tidslinjen ritas; ändras något ritas
den om. Ett **mutat spår** får sina tagningar gråa i stället för rosa.
Mute-masken ligger i sidans `struct edit_state` (`tl_mute`).

## Följer spelhuvudet (2026-12-13)

Inzoomat (ratt 0 inte på hela låten) följer vyn spelpositionen, eller
markören när transporten står: när den hamnar utanför vyn eller passerar
7/8 av den hoppar vyn så att den står 1/8 in från vänster, på en
taktgräns. En sida i taget (som "nästa ruta"), inte rullning varje bildruta,
eftersom stock då skulle rita hela tidslinjen hela tiden. Sätts med stockens
`0x0812fcf4` (start/omfång, räknar om klipprutorna, ritar om).

Kod: tidslinjens ritning (`TL_SEC` i `src/timeline_m4.h`) ligger i ett
andra område för edit4, 0x08099000 (0x1000 byte, efter M7-cue-koden som
använder under 0x600), `build/edit4b.bin`.

## Inspelningen ritas medan den pågår (2026-12-13)

Stock lägger till tagningen i tidslinjen först vid stopp. Under inspelning
(`session+0x73d7`) ritas nu ett rött block på varje armat spår, från där
inspelningen började (spelpositionen när den startade, eller IN med Punch
In på) till spelpositionen (högst OUT med Punch Out på). Tidslinjen ritas om
bara när blockets slut flyttar en pixel, inte varje bildruta. Starten
sparas i sidans `struct edit_state` (`rec`).

Begränsning: byter man till EDIT mitt i en inspelning börjar blocket där
spelpositionen var när sidan visades.

## Steg 29 (2026-12-16, efter första testet på maskinen)

- Område, rutnät och spårval ritas i `edit_timeline_under`, kroken vid
  0x0812f914 (stockens anrop av 0x0813a1f8, som ritar klippen och markören).
- Hela låten (zoom 0): passerar spelpositionen sista klippets slut växer vyn
  med 16 takter i taget (`tl_whole`). Förut lämnade markören bilden.

## Steg 30 (2026-12-16)

- Linjal underst med taktnummer. Linjer bara vid numrerade takter (varje,
  eller var 4:e, 8:e ...), svaga slag inzoomat, streck i linjalen för takterna
  emellan. Ersätter rutnätet i steg 29, där mönstret såg lika ut vid flera zoomar.
- Radhöjden följer antalet spår (6 spår: 9 px, 12 spår: 3 px; stock 4).
- IN–OUT fylls rött med PUNCH. Markers: gul linje genom hela höjden.
- Valt spår: bara rutan till vänster; linjen längs raden är borttagen.
- Markören placeras om vid zoom (`tl_set`); stock gör det först när den flyttas.

## Steg 32 (2026-12-16)

- IN eller OUT ensam syns direkt: en ljus hake, öppen åt det håll området
  kommer (IN åt höger, OUT åt vänster). Likaså när OUT ligger före IN. En
  punkt på takt 1 (läge 0) går inte att skilja från "inte satt" och ritas inte.
- LOOP och PUNCH samtidigt: cyan yta med röda ränder och en röd list under
  den cyan. Förut doldes PUNCH av LOOP.
- Valt spår är alltid en vit ruta; är det armat har den en röd kärna. Förut
  var den bara en lite större röd ruta.

## Steg 33 (2026-12-16): ALL utan tomrum

Stock visar minst 30 takter, och `tl_whole` lade på 16 takter när markören gick
förbi slutet utan att ta bort dem igen. Nu slutar ALL vid den sista tagning som
spelar (upp till hela 4 takter, minst 8); markören efter slutet breddar vyn
precis så mycket som behövs och den krymper när markören går tillbaka.

## Masterpluppen (steg 96)
Längst ner till vänster, i linjalen under sista spårraden och bredvid takt 1:s siffra: huvudutgångens (kanal 12, session+0xe78) plupp. Ljusgrå, röd när mastern är armad, ihålig när den är mutad. Synkas varje bild i `tl_sync` (bit 28 armad, bit 29 mutad i tl_mute).

## Punch-linjerna (steg 98)
Med både LOOP och PUNCH är linjerna vid IN och OUT röda (PUNCH) och bandet överst turkost (LOOP); förut tvärtom, och det tunna röda bandet var svårt att se. När en inspelning väntar på IN (PUNCH på, uppspelningen före IN eller efter OUT, alltså nästa varv) blinkar de röda linjerna (300 ms). `tl_recording` ligger i edit4:s tredje kodyta.

## Väntar på IN (steg 100)
Steg 98 blinkade bara när spelpositionen låg utanför IN–OUT, men Record mitt i loopen väntar också (på nästa varv). Nu läses M7-transportens räknare till PUNCH IN (motorn+0x7880+0x180, DISARM.md): > 0 medan tagningen väntar. Då blinkar de röda linjerna, och inget ritas som inspelat förrän IN (den röda stapeln börjar vid IN). Tagningen som spelas in (stockens inspelningsplatser session+0x5f00+k·276) ritas inte som klipp under inspelningen: stock skapar den vid Record över punch-området innan något skrivits, vilket såg ut som ett tomt klipp över hela loopen.
