# Testplan på maskinen

Varje firmware i `~/bluebox/steg/<n-namn>/BLUEBOX.BIN` innehåller allt i
stegen före. Installera med `tools/flash.sh <steg>` (t.ex. `tools/flash.sh 21`, `tools/flash.sh original` för att gå tillbaka) med kortet i datorns kortläsare: kopierar, kontrollerar och matar ut; den gamla filen sparas i `~/bluebox/kort-backup/`. Sätt i kortet och starta.
Ha en kopia av officiella `~/bluebox/BLUEBOX.BIN` till hands för att gå
tillbaka, och prova klipp och rensning på en **kopia** av ett projekt.

Gång: testa steg 1, 2 och 3 för sig, sedan steg 23 för allt annat. Fungerar
något inte i steg 23, gå bakåt i tabellen för att se i vilket steg det kom.
Rapportera som "steg 23, B-sidan punkt 3".

| Steg | Nytt | Detaljerade teststeg |
|---|---|---|
| 1-duck | FX-ducking | DUCK.md |
| 2-duck-loop | Loop mellan Punch In/Out | LOOP.md |
| 3-duck-loop-disarm | Auto Disarm (TOOLS → User Settings) | DISARM.md |
| 4-edit-markers | EDIT sida 1: IN/OUT, PUNCH, LOOP, MARK, < > | MARKERS.md, EDIT_PAGE.md |
| 5-edit-timeline | Flaggor, IN–OUT-band, valt spår | TIMELINE.md |
| 6-edit-page2-snap | Sida 2 med A, SNAP | EDIT_PAGE.md |
| 7, 8 | Äldre klippversion (edits.bin), ersatt; hoppa över | – |
| 9-edit-sel-zoom | SEL, tryck på tider sätter från markören, zoom | EDIT_PAGE.md |
| 10-edit-knobs | Ratt 2 spår, ratt 3 flyttar IN–OUT, SNAP i hörnet | EDIT_PAGE.md |
| 11-edit-accel-zoom | Acceleration efter zoom | EDIT_PAGE.md |
| 12–16 | Pekarklipp steg 1–5 (fält, edits, B-listan, rattar, Del) | POINTER_CLIPS.md |
| 17-clip-keep-original | CUT/rattar ändrar aldrig en inspelad tagning | POINTER_CLIPS.md |
| 18-bpage-sort | B-sidan File → Sort (Take/Time) | POINTER_CLIPS.md |
| 19-punch-take-end | Punch slutar vid OUT, fortsätter spela, Auto Disarm | DISARM.md |
| 20-delete-keeps-original | Delete på original som klipp spelar stänger bara av | POINTER_CLIPS.md |
| 21-bpage-start-rep | B-sidan: ratt 1 start, 2 slut, 3 flytta; REP − xN + i knappraden | POINTER_CLIPS.md steg 9 |
| 22-timeline-laps | Streck vid varje varv på upprepade klipp i tidslinjen | TIMELINE.md |
| 23-make-wav | B-sidan File → Make WAV: pekarklipp blir egen fil | POINTER_CLIPS.md steg 10 |
| 24-midi-arm-dup | Arm via MIDI spelar in och monitorerar; tidslinjen visar arm direkt och mutade spår gråa; B-sidan File → Dup; ratt 3 hoppar mellan punkter | nedan |
| 25-follow | EDIT inzoomat: vyn följer spelhuvudet och markören, en sida i taget | nedan |
| 27-rec-live | EDIT: rött block växer på armade spår under inspelning; plats för fler inställningar; B-sidan File → Flatten | nedan |
| 26-midi-controls | MIDI Settings: Play, Stop, Rec, Track ±, Loop, markers, spola från valfri kontroller (lär in) | MIDI_CONTROLS.md |
| 28-usb-clock | MIDI Settings → USB Clock (Off / Port 1 / Port 2): klocka, start och stopp till enheten på USB-A (SQ-1). **Fungerar på maskinen (2026-12-16)** | nedan |
| 29-timeline-fix | EDIT: knapparna träffar rätt (MARK, >, LOOP, hela sida 2), rattarna fastnar inte, tydligare IN–OUT, rutnät efter zoom, nytt spårval, vyn följer efter sista klippet | nedan |
| 30-clips-fix | COPY/CUT/PASTE/UNDO och B-sidan fungerar (fältplatsen), taktnummer, högre spår, exakt markör, zoom utan dubbletter, röd PUNCH-yta, markerlinjer | nedan |
| 31-blist-select | B-sidan: markeringen följer klippet, listan växer inte när rattarna vrids | nedan |
| 32-timeline-marks | IN/OUT syns var för sig, LOOP och PUNCH syns samtidigt, valt armat spår vitt med röd kärna | nedan |
| 33-zoom-all | ALL slutar vid sista tagningen; CUT på tomt område säger NOTHING och behåller urklippet | nedan |
| 34-mark-merge | Originalraden gör inte nya klipp, en sparning per ändring, Mark, Merge, To WAV, Sort borta | nedan |
| 35-markers-syns | Markers, ensam IN/OUT, orden (CUT, NOTHING ...), varvstreck, mutade spår i grått och rött under inspelning syns på timelinen | nedan |
| 36-split-start | SPLIT, START i en knapp, främre klipp täcker bakre, klipp inom IN–OUT i cyan på timelinen och B-sidan, B-sidan en ren lista med takterna först | nedan |
| 37-sel-b | SEL på inspelningar med inräkning, SEL igen avmarkerar, rätt radhöjd och färger på B-sidan, B växlar till och från EDIT, START en rad hög med SNAP under | nedan |
| 38-klippvy | Dubbeltryck på ett klipp: klippvyn med rattar (START, END, REPEAT, ZOOM / MOVE, LAP, SOUND), valda klipp går att räkna, Dup borta | nedan |
| 39-select | Tryck på ett klipp väljer det, CUT/COPY tar det valda, <-> kopierar till IN/OUT, SNAP på samma plats på båda sidorna | nedan |
| 40-layout | Samma två rader på båda sidorna, <-> under SEL, dubbeltryck på IN/OUT/START öppnar tidsrutan | nedan |
| 41-b-klipp | B öppnar och stänger klippvyn, EDIT igen visar klipplistan | nedan |
| 42-in-ut | Inget valt klipp: IN/OUT gäller för allt, <-> sätter dem på klippet vid markören, B öppnar det | nedan |
| 43-all | En enda EDIT-sida, A ångrar, ALL: redigera alla spår samtidigt | nedan |
| 44-tva-sidor | Inspelning och redigering var för sig, högre och renare timeline, hopp och klippvyn rättade | nedan |
| 45-redo | REDO, och UNDO för inspelningar | nedan |
| 46-ripl | RIPL; LOOP med PUNCH enklare ritat; klippvyn: tryck väljer klipp, varven som på tidslinjen | nedan |
| 47-bounce | Bounce i stället för Merge; tydligare streck mellan klippen; <CLP> | nedan |
| 48-filer | Listan visar filer med riktiga namn, Clean, To WAV borta; repeat-klipp mitt i varv blir ett klipp | nedan |
| 49-add | File → Add lägger filen vid markören | nedan |
| 50-utan-dj | DJ EQ borttagen | nedan |

## Titta extra på

1. **Ducking** (steg 1): pumpar rätt, inget sprak, CPU-mätaren.
2. **Loop** (steg 2): skarven vid OUT → IN hörs inte; MIDI-klockan till
   externa maskiner håller takten varv efter varv.
3. **Punch + loop** (steg 2/19): inspelning startad mitt i loopen börjar
   nästa varv; tagningen går exakt IN–OUT; med Punch av skriver varje varv
   över.
4. **Markers-hopp under uppspelning** (steg 4): sker på nästa ettslag, klockan
   håller.
5. **Knappstorlek och rubriker** (steg 4/9): går SEL och tiderna att träffa,
   syns PLAY FROM / IN / OUT i det lilla typsnittet.
6. **Rattarna** (steg 11): långsamt = ett SNAP-steg, snabbt = lika fort på
   skärmen oavsett zoom. Gränserna är gissade, säg hur det känns.
7. **Klipp** (steg 23): CUT mitt i, PASTE, REP (− och + i B-sidans knapprad), start/slut/flytta (ratt 1–3), UNDO; skarvar
   och varv i upprepade klipp hörs inte; spara, ladda om projektet, allt
   ligger kvar. Make WAV på ett klipp: låter likadant, väntan, laddas om.
8. **Del unused WAVs** (projektmenyn, stock) på en kopia: klippen spelar
   efteråt.
9. **Export** (stock, för planen i EXPORT.md): arma Main, spela in med
   uppspelning; tas WAV-uppspelningen med eller inte? Slå på Rec FX WAV och
   se vad FX1/FX2-filerna innehåller.

## Steg 24

1. MIDI-mappa Rec på ett spår (Learn). Arma med MIDI-knappen: ingången hörs,
   spela in: tagningen innehåller ljud (stock: tom tagning, ingen monitor).
2. Stå på EDIT och arma/avarma med MIDI: den röda rutan i tidslinjen
   ändras direkt, utan sidbyte.
3. Muta ett spår (mixern eller MIDI): dess klipp blir gråa på EDIT.
4. B-sidan: välj en tagning, File → Dup: en kopia direkt efter, spelar
   likadant. UNDO (EDIT sida 2) tar bort den.
5. EDIT, ratt 3: markören hoppar till nästa/föregående punkt (början, IN,
   OUT, markers, klippkanter på valt spår), en per klick.

## Steg 25

