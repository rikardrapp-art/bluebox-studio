# EDIT-sidan

> Steg 37: START är en rad hög med SNAP under (SNAP finns på båda sidorna).
> SEL på en redan vald tagning tar bort området. SEL i en lucka: NOTHING.
> B växlar mellan EDIT och taklistan.
> Steg 38: sida 3 är klippvyn (dubbeltryck, se `POINTER_CLIPS.md`).
> Steg 39: SEL väljer ett klipp, <-> kopierar dess kanter till IN/OUT. SNAP
> och <-> överst på båda sidorna, START under på sida 1.
> Steg 40: rad 1 (SNAP, IN, SEL, OUT) och rad 2 (<, MARK, >, <->, START) är
> lika på båda sidorna; rad 3 är PUNCH, LOOP eller redigeringen. Två snabba
> tryck på IN, OUT eller START öppnar stockens tidsruta.
> Steg 41: B är klippvyn (det valda klippet, annars det vid markören), B igen
> går tillbaka; SEL två gånger gör det inte längre. Klipplistan nås med EDIT en gång till, som i stock.
> Steg 42: inget klipp väljs längre. <-> står ensam mellan IN och OUT, rad 2 är
> START, <, MARK, > i samma kolumner som rad 1. B gäller klippet vid markören.
> Steg 43: en enda sida (ändrat i steg 44), A är UNDO och ALL finns. Det som står om två
> sidor, SEL, tiderna på knapparna och SNAP i tidslinjens hörn nedan är historia.

## Steg 44: två sidor igen (2026-12-17, gäller)

```
 båda         [  IN   ][<CLP>][ OUT  ][ BAR  ]
 1 inspelning [ PUNCH ][ LOOP ][ UNDO ][ REDO ]
              [ <  ][ S  ][ M  ][ >  ][ AUTO ]
 2 redigering [  ALL  ][ RIPL ][ UNDO ][ REDO ]
              [ SPLIT ][ COPY ][ CUT  ][ PASTE ]
```

- Steg 122: B är automationsvyn (AUTOMATION.md); B igen är klippvyn och B igen tidslinjen (steg 125); klippvyn öppnas
  med tidslinjens zoom och läge (dubbeltryck på ZOOM: hela klippet),
  eller med två snabba tryck på en tagning. AUTO heter READ, REC eller OFF.
- A byter sida, B var klippvyn fram till steg 122. I klippvyn byter A
  rattgrupp (som SET). REDO finns från steg 45, RIPL från steg 46.
- Rutnät 4 × 3, 72 × 38 px (16 × 8,5 mm). Knappytan är 116 px (135 i steg 43),
  tidslinjen 103 px (84).
- Tidslinjen: ingen fyllning mellan IN och OUT. Strecken är cyan (LOOP), röda
  (PUNCH), annars grå; med båda är strecken cyan och bandet i toppen rött. Markers och START är bara flaggor i toppen.
- Vartannat varv av ett loopat klipp är mörkare.
- Hoppratten (`clip_edge` i clip4): bara kanter som syns, och varje varv.

## Steg 43: en sida (2026-12-17, ersatt av steg 44)

```
 [ < ][ S ][ M ][ > ][ IN ][|-|][OUT]   platser i låten
 [ BAR ][ ALL ][ RIPL ][PUNCH ][LOOP]   det som är på (RIPL: tomt till steg 45)
 [ SPLIT ][ COPY ][  CUT  ][ PASTE  ]   redigera
```

- PUNCH och LOOP står rakt under IN, |-| och OUT. S = START, M = MARK; < och >
  stannar även vid S när den är på.
- IN, OUT och S visar inga tider: tidslinjen visar tiden en stund vid tryck
  (`TL_MSG_TIME`), två snabba tryck öppnar stockens tidsruta.
- Stockens rubriker, deras botten (+0x8c) och Enable är urkopplade. Tidslinjen
  tar 8 px av deras rad och har 13 px linjal med dubbelt så stora taktsiffror och räknare.
- **A** är UNDO (även i klippvyn), **B** klippvyn. Gör om (håll A) kommer i steg 44.
- Klippvyns knappar: <, SNAP, SET, >. ALL: knapp 0x185, se `POINTER_CLIPS.md`.

Spårningen står i `EDIT_SPARNING.md`, markers i `MARKERS.md`, loopen i
`LOOP.md`.

## Design (beslut 2026-12-06, ändrad samma kväll)

```
 Sida 1: TRANSPORT                    Sida 2: EDIT (A växlar)
   PLAY FROM ┃  IN    S    OUT           SNAP  ┃  IN    S    OUT
 [  9:1   ]  ┃ [17:1] [E] [25:1]      [ BAR ]  ┃ [17:1] [E] [25:1]
 [ Enable ]  ┃ [PUNCH]    [LOOP]      [UNDO][COPY][CUT][PASTE]
 [   <    ][  MARK  ][   >   ]        [   <   ][  MARK  ][   >   ]
```