1. Zooma in (ratt 0) till 8 eller 4 takter och spela: när strecket når
   nära högerkanten hoppar vyn fram så att strecket står strax in från
   vänster. Inga hack i ljudet när vyn hoppar.
2. Stoppat: vrid markören (ratt 1) eller hoppa (ratt 3) förbi kanten: vyn
   följer med, åt båda hållen.
3. Hela låten (ratt 0 längst ut): vyn står still som förut.

## Steg 27

1. Stå på EDIT, arma ett eller två spår, spela in: ett rött block växer
   på de armade raderna från där inspelningen började. Vid stopp ersätts det
   av stockens rosa tagning.
2. Med PUNCH på: blocket börjar vid IN och slutar vid OUT.
3. Lyssna efter hack medan blocket växer (det ritas om några gånger i
   sekunden); titta på CPU-mätaren.
4. B-sidan, välj en rad på ett spår med flera tagningar och klipp,
   File → Flatten: efter en stund en enda tagning som låter likadant
   (lyssna på skarvarna och loopande klipp). UNDO: de gamla tillbaka.
5. Flatten på ett spår med filer i olika samplingsfrekvens: inget händer.

## Steg 28

1. SQ-1 (avstängd först) på USB-A, inget i SYNC IN. TOOLS → MIDI Settings →
   USB Clock: Port 2. Tryck PLAY: SQ-1 startar och följer tempot. Annars
   Port 1.
2. Ändra BPM medan det spelar: SQ-1 följer med. STOP: SQ-1 stannar.
3. Starta SQ-1 för hand med bluebox stoppad: bluebox tempo ändras inte.
4. Spela några minuter med nanoKONTROL eller SQ-1 inkopplad: inga hack.

## Steg 29

1. EDIT sida 1: MARK, <, > och hela ytan på PUNCH och LOOP gör rätt sak.
   Sida 2 (A): SNAP, UNDO, COPY, CUT och PASTE likaså.
2. Välj spår 6 på mixern, gå till EDIT: ratt 2 når spår 1 och 12.
3. Zooma helt in och helt ut: markörratten går åt båda hållen direkt.
4. Spela förbi sista klippet, inzoomat och med hela låten: vyn följer med.
5. IN–OUT, rutnätet, zoomtexten och valt spår går att läsa på skärmen.

## Steg 30 (börja med ett rent projekt, inte ett som redigerats i steg 29)

1. Sida 2: sätt IN och OUT med SEL, CUT, UNDO, COPY, PASTE: texten i mitten
   säger vad som hände, klippen ändras, ingen hängning.
2. B-sidan: vrid ratt 1–3 på ett klipp: samma klipp ändras, inga nya rader.
3. SNAP 1/16: markören flyttas i sextondelar; läget står nere till höger.
4. Zooma ut och in: taktnumren, inga dubbla nivåer, markören står kvar.
5. MARK: gul linje. PUNCH på: röd yta. Spårratten stannar på sista spåret.

## Steg 31

1. B-sidan: välj en inspelad tagning, vrid ratt 2 många klick: en ny rad
   (klippet) första gången, sedan inga fler; klippets slut ändras.
2. Ratt 3: flytta klippet förbi ett annat: samma klipp är fortfarande valt.
3. UNDO på EDIT sida 2 tar tillbaka originalet.

## Steg 32

1. Sätt bara IN (inte på takt 1): en hake öppen åt höger syns direkt. Sätt
   OUT: området fylls.
2. LOOP och PUNCH på: cyan yta med röda ränder.
3. Armera två spår och vrid spårratten: det valda är vitt med röd kärna.

## Steg 33

1. Zooma ut helt: låten fyller bredden. Markören förbi slutet: vyn växer lite,
   och krymper när den går tillbaka.
2. CUT, UNDO, CUT på samma område: vilket ord visas vid den andra CUT?

## Steg 34 (projektet Demo Ren)

1. B-sidan: vrid ratt 2 på en inspelad tagning (ett klipp tillkommer). Välj
   originalraden igen och vrid: markeringen hoppar till klippet, inget nytt.
2. CUT, UNDO, CUT direkt efter varandra på EDIT sida 2.
3. File → Mark, tryck på tre rader, File → Remove. UNDO på EDIT sida 2.
4. Mark på två klipp nära varandra på ett spår, File → Merge: en ny tagning.

## Steg 35

Orsak: skärmen ritas i två lager. Timelinens svarta botten ritades sedan
steg 29 även i det övre och täckte det som ritas ovanpå tagningarna.

1. MARK på EDIT, flytta markören: gul linje med numrerad flagga står kvar.
2. Bara IN satt: en ljus hake öppen åt höger.
3. CUT på ett tomt område: ordet NOTHING visas. CUT, UNDO, CUT: CUT varje gång.
4. Spela in: rött block växer på den armade raden. Muta ett spår: grått.

## Steg 36

1. EDIT sida 2: markören mitt i ett klipp, SPLIT, en bit längre fram SPLIT
   igen, markören på biten, SEL (cyan), CUT. Lyssna på skarvarna. UNDO ×3.
2. SPLIT mitt i ett varv på ett loopat klipp: ska låta som förut.
3. Två klipp över varandra: bara det främre syns där de överlappar.
4. EDIT sida 1: START sätter starten vid markören (grön flagga), en gång
   till på samma ställe: OFF. PLAY från stopp startar där.
5. B-sidan: takterna först, samma klipp cyan, rattarna ändrar inget. Det som
   spelas är vitt; i stopp det som ligger vid markören.
6. Ta bort alla klipp av en inspelning: den kommer tillbaka i grått.

## Steg 37

1. SEL på den första inspelningen på ett spår (den med inräkning): cyan. SEL
   igen: avmarkerad. SEL i en lucka: NOTHING.
2. B: alla rader lika höga. Valt klipp cyan, det som spelas grönt, det som är
   av grått, markerade (File → Mark) gula.
3. B igen: tillbaka till EDIT.
4. EDIT sida 1: START en rad hög, SNAP under.

## Steg 38

1. Markören på ett klipp, B (från steg 41):
   klippvyn. Dubbeltryck på ett klipp i timelinen gör samma sak. Sitter de ritade rattarna
   som de riktiga? A: tillbaka.
2. START, END, REPEAT: korta och förläng. Känns stegen lagom (SNAP)? Lyssna.
3. Förläng över ett klipp bredvid, lyssna, korta igen: grannen är tillbaka.
4. SET: MOVE, LAP, SOUND. UNDO efter varje.
5. < och > mellan klippen, ZOOM vid en kant.
6. IN-OUT över flera klipp: går det att se hur många som är valda?
7. Ändra, vänta en sekund, stäng av och på: ändringen finns kvar.

## Steg 39

1. Tryck på ett klipp i timelinen: cyan. Tryck på tom yta: avmarkerat.
   SEL gör samma sak vid markören.
2. CUT på ett valt klipp, UNDO. IN/OUT och LOOP ska ligga kvar.
3. Välj, <->, byt spår, CUT: samma takter försvinner där.
4. Välj, COPY, flytta markören, PASTE: varven följer med.
5. (Klippvyn: se steg 41.)

## Steg 40

1. Byt sida med A: de två översta raderna står stilla. Går < och > att träffa?
2. Två snabba tryck på IN: tidsrutan öppnas och visar den gamla tiden. Skriv in
   en tid. Samma med OUT och START.
3. Två snabba tryck, sedan avbryt: IN och OUT som förut (START blir på).

## Steg 41

1. Välj ett klipp, B: klippvyn för det. B igen: tillbaka till samma sida.
2. Inget valt, B: klippet vid markören. Tom plats: NOTHING.
3. EDIT en gång till: klipplistan. EDIT eller B där: tillbaka.
4. Från klippvyn: EDIT, EDIT. Hamnar du rätt?

## Steg 42 (ersätter det som står om valt klipp i 39 och 41)

1. Tryck på ett klipp, <->: IN/OUT på dess kanter. Igen: inget område.
2. <->, CUT, UNDO. <->, COPY, flytta markören, PASTE: varven följer med.
3. <->, byt spår, CUT: samma takter försvinner där.
4. B: klippet vid markören. < och > där: markören följer med.
5. START av: flytta markören, PLAY, STOP, PLAY. START på: samma sak.
6. Håll fingret stilla på timelinen, även inzoomat och efter sista klippet:
   markören står kvar (den spolade bakåt till och med steg 41).
7. Vrid markören förbi sista klippet: vyn växer i stora steg, inte varje gång.
   Inzoomat: markören rör sig över skärmen, vyn bläddrar vid kanten.

## Steg 43 (EDIT är en sida; A byter inte sida längre)

1. Går alla knappar på översta raden att träffa? Syns S som tänd när den är på?
2. Tryck IN, OUT, S: tiden visas mitt i timelinen. Dubbeltryck: tidsrutan.
3. < och > stannar vid markers, och vid S när den är på.
4. ALL på, IN/OUT över flera spår, CUT: hålet blir på alla spår. A: allt tillbaka.
5. ALL på, COPY, flytta markören, välj ett annat spår, PASTE: allt hamnar på sina egna spår.
6. ALL på, SPLIT mitt i låten: alla spår delas. A: en ångring räcker.
7. ALL av: bara det valda spåret, som förut.
8. A i klippvyn ångrar, B går tillbaka.
9. Markören nere till höger och taktsiffrorna går att läsa på avstånd.

## Steg 44 (ersätter knapplayouten i 43; A byter sida igen)

1. A byter mellan inspelning och redigering. Går knapparna lätt att träffa?
2. LOOP, PUNCH och båda: bara IN/OUT-strecken byter färg.
3. Markers och S: bara flaggor i toppen. S på en marker: flaggan under.
4. REPEAT på ett klipp: vartannat varv mörkare. Ratten nere till höger stannar vid varje varv.
5. Klippvyn: REPEAT över nästa klipp och tillbaka igen: det kommer tillbaka.
6. REPEAT över nästa klipp, B: det täckta är borta. UNDO: tillbaka.
7. B ut ur klippvyn: klippet lyser cyan i 3 sekunder.
8. Markören står still under ett vilande finger.

## Steg 45

1. CUT, CUT, UNDO, UNDO, REDO, REDO: som efter andra CUT.
2. Spela in på två spår, stopp, UNDO: båda borta ur timelinen. REDO: tillbaka, och de låter.
3. UNDO på en inspelning med LOOP och PUNCH.
4. UNDO, sedan en ny redigering: REDO säger NOTHING.
5. UNDO och REDO i klippvyn efter en vridning.

## Steg 46

1. RIPL på, ALL av, CUT mitt i ett spår: resten av spåret flyttas bakåt, andra spår står kvar.
2. RIPL och ALL på, CUT: allt, även markers och S, flyttas bakåt. Låter skarven rätt på alla spår?
3. RIPL och ALL på, PASTE mitt i låten: allt efter flyttas framåt. UNDO, REDO.
4. LOOP och PUNCH på: cyan streck, rött band i toppen.
5. Klippvyn: tryck på ett annat klipp: det blir cyan. < och > likaså.
6. Klippvyn: REPEAT: vartannat varv mörkt, som på tidslinjen.

## Steg 47

1. ALL av, IN/OUT över några klipp, klipplistan, File, Bounce: ett klipp, låter det likadant?
2. ALL på, tomt spår valt: alla spår på ett. Jämför med UNDO och REDO.
3. Lyssna i skarvarna: inga klick.
4. Stereofilen på ett monospår: hörs båda sidorna?
5. Hur lång tid tar en minut musik med åtta spår?
6. Tryck PLAY under tiden: "Stopped", inget är ändrat.
7. Klippvyn, SNAP på Bar, ett klipp på en takt utan REPEAT: START och END tar halva steg.
8. START åt vänster vid inspelningens början: "NO MORE".
9. ZOOM på ett långt klipp (32 takter): många steg, ända ner till en sextondel.

## Steg 48

1. Listan (EDIT två gånger): en rad per fil, riktiga filnamn, inga klipprader.
   Högra kolumnen: `2 CLIPS` eller UNUSED (grå).
2. Remove eller Delete på en fil som spelar: "In use", inget försvinner.
3. Spela in något, UNDO (inspelningen blir avstängd, UNUSED), sedan File → Clean:
   frågan räknar filerna; Ja tar bort dem från kortet.
4. Ett repeat-klipp, IN mitt i ett varv, COPY och PASTE: ett klipp, inga extra streck.
   Samma med CUT och SPLIT mitt i ett varv. Låter det likadant?
5. Klippvyn på ett repeat-klipp: START går efter SNAP och varven ligger kvar.
6. Bounce: filen heter till exempel `01-1-BNC1.wav` på kortet.

## Steg 49

1. Markören på takt 9, listan, spårets rad, File → Add, välj en wav: klippet ligger
   från takt 9, lika långt som filen, och spelar.
2. UNDO: klippet är borta (filen ligger kvar i listan som UNUSED).

## Steg 50

1. EQ, EQ igen (helskärm), EQ en tredje gång: tillbaka till EQ, ingen DJ-vy.
2. TRACK: TRACK-knappen bläddrar Normal, Sidechain, Synth som förut; B och A gör som förut.
3. Gate-ratten på TRACK: fina steg som förut. Inserts och synth fungerar.
4. Scener: spara och ladda en scen.
5. Ladda ett gammalt projekt: inga fel (DJ-värdena i filen ignoreras).

## Steg 51

1. Remove eller Delete på en fil som spelar: en ruta "Used by N clips". Ja och Nej
   stänger den bara, inget försvinner. Välj en annan rad: inget ord ligger kvar på File.
2. Clean när allt används: rutan "No unused files".
3. Repeat-klipp i klippvyn: dra END åt vänster och sedan REPEAT: varje varv är
   START–END, och första varvet blir inte långt igen. START åt höger: varven kortas lika mycket.
4. ZOOM (nere till höger): samma vridriktning som zoomen på tidslinjen (ratt 0),
   ända ut till 256 takter och in till en sextondel. Värdet visar bredden.
   Går ratt 3 (hoppa mellan punkter) på tidslinjen åt rätt håll?
5. Klippet under markören på det valda spåret lyser. Flytta markören eller byt
   spår: ljuset följer med.
6. REPEAT: snabb vridning tar flera varv åt gången.
7. Bounce på repeat-klippet igen, och på ett vanligt klipp: vad står det på
   File-knappen om det misslyckas (No file, Read err, Card err ...)?
8. LOOP på, spela in: tryck LOOP under inspelningen. Loopen slutar, inspelningen
   går vidare rakt fram. PUNCH och de andra knapparna är låsta som förut.

## Steg 52

1. Delete på en fil som spelar: frågan "Del file+N clips?". Nej: inget händer, ett
   tryck räcker. Ja: filen och alla klipp av den försvinner från låten och kortet.
2. Remove på en fil som spelar: "Remove file+N clips?". Ja tar bort dem ur projektet
   (filen ligger kvar på kortet), och UNDO tar tillbaka dem.
3. Clean när allt används: rutan "No unused files" stängs med ett tryck.
4. Bounce sel på ett repeat-klipp och på ett vanligt klipp: blir det en ny fil? Vid
   fel kommer en ruta "Bounce: ..." och File-knappen står kvar.
5. File → Add med en wav-fil (till exempel en BNC-fil som Bounce gjort): klippet läggs vid markören.
6. Klippvyn, sida 2: MOVE, SOUND och ZOOM. Ratten nere till vänster gör ingenting.

## Steg 53

1. TRACK-sidan: TRACK-knappen fungerar som stock, och ingen Synth-sida syns. A bläddrar
   Normal, Inserts och tredje sidan (OUT3) som förut. INSRT slås av och på.
2. B på TRACK öppnar stockens Sidechain-meny med stockens innehåll.
3. Ett gammalt projekt med syntspår laddas utan krasch, och spåret spelar sin ingång.
4. FX duck med Src = MIDI Ch: noter på den kanalen duckar fortfarande.
5. MIDI-learn på insert-rattarna fungerar, och MIDI-mappningar till stock går som förut.
6. Klippvyn: REPEAT går ett varv per steg även vid snabb vridning.

## Steg 54

1. B på ett klipp: alla rattar syns samtidigt med stockens rattbild och en ram runt
   vänster grupp. A flyttar ramen till MOVE och SOUND, och rattarna gör det som står
   under ramen.
2. Ingen knapprad i klippvyn. Ett tryck på ett annat klipp byter klipp, och B går tillbaka.
3. Vrid START eller SOUND och släpp: efter en knapp halv sekund spelas klippets början
   i 1,5 s, sedan stannar det och markören står vid klippets början. Vrid medan det
   spelar: det stannar.
4. SOUND: den gula linjen visar var filen börjar och följer med när du vrider.
5. Bounce på ett klipp på 3 s: hur lång tid tar det nu?

## Steg 55

1. B på ett klipp: rattarna är samma som på TRACK-sidan, i samma storlek och med
   stockens typsnitt under. Ramen sitter runt vänster grupp, och A flyttar den.
2. Vrid en ratt: texten visar värdet (tid, X2, längd) i ungefär 1 s och sedan namnet igen.
   Ringen följer med.
3. Tryck på en ratt på skärmen: ramen flyttar sig till dess grupp. Dra på ratten, så vrids den
   ett steg per rörelse.
4. B tillbaka till tidslinjen: rattarna är borta, och knapparna och IN/OUT fungerar som förut.
5. A till höger grupp: övre vänstra vredet flyttar klippet (MOVE) och övre högra vredet SOUND.
6. SOUND på en tagning som använder hela filen står still och säger END. Det finns inget mer ljud.
7. Snap: vrid START åt höger nära END så att steget halveras, och sedan tillbaka. Den ska landa på
   samma ställen som på vägen dit. Gör samma sak med END.
8. Bounce med ALL på: ingen krasch. Delarna är på 40 ms igen.
9. Lyssning: hörs något? Om inte, vrid START, vänta och tryck PLAY själv. Hörs klippet då?

## Steg 56

0. Klippvyn: rattarna är lika stora som på TRACK, med namnet ovanför och värdet under hela
   tiden. Ramen sluter tätt om gruppen. Tryck på en ratt för att flytta ramen, och dra för att vrida.
1. LOOP och PUNCH på, spela inne i loopen och tryck REC mitt i ett varv. Inspelningen ska vänta
   tills loopen börjar om, spela in exakt ett varv och sedan inte spela in mer.
2. Tryck REC medan den spelar före PUNCH IN. Inspelningen ska starta vid PUNCH IN och bara ta ett varv.
3. REC av och på igen: nästa hela varv spelas in.
4. Efter varvet slutar inspelningen som när man trycker REC, och skärmen visar att den inte spelar in.
   Uppspelningen fortsätter. Lampan på knappen får gärna slockna, men det är inget krav.
5. Vrid START eller SOUND i klippvyn: inget spelas upp av sig självt.
6. SOUND: remsan i klippets nederkant visar filen (grå) och den del som spelas (gul).
   När du vrider glider den gula delen längs filen.

## Steg 57