- **Exakta tider överallt.** Inget tvingas till hela takter längre (Rikards
  beslut: klipp ska kunna väljas exakt; SNAP = Bar ger hela takter ändå).
  LOOP och PUNCH avrundar inte. Markers-hoppen under uppspelning väntar
  fortfarande till taktgränsen.
- **SNAP** (Off, 1/16, 1/8, 1/4, Bar; id 0x180; från steg 60 kortast till vänster) gäller båda sidorna:
  rattarna, tryck på tiderna och MARK. Ställs med tryck på SNAP (sida 2).
- **Tryck på en tid** (PLAY FROM 0x170, IN 0x171, OUT 0x172): sätts till
  spelpositionen på SNAP-rutnätet. Stockens ruta för att skriva in tid
  används inte längre.
- **SEL** (id 0x17d) står mellan IN och OUT över värde- och rubrikraden
  (cirka 40 × 57 px, 9 × 13 mm): IN och OUT sätts exakt till kanterna på
  tagningen som hörs vid spelpositionen på valt spår (nyaste med Play på;
  för ett redigerat spår den bit det spelar). IN- och OUT-rutorna lämnar 20
  px var.
- **Acceleration i skärmpixlar** (2026-12-07): rattens hastighet (råenheter
  per ms, utjämnad; paus över 250 ms eller byte av riktning nollställer) ger
  pixlar per rattsteg: 0 under 1,5 enheter/ms, sedan 0,75·(v−1)², högst 48 px
  (en sjättedel av tidslinjen). Pixlarna räknas om till ticks med
  tidslinjens skala (omfång / bredd), så en vridning känns likadan vid varje
  zoom. Är steget mindre än rutnätet, eller vridningen långsam, flyttas ett
  SNAP-steg; snabbare steg landar på SNAP-rutnätet. Konstanterna (1,5, 0,75,
  48) justeras på maskinen.
- **Rattarna** (båda sidorna): 0 zoom (hela låten, 64, 32, 16, 8, 4 takter;
  vyn börjar en fjärdedel före spelpositionen, på en taktgräns), 1 markören
  i SNAP-steg, 2 spår (stockens val, 0x08121c90, ett per steg), 3 **hoppar**
  markören till nästa/föregående punkt, ett klick per punkt: låtens början,
  IN, OUT, markers och kanterna på aktiva tagningar på valt spår (ändrat
  2026-12-13; flytten av hela IN–OUT är borttagen, IN och OUT sätts med tryck
  och SEL). SNAP är alltså markörrattens upplösning; värdet visas
  alltid i tidslinjens nedre högra hörn (3×5-typsnitt). Ratt 1
  accelererar i skärmpixlar (ovan); zoom, spår och hopp går ett steg i taget.
- **Zoom**: stock sätter alltid tidslinjen från 0 till låtens slut (minst 30
  takter) i `0x0812fcf4`; kroken vid 0x08130764 (`edit_timeline_range`)
  sätter start/omfång när zoom är på. Touch räknar med samma fält.
- Edit gäller **stockens valda spår** (mixern), markerat i tidslinjen.

### Klipp som pekare (steg 1–2 byggda, se `POINTER_CLIPS.md`)

Varje klipp är en tagning i stock med två extra fält: startpunkt i filen och
loop-längd (med en flagga för pekarklipp); källan är filnamnet, som varje
tagning har. CUT mitt i ett klipp ger två klipp, CUT
som täcker ett klipp tar bort det, PASTE ger ett nytt klipp överst, CUT
lägger också i klippbordet (CUT + PASTE = flytta). Inga WAV-filer skrivs;
EXPORT (bland projektfunktionerna) skriver en kopia av projektet med riktiga
filer. B-sidan (stockens Edit Configuration) visar klippen: orörda tagningar
som en rad, klipp ur samma fil grupperade under filen (SORT: TAKE / TIME),
pekarklipp i egen färg, ×N för upprepning, highlight på det som hörs. Vald
rad: rattarna styr position, REP (varv), start och slut; knappar ACTIVE,
DUP, SORT, FADE, Clean up. Först spåras B-sidan.

## Kod

- `src/edit_page_m4.c` + `src/edit4.ld` (0x0809A800, 0x1800 byte, och
  tidslinjens ritning på 0x08099000, 0x1000 byte, sedan 2026-12-13; Auto
  Disarm flyttad till slutet av cue4-området, 0x0809DC00, cue4 krympt till
  0x1C00 där under 0x700 används). Använder 5212 byte.