1. B-sidan: markera en rad och välj File → Reverse. Knappen visar procent, och en ny fil
   `…-REV1.wav` dyker upp. Klippen på tidslinjen låter baklänges på samma plats.
2. UNDO: originalet är tillbaka.
3. Reverse på ett loopat klipp och på ett klipp som bara använder en del av filen: rätt del
   spelas baklänges.
4. Klippvyn: ramen och texten ska se ut som på TRACK-sidan (stockens ram i färg 4, 2 px, och
   stockens 8 px typsnitt).
5. Loop + punch: tryck REC mitt i ett varv. REC slocknar direkt på skärmen och uppspelningen
   fortsätter. Vid loopstarten tänds REC, ett varv spelas in, sedan släcks REC. Trycker du
   REC igen medan den väntar, blir det ingen inspelning.

## Steg 58: klippvyn i tre grupper

A (eller en tryckning på en ratt) flyttar ramen: grupp 1 → 2 → 3 → 1.
1. Grupp 1: START, END, REPEAT, ZOOM som förut.
2. Grupp 2: MOVE är två pilar. Pilen åt det håll du vrider lyser en kort stund. SNAP-ratten
   ställer stockens SNAP (steg 60: OFF, 1/16, 1/8, 1/4, BAR): höger grövre, vänster finare. Låg SNAP
   plus MOVE ger fina steg. SOUND som förut.
3. Grupp 3: REV och SOLO är knappar. Vrid höger för på och vänster för av, eller tryck en gång
   (när ramen redan står där) för att växla.
   - REV: bara det här klippet spelas baklänges. Första gången skapas `…-REV1.wav`, och
     knappen visar procent under tiden. Sedan växlar REV direkt mellan filerna. UNDO fungerar.
   - SOLO: spårets eget solo (steg 60, se nedan).

## Steg 59: FADE IN / FADE OUT (FADE.md)

Klippvyn, grupp 3: FADE IN (övre högra) och FADE OUT (nedre högra).
1. Vrid FADE IN åt höger. Värdet går i SNAP-steg och en linje ritas från klippets början.
   Spela: klippet tonar in. Samma med FADE OUT i slutet.
2. Kort SNAP (1/16 eller OFF) ger korta fades. Lyssna efter klick vid klippets början och slut.
3. Ett loopat klipp (REPEAT) med lång fade in över flera varv: en jämn kurva, utan hopp vid
   varvskarvarna.
4. UNDO och REDO efter en vridning. SPLIT mitt i: fade in stannar på första delen, fade out på
   den andra.
5. Spara projektet, ladda om det: fadesen finns kvar.
6. Klipp utan fade låter som förut. Titta på CPU-mätaren med fades på flera spår.


## Steg 60: SNAP vänd, REV av, SOLO som stock, stockknappar, COPY/PASTE med fades

1. SNAP-ratten i klippvyn: längst till vänster OFF, sedan 1/16, 1/8, 1/4, BAR till höger.
   SNAP-knappen på EDIT: BAR → OFF → 1/16 → 1/8 → 1/4 → BAR. Ett nytt projekt börjar på BAR.
2. REV på ett klipp: filen görs (procent på knappen), klippet spelar baklänges och knappen lyser.
   REV igen (tryck, eller vrid vänster): tillbaka till originalfilen, knappen släcks.
3. SOLO: samma som mixerns SOLO på spåret. Lyser när spåret är sololagt, även om det sololagts
   på mixern. Solot ligger kvar när klippvyn stängs; tryck igen för att släppa det.
4. REV och SOLO ser ut som stockens knappar (som på FX-sidan och EDIT).
5. COPY av ett helt klipp med fades, PASTE: kopian har samma fades. COPY av bara mitten: inga
   fades. CUT + PASTE flyttar klippet med fades.

## Steg 61: FX-knappen går genom Duck-sidorna

1. Tryck FX upprepade gånger: FX1 → FX1 Duck → FX2 → FX2 Duck → XY → FX1.
2. Från en annan sida (till exempel MIXER): FX går till senaste FX-sidan, som i stock.
3. A på FX1 och FX2 byter bara rattgrupp (ramen), som i stock. Ingen Duck-sida öppnas.
4. Ändra något på Duck-sidan, gå vidare med FX och tillbaka: värdet är kvar.

## Steg 62: Duck-sidorna efter XY

1. Tryck FX upprepade gånger: FX1 → FX2 → XY → FX1 Duck → FX2 Duck → FX1.
2. Duck-sidan visar rätt FX (FX1 Duck: fx1-raderna, FX2 Duck: fx2-raderna).
3. Resten som steg 61 (A stock, från andra sidor till senaste FX-sidan).

## Steg 63: Granulr-bufferten fylls bara i Granulr och Reverse

1. FX1 på Warp, Tape eller Ducked: CPU-mätaren något lägre än förut (ingen påfyllning).
2. Byt till Granulr medan ljud skickas till FX1: kornen kommer in efter en kort stund (tom
   buffert från start), utan gammalt ljud eller knaster. Samma med Reverse.
3. En scen som byter FX1 till Granulr: samma korta start, resten av scenen byts direkt.
4. Plain Delay, Stasis, Flux och Spiral som förut.

## Steg 64: klippvyn i två grupper, knappfält, spårpluppar, ny bakgrund

1. A i klippvyn växlar bara mellan två grupper: START REPEAT END ZOOM, och MOVE SOUND FADE IN
   FADE OUT. FADE IN är övre högra och FADE OUT nedre högra i grupp 2.
2. Tredje fältet har bara knappar: `<` `>` (förra/nästa klipp på spåret; markören följer med),
   REV och SOLO, och SNAP längst ner (stegar som på EDIT). Inga rattar där och ingen A-ram.
3. Spårpluppar till vänster syns även i klippvyn: valt spår vitt (röd kärna om armat).
   Byt spår (även via MIDI): klippvyn tar klippet på samma ställe på det nya spåret, eller
   visar NO CLIP.
4. Bakgrunden bakom rattarna är samma mörkgrå som på stocksidorna, inte helt svart.
5. B-sidans lista: klippet som hörs nu är cyan, samma färg som det markerade klippet på
   tidslinjen (tidigare grön).
6. Fades och armat spår: arma ett spår med ett klipp som har fade in. Medhörningen av ingången
   och inspelningen ska inte tonas (fadesen skalar bara uppspelningen av klippfilerna).

## Steg 65: Bounce med fades

1. Ett klipp med FADE IN och FADE OUT, Bounce över hela: den nya filen tonar in och ut som
   klippet gjorde, och den nya tagningen har inga egna fades (OFF på rattarna).
2. IN och OUT mitt i fadesen, Bounce: ljudet börjar och slutar på den nivå det hade där.
3. Ett loopat klipp med lång fade över flera varv, Bounce: samma jämna kurva som vid uppspelning.
4. UNDO efter Bounce: originalklippet med sina fades tillbaka.

## Steg 66: rättningar efter test av steg 64

1. Klippvyns tredje fält: `<` `>` REV SOLO SNAP syns och fyller fältet (förut målade klippvyns
   bakgrund över dem).
2. Dra på rattarna i klippvyn med fingret: uppåt och nedåt ger steg åt båda hållen (förut bara
   åt vänster).
3. FADE OUT: vrid höger så flyttas fadens början åt höger (kortare fade), vänster gör den längre.
4. Från en Duck-sida till en annan sida (till exempel MIXER) och tryck FX: tillbaka till samma
   Duck-sida.
5. Tidslinjen: klipp med fades visar linjen även där, inom klippets ruta. Titta särskilt med
   tolv spår (låga rader).

## Steg 67: alla räknare visar takt:slag:sextondel

1. EDIT: räknaren uppe till höger och PLAY FROM, IN, OUT visar alltid tre siffror, till
   exempel 2:1:1, 2:1:2 … 2:4:4, 3:1:1. Ingen avrundning till närmaste slag.
2. Den gula räknaren nere till höger på tidslinjen är borta, och taktnumren på linjalen går
   ända ut till höger.
3. Klippvyn: START, END och SOUND visar också tre siffror.

## Steg 68: Duck-sidorna säger vilken FX

1. FX1 Duck: första raden heter "FX1 Duck Src:". FX2 Duck: "FX2 Duck Src:". Raden får plats
   och värdet syns bredvid.

## Steg 69: tunnare fadelinje, FADE OUT-ratten speglad, acceleration med touch

1. Fadelinjen är 1 pixel tunn, i klippvyn och på tidslinjen.
2. FADE OUT: utan fade står ratten på skärmen längst till höger (OFF). Vrid den fysiska ratten
   åt vänster: faden blir längre och ratten på skärmen vrids också åt vänster.
3. Dra snabbt på START, END, MOVE eller FADE IN på skärmen: stora steg (upp till 8 SNAP-steg per
   rörelse). Långsamt: ett steg i taget. ZOOM, REPEAT, SOUND och FADE OUT stegar alltid ett i taget.

## Steg 70: Bounce får plats, spårplupparna visar solo och mute

1. B-sidan, File: menyraden heter "Bounce" och får plats i knappen. Den gör samma sak som förut.
2. EDIT (och klippvyn): sololägg ett spår på mixern. Pluppen blir turkos.
3. Mute ett spår: pluppen blir ihålig (bara en kant). Valt spår: den vita rutan med svart kärna.
4. Solo och mute på samma spår: ihålig turkos. Armat: röd, även om spåret är sololagt.
5. Ändra solo eller mute via MIDI: plupparna följer med direkt.

## Steg 71: mappade CC skickas tillbaka när de ändras (nanoKONTROL2-lampor)

Förberedelse: nanoKONTROL2 på USB-A. I Korg Kontrol Editor: LED Mode = External. Mappa
(stockens MIDI-karta) Mute- och Rec-knapparna till spårens Mute och Arm. MIDI Settings: Map CC
Sync = USB.
1. Tryck Mute på kontrollern: spåret mutas och Mute-lampan tänds. Tryck igen: släcks.
2. Muta spåret på lådan (mixern): lampan på kontrollern tänds ändå.
3. Arma ett spår på lådan eller med Rec-knappen: Rec-lampan följer.
4. Byt scen eller ladda projekt: alla lampor visar rätt läge.
5. Map CC Sync = Off: inga lampor ändras från lådan.
6. Dra en fader på kontrollern: inget konstigt (värdet skickas tillbaka, nanoKONTROL2 bryr sig
   inte). Titta på CPU-mätaren medan du drar.

## Steg 72: CC Echo (av som standard)

1. MIDI Settings: raden "CC Echo" efter Map CC Sync, Off från början (även i gamla inställningar).
2. Off: lamporna på nanoKONTROL2 ändras inte när du mutar på lådan (bara vid laddning/scenbyte).
3. On: som steg 71 (lamporna följer mute och arm direkt).
4. Starta om: värdet sparas.

## Steg 73: MIDI Controls på egen sida, grupper, Learn-knapp

1. TOOLS → MIDI Settings: längst ned en rad "MIDI Controls" (de elva raderna är borta härifrån).
   Tryck på raden (eller B med den vald): sidan MIDI Controls öppnas. B där: tillbaka.
2. Sidan: Ctrl Ch, sedan -- TRANSPORT -- (Play, Stop, Rec, Rewind, Forward, Loop),
   -- TRACK -- (Track -, Track +), -- MOVE -- (Marker -, Marker +, Set Marker).
   Rubrikraderna går inte att ändra.
3. Tryck på en knapp på kontrollern utan Learn: ingenting lärs in.
4. Välj en rad, tryck Learn (nere till höger): bandet "LEARN: PRESS A CONTROL". Tryck på
   kontrollern: raden får meddelandet, bandet "LEARNT". Nästa tryck lär inte in.
5. Gamla inlärningar finns kvar och fungerar när sidan lämnats.

## Steg 74: 25 nya MIDI Controls (utom tap tempo)

1. MIDI Controls-sidan: grupperna TRANSPORT (+ Punch, Metronome), TRACK (+ Mute/Solo/Arm Sel),
   EDIT (Undo, Redo, Split, Copy, Paste), MOVE (+ To Start, To IN/OUT, Set IN/OUT, Zoom −/+),
   SCENES (Scene −/+, Save Scene), PAGES (MAIN, TRACK, FX, EDIT, Clip View).
2. Lär in några med Learn och prova: varje rad gör som motsvarande knapp på lådan.
3. Mute/Solo/Arm Sel påverkar valt spår (pluppen ändras). Metronome stegar Off/Rec/Play.
4. Scene −/+ hoppar mellan sparade scener; inga sparade: "SCENE n IS EMPTY".
5. Save Scene sparar i nästa lediga plats ("SCENE n SAVED").
6. MAIN/TRACK/FX/EDIT som frontknapparna; Clip View öppnar/stänger klippvyn på EDIT.
7. Starta om: inlärningarna finns kvar.

## Steg 75: mono-ingång i båda öronen

1. Ett spår med en enda ingång (till exempel 2R) och en stereotagning på spåret, medhörning på.
   Stoppat: ingången hörs i båda öronen (som förut).
2. Play: ingången hörs fortfarande i båda öronen, med samma nivå. Förut bara på ena sidan.
3. Samma sak under inspelning, med PUNCH och med en monotagning på spåret.
4. Stereoingång: vänster och höger är fortfarande skilda.

## Steg 76: extern insert på Out 2

Kablar: Out 2 till effektens ingång, effektens utgång till In 6. Börja med låg volym.
1. Huvudkanalens inställningar: under OUT2 Mode (Stereo) finns OUT2 Insert (Off) och OUT2 Return (In6).
   Allt låter som förut.
2. OUT2 Ins Pos = Track, OUT2 Insert = ett spår som spelar: spåret hörs genom effekten, i stereo. Övriga spår är oförändrade.
   Inget klick när du slår på, av eller byter spår.
3. Mixerns OUT2-sends är grå och hörs inte på Out 2. OUT2:s volym ändrar nivån in i effekten.
4. Dra ur returen: spåret blir tyst. OUT2 Insert = Off: spåret låter som vanligt.
5. OUT2 Mode = Mono: raderna OUT3 Insert och OUT3 Return dyker upp direkt. Vänster ut = OUT2, höger = OUT3.
   OUT2 Return = In6L, OUT3 Return = In6R, två olika spår: varje spår har sin egen effekt.
6. Ett stereospår på en mono-insert: summan går ut, returen hörs mitt i bilden.
7. Spara, byt projekt och ladda igen: inställningarna finns kvar. Ett gammalt projekt har Off.
8. Latens: kabel direkt från Out 2 till In 6, spela ett klick på två spår, ett med insert. Spela in och mät avståndet.
9. Titta på CPU-mätaren med inserten av och på.

## Steg 77: inserten på spårets ingång, inspelad

Samma kablar som steg 76. OUT2 Mode = Stereo, Rec Source = Pre Fader.
1. Under OUT2 Insert finns OUT2 Ins Pos (Input som förval) och OUT2 Return, nu även med In6 L+R.
2. Ett spår med Source In1L, OUT2 Insert = spåret, Return = In6. Armera: effekten hörs i stereo.
3. Spela in och spela upp: tagningen är i stereo med effekten, och effekten hörs en gång, inte dubbelt.
   Ta flera tagningar i rad utan att röra inserten.
4. PUNCH in och ut mitt i: det gamla låter som förut, det nya har effekten. Inget hopp i tid mellan dem utöver insertens latens.
5. Return = In6L, sedan In6 L+R: tagningarna blir mono. Byt Return mellan In6 och In6L medan spåret är armat och spela in direkt efteråt:
   rätt längd, tonhöjd och kanalantal.
6. Under inspelning: OUT2 Insert, Ins Pos, Return och OUT2 Mode går inte att vrida.
7. Ins Pos = Track: tagningen är torr, effekten hörs på hela spåret.
8. Rec Source = Post Fader, monospår utan insert, pan åt höger: tagningen har ljud. Förut blev den tyst eller svag.
9. Öppna en stereotagning från punkt 3 på datorn: två kanaler, rätt längd.
10. Klockan i Mono: Clk Out R ger pulser på höger utgång (förut på vänster), Clk Out L på vänster. Med
    Clk Out R på och OUT2 Insert på fungerar båda. Clk Out L på: OUT2-inserten stängs av och spåret hörs som vanligt.

## Steg 78: Bounce på kortets egen tråd, Play och Rec över MIDI
1. B-sidan på EDIT, File, Bounce på ett spår med ljud: räknar upp till klart, ingen omstart. Filen hörs rätt.
2. Samma med ALL på och ett tomt spår valt: blandar de andra spåren.
3. Ett mutat spår valt: "Track is muted". Inget ljud mellan IN och OUT: "Nothing to bounce".
4. Avbryt mitt i (tryck Bounce igen): "Stopped", och lådan fortsätter som vanligt.
5. REV i klippvyn och File > Reverse: den vända filen skapas utan omstart.
6. MIDI Controls: Play på kontrollern startar uppspelningen. Stop stoppar.
7. Rec när den står still: beredskap med ett tryck, Play startar inspelningen. Rec under uppspelning: inspelning med ett tryck.
8. Efter en tagning: Stop, sedan Play från kontrollern. Den ska bara spela, inte spela in.
9. PROJ, B: raderna Loop, Markers, Snap och Sort är borta. Värdena finns kvar i projektet efter spara och ladda.

## Steg 79: S-knapparna väljer spår, lampor för Play, Rec och Cycle
Först: MIDI Settings, CC Echo = On, Map CC Sync = USB. nanoKONTROL2 i LED Mode External.
1. MIDI Controls, raden Select 1-12, Learn, tryck S på kanal 1: raden visar CC 32.
2. Lämna sidan. S 1–8 väljer spår 1–8. Den valda lyser, de andra är släckta.
3. Byt spår på lådan och med Track -/+: S-lampan följer med.
4. Cycle inlärd på Loop: lyser när LOOP är på, även när den slås på från EDIT.
5. Play lyser under uppspelning. Rec lyser under inspelning. Släcks vid Stop.
6. Dra ur och sätt i USB: lamporna stämmer efter någon sekund.
7. CC Echo = Off: lamporna uppdateras inte längre.
8. Inlärningarna och Select 1-12 finns kvar efter omstart.

## Steg 80: takträknaren, spårplupparna, Duck-rubrikerna
1. Räknaren i transportraden: takt:slag:sextondel, stillastående och under uppspelning. Sidan känns inte trögare.
2. Nedräkning före takt 1 (om den används): som i originalet.
3. Spårplupparna på EDIT: ingen vit ring. Valt spår är större i sin egen färg (armad röd, solo turkos, annars vit).
4. A på FX1 och FX2: överst står FX1 DUCK respektive FX2 DUCK, utan rester när man byter mellan dem eller lämnar sidan.

## Steg 81: klippvyn, dragning och START/END
1. Dra sakta på START, END, MOVE och ZOOM: ett steg i taget (12 pixlar). Dra fort på START och END: flera steg åt gången.
2. Ett helt, oklippt klipp: START-ratten står längst till vänster, END längst till höger.
3. Korta klippet i båda ändar: START vrids åt höger, END åt vänster. Värdena visas fortfarande i takt och slag.