- Vyn byggs av 0x08130bbc in i UI-roten (+0x126000, 0x4538 byte, ingen plats
  kvar): de elva knapparna (160 byte var, 0x08138154) och sidans tillstånd
  (`struct edit_state`, `clip_params.h`) allokeras i ett block ur den
  permanenta arenan; blocket ligger i `LOOP_LINE->ui_button`.
- Patchar: bygget (anrop vid 0x08134a98), layouten (vid 0x08130f20),
  vtabellen 0x0814b9cc plats 12 (knappar) och 13 (rattar, uppdatering
  107/108/212), tidslinjens klipprutor (0x081306be) och omfång (0x08130764).
- Knapp-id: 0x178 LOOP, 0x179 PUNCH, 0x17a <, 0x17b MARK, 0x17c >, 0x17d SEL,
  0x17e SNAP, 0x17f COPY, 0x180 CUT, 0x181 PASTE, 0x182 UNDO. Stockens
  värderutor 0x170–0x172 fångas (tryck = spelpositionen).
- Transporten läses med 0x08122418 och skrivs med 0x08125440 (sparar, skickar
  till M7, uppdaterar sidan), samma väg som stockens knappar.
- Sidbyte: `pc_button_a` (pc_m4.c) anropar `edit_page_flip` via
  `LOOP_LINE->spare[0]` och visar vyn igen (UI-händelse 0xce). PLAY FROM-värdet
  och dess Enable, PUNCH och LOOP kopplas ur vyn på sida 2, SNAP och
  edit-knapparna på sida 1. Stockens två punch-Enable är alltid urkopplade.
- Test: `tests/test_edit_page.py` (57 kontroller), förhandsbild
  `tests/edit-page-preview.png` (ignoreras av git). Rubrikerna (6 px) ritas inte av testriggen.

## Teststeg på maskinen (`~/bluebox/steg/10-edit-knobs`)

1. Sidorna ser ut som skissen; SEL går att träffa; rubrikerna IN och OUT
   syns bredvid SEL.
2. Tryck på IN, OUT och PLAY FROM: sätts där markören står (stillastående)
   eller där det spelar, på SNAP-rutnätet. Ingen inmatningsruta.
3. SEL på en tagning: IN och OUT hamnar exakt på dess kanter.
4. Ratt 1 flyttar markören, ratt 2 väljer spår (vita linjer följer), ratt 3
   flyttar hela IN–OUT (även medan loopen spelar); vrid snabbt: större steg.
   SNAP syns nere till höger i tidslinjen.
5. Ratt 0 zoomar tidslinjen; vyn följer markören; tryck på tidslinjen
   träffar rätt även inzoomat.
6. LOOP/PUNCH med IN/OUT mitt i en takt: inget flyttas.

## Fel hittade på maskinen i steg 28, rättade i steg 29

- **Dolda knappar tog trycken.** En vys barn ligger i en dubbellänkad lista:
  ritning följer +28/+36, touch följer +24/+32. Urkopplingen ändrade bara den
  första, så stockens punch-Enable låg kvar under MARK, > och nedre delen av
  PUNCH/LOOP, och sida 1:s knappar under SNAP, UNDO, COPY, CUT och PASTE. Nu
  används stockens egna 0x0813a344 (lägg till) och 0x0813a362 (ta bort).
- **Rattarna fastnade åt ena hållet.** Stockens rattmodell stannar vid 0 och
  vid sitt största värde, och ratt 0 och 1 delar modell. Modellen ställs nu i
  mitten före varje vridning (`knob_steps`).

## Steg 30 (2026-12-16, efter andra testet på maskinen)

- **SNAP 1/8 och 1/16 såg ut som 1/4:** stock ritar markören avrundad till
  hela slag (0x08130096). Nu `edit_timeline_cursor`, exakt. Markörens läge
  står nere till höger (takt:slag:sextondel); IN och OUT visar sextondelen när
  de ligger utanför slaget.
- **Zoom:** hela låten, sedan bara nivåer som är smalare än låten.
- **Rattar:** pixelaccelerationen är borta; snabb vridning tar upp till 8
  SNAP-steg per klick. Spårratten stannar vid projektets antal spår.
- COPY/CUT/PASTE/UNDO visar vad som hände mitt i tidslinjen (COPIED, CUT,
  PASTED, UNDONE, NOTHING, STOP FIRST).

## PASTE flera gånger (steg 135, 138)

PASTE lämnar markören vid kopians slut, så att nästa PASTE hamnar direkt efter (PASTED X2, X3 ...), med klipp, ALL,
RIPL och automation. UNDO och REDO av en PASTE tar markören med sig, om den inte har flyttats och ingen annan ändring
har kommit emellan. `edit_state.paste_*`, i `clip_button`. I automationsvyn: `paste_next` i `auto_m4.c`; medan låten
spelar står markören kvar där, men kopiorna hamnar ändå i rad.