## Steg 82: dubbeltryck på rattarna, SLIP
1. Mixern, TRACK, EQ, FX, OUT-sidorna: dubbeltryck på en ratt på skärmen ger originalvärdet (Level, Gain och Pan 0, Drive 35 %, Mix 100 % och så vidare). Ljudet följer med.
2. Ett tryck: som förut. Två långsamma tryck, eller ett tryck och ett drag: inget återställs.
3. BPM ändras inte av dubbeltryck. Mute, Solo och Arm fungerar som förut, även vid snabba tryck.
4. Klippvyn: dubbeltryck på REPEAT ger X1, FADE IN och FADE OUT ger OFF, ZOOM visar hela klippet. START, END och MOVE gör inget. UNDO tar tillbaka.
5. SLIP (hette SOUND): det gula strecket på ratten visar var ljudet spelades in. Vridningen stannar där, och dubbeltryck går dit. Inget streck om originalinspelningen är borttagen.
6. Klippvyn: dra flera gånger i rad åt samma håll på samma ratt. Den ska aldrig ta slut och sluta svara.

## Steg 83: Select 1-12, en egen knapp per spår
1. MIDI Controls, raden Select 1-12, Learn. Bandet frågar efter spår 1. Tryck S 1–8 i tur och ordning, sedan Learn: LEARNT: 8 TRACKS.
2. Lämna sidan: varje S väljer sitt spår och lyser.
3. Samma med knappar vars CC inte ligger i följd.
4. Finns kvar efter omstart.

## Steg 84: lampor på knappar som hålls in
1. Rewind, Forward, Stop, Marker < > Set och Track < >: lyser medan de hålls in, släcks när de släpps (om knappen har en lampa).

## Steg 85: extern insert och FX-ducking körs på lådan, INS på de grå rutorna
1. Extern insert: steg 76 och 77 från början. OUT2-sends på spåren ska inte behöva dras upp.
2. Mixerns OUT2-flik och TRACK: de grå rutorna visar INS, spåret med inserten i färg. Med Clk Out på: CLK.
3. FX1 Duck och FX2 Duck: välj ett spår som Src. Effekten ska sjunka när spåret spelar. Off: som förut.
4. Ett gammalt projekt där en Duck Src är vald låter annorlunda nu, eftersom duckingen faktiskt körs.

## Steg 86: insertens och FX-duckingens minne tas vid start
Steg 85 på lådan: INS syns bra, men inserten kördes fortfarande inte. Gör om punkt 1 och 3 i steg 85.

## Steg 87: insertens retur är insertens
1. OUT2 Insert på ett spår, Return = In6. TRACK B, ingångsväljaren: 6L och 6R visar INS och går inte att trycka på. Övriga som vanligt.
2. Return = In6L: bara 6L visar INS, 6R går att välja.
3. Ett spår som redan hade In6 som Source: tyst medan inserten är på (ingen dubbel effekt). Insert Off: hörs igen, Source är kvar.
4. Clk Out tar utgången (Stereo): inserten är av, INS försvinner.

## Steg 88: FX2 Duck Src och FX1 Duck Release sparas
1. FX2 Duck: Src = ett spår, ändra sedan Depth och Thresh: Src står kvar.
2. FX1 Duck: ändra Release, byt sida och tillbaka: värdet står kvar.
3. Spara, ladda ett annat projekt och tillbaka: FX2 Src och FX1 Release har sina värden, duckingen fungerar direkt.
4. En scen med FX2 Duck Src: återkalla, raden visar rätt.

## Steg 89: Rec Source Post Bypass
Ett monospår med EQ (tydlig, t.ex. mycket bas), insert (Drive) och kompressor. Rec Source = Post Bypass.
1. Spela in en tagning med fadern på -6 dB och pan åt höger.
2. Spela upp med fadern på 0 dB och pan i mitten: låter som när du spelade in, utan dubbel EQ eller Drive. Tagningen är mono och i mitten.
3. Vrid EQ och Drive under uppspelning: tagningen ändras inte. Ingången (armat spår) går fortfarande genom dem.
4. Fadern, pan och FX1/FX2-sends påverkar tagningen. Mätaren visar den.
5. FX1 Duck med Src = spåret: duckar på tagningen.
6. Rec Source = Post Fader: tagningen får EQ och Drive en gång till. Pre Fader: tagningen är torr och får effekterna.
7. Spara, ladda om: Rec Source står kvar på Post Bypass.
8. Stereospår med balans: stereotagningen har inte balansen.
9. Extern insert (Ins Pos Track) på spåret: kommer med i tagningen, går inte igen vid uppspelning.

## Steg 90: Post Bypass med en röst
Steg 89 kopplade bara om spelarens väg med två röster (övertoning). Med en röst gick tagningen genom EQ och insert igen.
Samma test som steg 89, punkt 2–4: en vanlig tagning (inte bara vid klippgränser) spelas förbi EQ, insert, gate och komp.

## Steg 91: blocken i DTCM (krasch vid byte av ingångar)
1. Två live-input-spår: välj ingångar, slå kanaler av och på, växla mellan input-valet och MIXER en lång stund. Ingen krasch, inga digitala pip.
2. FX Duck med Src = ett spår duckar fortfarande.
3. Extern insert (OUT2 Insert på ett spår): ljudet går ut och kommer tillbaka som förut.
4. Rec Source Post Bypass: tagningen spelas utan EQ/insert en gång till (steg 90-testet).

## Steg 92: armat spår i Post Bypass, duck och Stasis med klocka
1. Post Bypass, armat spår med en tagning: under uppspelning hörs bara ingången, inte tagningen samtidigt (som i Post Fader).
2. Samma spår avarmat: tagningen hörs, utan ingången.
3. FX1/FX2 Duck med Src = klocka (t.ex. 1/4): duckar i takt medan transporten spelar.
4. FX1 Stasis med Time satt: tar nya ögonblicksbilder i takt medan transporten spelar.

## Steg 93: sparning vid Stop efter punch-tagning
1. Loop + Punch, spela in ett varv på ett spår: mindre eller inget pip direkt efter tagningen.
2. Tryck Stop, ladda om projektet: tagningen finns och slutar vid Punch Out.
3. Vanlig inspelning (Punch av) med Stop: tagningen sparas som förut.

## Steg 94: FX2 Duck-proxyn
1. Gamla projektet, 8 stereospår, FX1/FX2 Duck Src på spår 1 och 3: starta uppspelningen flera gånger. Pip kan komma (SD-kortet), men ingen krasch.
2. FX2 Duck duckar fortfarande reverben när spåret spelar.

## Steg 95: masterinspelningen till spåret
1. Välj ett tomt spår, arma mastern, sola något, spela in några takter (gärna från mitten av låten) och tryck Stop.
2. EDIT → B på det spåret: masterinspelningen finns i tagningslistan, inaktiv. Välj den: den spelar i takt med originalet, på rätt plats.
3. Byt spår mitt i en masterinspelning: den hamnar ändå på spåret som var valt när inspelningen startade.
4. Loop + Punch med mastern armad: efter varvet ligger den i listan; Stop sparar.

## Steg 96: masterpluppen
1. EDIT: längst ner till vänster, under spår 8 bredvid 1:an, en ljusgrå plupp.
2. Arma mastern i mixern: pluppen blir röd. Muta mastern: den blir ihålig.

## Steg 97: SLIP tänkt om
1. Öppna ett klipp (B): SLIP står i mitten och visar 0.
2. Dra START och END inåt, och MOVE: SLIP står kvar på 0.
3. Vrid SLIP: värdet visas som +/- (t.ex. +1/16, -2 BEATS) och ratten går åt det hållet från mitten. Vrid tillbaka: den stannar vid 0 på vägen.
4. Dubbeltryck på SLIP: tillbaka till 0.
5. UNDO efter en SLIP: värdet kommer tillbaka. SPLIT och COPY/PASTE behåller SLIP.
6. Spara, ladda om projektet: SLIP är kvar.

## Steg 98: röda punch-linjer som blinkar
1. LOOP och PUNCH på: linjerna vid IN och OUT är röda, bandet överst turkost.
2. Arma ett spår, tryck Record före IN: linjerna blinkar tills IN nås, sedan lyser de fast.
3. Efter OUT (väntar på nästa varv): de blinkar igen.

## Steg 99: Record medan loopen spelar
1. Loop + Punch på, ett spår armat, Auto Disarm Off. Starta uppspelningen, tryck Record mitt i loopen: arm står kvar, inget tomt klipp, linjerna blinkar.
2. Nästa varv spelas in (ljud, inte tystnad), och efter Punch Out spelar loopen vidare utan inspelning.
3. Samma med Auto Disarm On: arm släcks vid Punch Out, inte när du trycker Record. Kolla att medhörningen av ingången stängs av då.

## Steg 100: väntar på nästa varv
1. Loop + Punch, spela, tryck Record mitt i loopen: inget tomt klipp, de röda linjerna blinkar till nästa varv.
2. Vid IN: linjerna lyser fast och den röda stapeln växer från IN.
3. Efter inspelningen: klippet syns som vanligt.

## Steg 101: Record mitt i loopen, Auto Disarm
1. Loop + Punch, Auto Disarm On, ett spår armat. Spela, tryck Record mitt i loopen: arm står kvar, linjerna blinkar.
2. Nästa varv spelas in; vid Punch Out släcks arm och loopen spelar vidare. Tagningen har ljud.
3. Spela över klippet efteråt: klippet hörs, inte ingången.

## Steg 102: REC mitt i loopen
1. Loop + Punch, Auto Disarm On, ett spår armat. Spela, tryck Record mitt i loopen: arm står kvar, inget klipp dyker upp, linjerna blinkar.
2. Nästa varv spelas in (ljud), vid Punch Out släcks arm och loopen spelar vidare.
3. Samma med Auto Disarm Off: arm står kvar efteråt, nästa varv spelar inte in igen.
4. Record före IN (från stopp eller före IN): som förut.

## Steg 103: ny tagning direkt, blinkning
1. Loop + Punch, tryck Record mitt i loopen: de röda linjerna blinkar tills nästa varv börjar.
2. Efter varvet med inspelning: den nya tagningen hörs från nästa takt (högst en takt med det gamla), inte ett helt varv senare.
3. Utan klipp innan: ingen hel loop med ingången efter inspelningen.

## Steg 119: CC Buttons (mappade Mute, Solo, Arm)

Förberedelse: nanoKONTROL2:s S-, M- och R-knappar på Momentary, 0–127, LED Mode External. MIDI Settings:
CC Echo = On, Map CC Sync = MIDI Out (TRS) eller USB.
1. Raden "CC Buttons" efter CC Echo, Value från början. Sätt Toggle.
2. Muta spår 1 från nanon, av på skärmen, tryck på nanon: mutas med ett tryck, lampan följer. Släppet gör inget.
3. Samma för Arm och Solo, och efter scenbyte.
4. Faders och rattar på nanon som förut. MIDI Learn på en Mute-knapp fungerar som förut.
5. Starta om: Toggle är kvar.

## Steg 131: FX1 och FX2 Duck i originalets vy

FX-knappen till FX1 Duck (efter XY).
1. Ser den ut som ett spårs duck? Kurvan, fyra rattar, "FX1 ON" eller "FX1 OFF" nere i mitten.
2. A: Sidechain Trigger Mode. A igen: kurvan.
3. Trigger Audio, Source = kicken, Threshold. Ekot duckar, pricken går längs kurvan i takt med det du hör.
4. Trigger Clock med alla Division. Trigger MIDI: bara vald not på vald kanal.
5. B: av och på. Triggern finns kvar när den slås på.
6. Samma på FX2 Duck. Byt fram och tillbaka: var sin inställning.
7. Tryck på ett spårs mätare med FX1 Duck framme: vyn ligger kvar på FX1. Ett spårs egen duck är som förut.
8. MIDI Learn på Depth och Release.
9. Spara, starta om, ladda. Ett äldre projekt med duck på FX låter som förut tills en tid vrids.
10. FX-knappen runt, och B på FX1 och FX2: listan med effekttyper.

## Steg 130: LFO-sidan

MAIN, tryck kort på A.
1. Sidan kommer upp när A släpps. A eller B går tillbaka till MAIN. Håll A 2 s på MAIN: scenen sparas som förut, och sidan öppnas inte.
2. LEARN, vrid Pan på ett spår (valfri sida): "LFO 1: TRACK .. PAN", den går igång. Pricken följer det du hör.
3. RATE, DEPTH, SHAPE, PHASE med rattarna och med fingret. Alla former, även Square och Random på 1/16: inga klick.
4. Vrid Pan medan LFO:n går: mitten flyttas, ratten på skärmen står stilla där du ställde den. ON av: tillbaka till rattens värde.
5. SYNC: samma ställe i vågen varje gång låten passerar. FREE: går av sig själv, även när låten står. RETRIG: Play börjar från toppen.
6. LEARN och en fader: volymen går bara nedåt från fadern. Inspelat spår är utan LFO.
7. EQ-frekvens och FX-send på LFO 2 och 3: inget raspande vid snabb RATE. CPU-stapeln med alla fyra.
8. LFO på en parameter som också har automation: svänger kring automationen. REC skriver handen.
9. LEARN tänd, de två vänstra rattarna: TRACK och TARGET.
10. Spara, starta om, ladda: allt kvar. Ett gammalt projekt med LFO Vol: den är LFO 1. Raderna på MAIN B är borta.
11. EDIT-knappen efteråt: vanliga tidslinjen med sina vanliga knappar.

## Steg 129: frågan mitt på skärmen, prickar ovanpå klippen

1. Save i DEFAULT: en ruta mitt på skärmen. Efter 4 sekunder, eller vid andra trycket, är den borta utan spår.
2. Tidslinjen med många klipp: spår med automation har ljusa prickar ovanpå klippen. Lagom?

## Steg 128: säkerhetskopia vid Save, fråga för DEFAULT

1. Spara ett projekt två gånger. I Disk Mode ligger project.bak och assets.bak bredvid .xml-filerna i projektets mapp.
2. Ladda DEFAULT, ändra något, Save: "REPLACE DEFAULT? SAVE AGAIN", inget sparat. Save igen inom 4 sekunder: sparat.
3. Spara en scen i DEFAULT: "SCENE KEPT. PRESS SAVE ON PROJ".
4. Ett stort projekt: tar Save längre tid än förut?
Återställa: ta bort de två .xml-filerna och döp om .bak-filerna till .xml.

## Steg 127: automationsvyns knappar som på tidslinjen

1. B på EDIT: IN, <CLP>, OUT, BAR, UNDO, < S M > och AUTO sitter där de sitter på tidslinjens sida 1, och gör samma sak.
2. Kurvans namn: varje tryck går till nästa kurva på spåret.
3. A: de fyra rattarna, COPY, PASTE, UNDO, CLEAR, LEARN, AUTO. IN och OUT på kurvsidan, A, COPY, tryck på tidslinjen, PASTE.
4. Tidslinjen: glesa grå prickar under spår med automation. För mycket ändå? Då tas de bort.

## Steg 126: automationen följer klippen

1. Ett spår med automation på volym och pan. CUT ett klipp och PASTE längre fram: kurvorna följer med och låter lika. UNDO, UNDO: som förut.
2. COPY och PASTE till ett annat spår: samma sak. Ratten för parametern finns eller läggs till där.
3. RIPL, och RIPL med ALL: allt efter flyttas med sina klipp.
4. MOVE i klippvyn, förbi en annan kurva och tillbaka: den andra står kvar.
5. Automationsvyn: IN, OUT, COPY, markören till ett annat ställe, PASTE. UNDO. Till en annan ratt: samma form.
6. Långt projekt med mycket automation: startar lådan som vanligt, och går CUT med ALL utan paus?

## Steg 125: automationens två sidor, B runt, klippvyns zoom

1. B, B, B på EDIT: automation, klipp, tidslinje. Utan klipp vid markören: automation, tidslinje.
2. Automationen: zoom, markör, spår och IN–OUT på rattarna. < > bläddrar bland spårets kurvor (Level, Pan och det som är inlärt), namnet på knappen följer med, även när spåret byts.
3. A, eller ett tryck på namnet: de fyra rattarna, LEARN och <TR TR>. A: tillbaka till kurvan.
4. REC på kurvsidan med en fader på kontrollern eller på TRACK: skrivs som förut.
5. Ett långt klipp: B till klippvyn har samma zoom och läge som tidslinjen. ZOOM går in på markören. START och END: vyn hoppar till kanten om den är utanför. Dubbeltryck på ZOOM: hela klippet.
6. < > i klippvyn: nästa klipp med samma zoom.

## Steg 124: IN och OUT går att ta bort

1. Markören på IN, tryck IN: markeringen försvinner ("NO RANGE"). Samma med OUT. PUNCH slås av.
2. Markören någon annanstans: IN och OUT sätts där, som förut. Två snabba tryck: rutan för tiden.
3. Set In och Set Out från kontrollern: samma sak.

## Steg 123: automationsvyn, andra varvet

1. A i vyn: rattarna är Zoom, Cursor, Track, Range. A igen: automationens rattar.
2. REC, låten stoppad: vrid Pan (röd prick), Play, Stop. Värdet är skrivet från där Play började.
3. DRAW: dra med fingret över kurvan. Linjen följer fingret, låten låter så. Drag i linjalen: markören. Ett enda tryck: inget.
4. UNDO: hela draget borta. Igen: tillbaka.
5. IN och OUT, CLEAR: bara mellan dem är borta, resten lika. Utan IN/OUT: hela ratten.
6. B två gånger snabbt, från sida 1 och från automationsvyn: klippvyn. B: tillbaka dit man var.
7. Sida 1 och 2: gul linje under spår med automation, grå i OFF.
8. Post Bypass och Freeze som förut.

## Steg 122: READ, REC, OFF och automationsvyn på B

1. EDIT sida 1: knappen säger READ. Ett tryck: REC (tänd). Ett till: READ. Två snabba: OFF. Ett tryck: READ.
2. OFF med automation på ett spår: fadern rör sig inte av sig själv. READ mitt i låten: den börjar röra sig igen.
3. Samma knapp från kontrollern (`Auto:`): samma lägen, texten visas på skärmen.
4. B på EDIT: automationsvyn. Linjen över tidslinjen stämmer med det du spelat in. B igen: tillbaka.
5. REC, Play, vrid Pan i vyn (ratten nere till vänster), Stop, Play: panoreringen hörs och ratten rör sig.
6. Rör ratten uppe till höger, LEARN, gå till TRACK och vrid FX1. Tillbaka till B: den säger FX1. Spela in en sändning och lyssna: inga klick.
7. Samma med en EQ-frekvens: svep under uppspelning utan raspande.
8. LEARN och vrid ratten i vyn i stället: den stegar genom parametrarna.
9. CLEAR, CLEAR: borta, tillbaka. CLIP: klippvyn, B tillbaka till automationen.
10. Rör ratten för den mappade CC:n till Pan eller FX1 i REC: skrivs som ratten.
11. Spara, starta om, ladda: allt är kvar, läget är READ. Ett projekt från steg 121 laddas med sin volymautomation.
12. Många spår och effekter igång med automation på pan, sends och EQ: CPU-stapeln.

## Steg 121: volymautomation

EDIT, sida 1: AUTO nere till höger. Prova i ett projekt med några spår.
1. AUTO på, Play, dra i ett spårs fader i några takter, Stop. Play från början: fadern på MIXER rör sig och det låter likadant.
2. Play igen med AUTO på, rör samma fader kort mitt i: läget ligger kvar till Stop. Spela upp: före och efter är som förut.
3. Loopa några takter med AUTO på: rör i ett varv, släpp. Nästa varv spelar upp det du gjorde.
4. AUTO av, Play, rör fadern: den stannar där du ställde den. Stop, Play: automationen igen.
5. Samma sak med en fader på nanoKONTROL2 (mappad till Level).
6. MIDI Controls, Auto, Learn: tryck på en knapp på kontrollern. Den slår av och på AUTO, även utanför EDIT.
7. Två snabba tryck på AUTO: valt spårs automation är borta ("AUTO CLEARED"). Två till: tillbaka.
8. Långsam och snabb fade: inga klick, inget raspande. CPU-stapeln med automation på många spår.
9. Spara, starta om, ladda: automationen är kvar, AUTO är av. Nytt projekt: ingen automation.
10. EDIT sida 1: går knapparna på nedersta raden bra att träffa nu när de är fem?

## Steg 120: LFO på spårvolym (grunden för automationen)

MAIN, B, längst ned under OUT2-raderna.
1. Spela ett spår med jämnt ljud. LFO Vol = spåret, Depth 100 %, Rate 1/4, Sine: volymen går i takt, starkast på slaget.
2. Prova alla former. Square och Fall på 1/16: inga klick, inget raspande.
3. Dra i spårets fader samtidigt: LFO:n svänger under faderns läge, aldrig högre.
4. Loopa ett parti, hoppa i låten: LFO:n är på samma ställe varje varv, inga klick.
5. Spela in spåret med LFO på (Post Fader och Post Bypass): tagningen är utan LFO, den läggs på vid uppspelning.
6. Många spår och effekter igång: CPU-stapeln och pip som utan LFO.
7. Spara, starta om, ladda: inställningarna är kvar. Ett gammalt projekt laddas med LFO Vol Off.

## Steg 132: SIDE på FX-sidorna, RETRIG i SYNC

1. FX1 och FX2: SIDE överst till höger på varje effekt. Tryck: duckingen av och på, samma läge som B i duck-vyn.
2. Warp och Ducked: PITCH-knappen är borta. Vrid Pitch: hörs direkt. 0: av.
3. Tape: WILD och QUAD. Delay: PING och QUAD. Fungerar de som förut?
4. LFO i SYNC, 4 takter, RETRIG tänd: Play från olika ställen, vågen börjar alltid från början. Loop: börjar inte om.
5. RETRIG släckt: vågen följer låtens position.

## Steg 133: automationsvyn i ett fönster, rubriker

1. B på EDIT: rubriken AUTOMATION T.., fyra rutor, kurvan. A gör ingenting.
2. Tryck på rutorna: kurvan byts. Är de lätta att träffa? Tryck på en tom: LEARN, vrid en parameter eller stega med ratten nere till vänster.
3. Spela in med AUTO på WRITE och nanon: strecket i rutan blir rött, sedan gult.
4. DRAW med fingret: går det bra på den lite lägre kurvan?
5. CLEAR en gång: den valda. Två snabba: alla fyra. UNDO: alla tillbaka. Samma med IN och OUT satta.
6. Markörernas flaggor och IN/OUT syns under rutorna.
7. B igen med en tagning vid markören: rubriken CLIP T.. och tagningens namn.
8. FX1 och FX2: SIDE CHAIN på två rader, smala streck mellan knapparna. Byt effekt fram och tillbaka: ingen annan knapp får CHAIN.
9. AUTO: READ turkos, WRITE röd, OFF grå, ett steg för varje tryck, även från en mappad MIDI-knapp. Lika bred som knappen ovanför på tidslinjen och i automationsvyn.

## Steg 134: större rutor, LFO-sidan utan 1 2 3 4

1. Automationsvyn: rutorna är lätta att träffa, alla spårens prickar syns. Ingen rubrik i automationen eller klippvyn.
2. COPY PASTE DRW UNDO CLR och < S M > AUTO ligger i samma kolumner.
3. LFO-sidan (A på MAIN): tryck på en ruta väljer LFO:n, en gång till: LEARN. En tom: LEARN direkt.
4. CLEAR: LFO:n blir tom och parametern går tillbaka till ratten utan knäpp.
5. /2 och X2 medan låten spelar, i SYNC och FREE.

## Steg 135: PASTE flera gånger, COPY på LFO-sidan

1. Kopiera fyra takter, tryck PASTE tre gånger: tre kopior i rad. UNDO tar en i taget. Även med ALL och RIPL.
2. Automationen följer med varje kopia. I automationsvyn: samma sak med en kurva.
3. LFO: COPY på en, välj en annan, PASTE: vågen följer med, målet står kvar. CLEAR två gånger: tillbaka.

## Steg 136: Gate Learn (knappen på MIXER, ersatt av steg 140)

1. MIXER → Gate. Maskinerna på men tysta, låten stoppad. Tryck på knappen igen (den visar SET): 3, 2, 1, sedan UNDO.
2. Spår med brum har fått en tröskel strax över det, och brummet tystnar. Spår utan brum är orörda.
3. Spela på maskinen: gaten öppnar, tysta toner klipps inte. Klipps de: säg till, 9 dB kan sänkas.
4. UNDO: de gamla trösklarna är tillbaka.
5. Medan låten spelar: knappen visar STOP och inget ändras.

## Steg 137: Hear Inputs

1. TOOLS → User Settings → Hear Inputs: Auto. Allt låter som förut.
2. Armed: ett oarmat spår med en maskin på ingången är tyst när låten står, efter spårets sista tagning och på ett tomt spår medan låten spelar.
3. Arma spåret: maskinen hörs direkt. Avarma: tyst, utan knäpp.
4. Spela in och tryck Stop. Oarmat (eller Auto Disarm On): tyst efter tagningen, ingen kort ljudstöt från ingången.
5. Punch: utanför fönstret hörs tagningen, i fönstret ingången, som förut.
6. Gate Learn (steg 140) med Armed: ingångarna hörs i 3 s, trösklarna sätts, sedan tyst igen.
7. Starta om lådan: valet är kvar.

## Steg 138: PASTE flyttar markören

1. EDIT: kopiera två takter, ställ markören, PASTE tre gånger: tre kopior i rad, markören vid slutet av den sista.
2. UNDO: kopian bort och markören ett steg tillbaka. REDO: fram igen. Även med ALL och RIPL.
3. Flytta markören efter en PASTE och tryck UNDO: kopian bort, markören står kvar.
4. Automationsvyn: samma sak med en kurva.
5. Fönstret följer med när markören hamnar utanför det som syns.

## Steg 139: Save i DEFAULT

Ta en kopia av DEFAULT-mappen i Disk Mode först.
1. Ladda DEFAULT, spela in något, PROJ → Save: tangentbordet kommer upp, tomt. Skriv ett namn, ENTER: "SONG SAVED, DEFAULT KEPT".
2. Låten är laddad under sitt nya namn, med inspelningen. Spela den direkt, utan att ladda om. Båda projekten finns i listan.
3. Ladda DEFAULT: tom, med mallens inställningar. Ladda låten: inspelningen finns.
4. Save igen i låten: sparar direkt, inget tangentbord.
5. File → New: utgår från DEFAULT som förut.
6. Save i DEFAULT och avbryt: inget händer.
7. Ändra något i DEFAULT, Save, skriv DEFAULT: "DEFAULT SAVED", mallen har ändringen.
8. File → Rename på ett annat projekt fungerar som förut.
Går skrivningen fel ligger allt i låtens mapp, men DEFAULT saknas då.

## Steg 140: Gate Learn i User Settings, Gate borta från MIXER

1. MIXER, andra sidan: Pan, FX1, FX2, CUE, OUT2 (och OUT3 i Mono), som i originalet. Ingen Gate.
2. TOOLS → User Settings, sista raden: Gate Learn: Start. Maskinerna på men tysta, låten stoppad. Tryck på raden: 3, 2, 1, sedan Undo.
3. Spår med brum har fått en tröskel strax över det (TRACK, Gate-ratten), och brummet tystnar. Spår utan brum är orörda. Gäller även spår där gaten var Off.
4. Spela på maskinen: gaten öppnar, tysta toner klipps inte. Klipps de: säg till, 9 dB kan sänkas.
5. Tryck på Undo innan du lämnar sidan: de gamla trösklarna är tillbaka.
6. Medan låten spelar: raden visar Stop Song och inget ändras. Bara tysta eller starka spår: No Hum.
7. Vrid på raden: inget händer.

## Steg 141: bluebox:studio 1.0

1. Starta lådan: nere till höger står "1.5.2 Studio 1.0", hela texten syns.
2. TOOLS: mittenfältet överst visar "STUD 1.0", kortets storlek och 1.5.2 står kvar bredvid.
3. Ladda ett projekt: allt fungerar som i steg 140. Bara texterna är ändrade.
