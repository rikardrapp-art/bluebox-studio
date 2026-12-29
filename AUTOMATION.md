# Automation (steg 121: volym, steg 122: lägen, vyn på B och fyra rattar per spår)

Upp till fyra parametrar per spår spelas in medan låten går och spelas upp igen.

## Så används den
- **AUTO** på EDIT, sida 1 och i automationsvyn. Även `Auto:` under Transport i MIDI Controls. Tre lägen:
  - **READ** (efter start och efter att ett projekt laddats): automationen spelas. En rörelse tar över ratten till Stop, inget skrivs.
  - **WRITE**: som READ, men från första rörelsen skrivs ratten (latch), över det gamla, till Stop. Orörda rattar spelar sin automation. När loopen börjar om, eller vid ett markörhopp, slutar skrivningen; nästa rörelse skriver igen. Vrids en ratt medan låten står still (steg 123) skrivs den från det att Play trycks, till Stop; röd prick så länge.
  - **OFF**: automationen spelas inte, rattarna är vanliga rattar.
  - Varje tryck går ett steg: READ (turkos), WRITE (röd; hette REC till steg 133), OFF (grå) (steg 133).
- **B på EDIT** öppnar automationsvyn för det valda spåret. En sida (steg 133), A gör ingenting. Överst fyra rutor (steg 134: större, till höger om spårens prickar, ingen rubrik), spårets kurvor med namn och värdet nu: Level (alltid), Pan (kan bytas), två lediga. Strecket i rutan: gult, har automation; rött, skrivs eller kommer att skrivas från Play; grått, inget skrivet. Den valda har ram och ritas över tidslinjen (gul; röd medan den skrivs; grå: inget skrivet, värdet nu).
- **Tryck på en ruta** väljer kurvan. På den valda igen, eller på en ledig: LEARN.
- **Rattarna** är Zoom, Cursor, Track och Range som på tidslinjen. **Knapparna**: IN, <CLP>, OUT, SNAP; COPY, PASTE, DRW (DRAW), UNDO, CLR (CLEAR); <, S, M, >, AUTO, de två raderna i samma kolumner.
- **LEARN**: rutan blinkar LEARN. Vrid den parameter som ska dit (vilken sida som helst, eller dess MIDI-CC), eller stega med ratten nere till vänster (Cursor). Tryck på rutan igen: klart. Går med Pan, FX1, FX2, CUE, OUT2, OUT3, Gain, Comp, Gate, EQ (Gain, Freq, Q per band) och insertens Drive, Tone, Mix, Output. Bara det som ligger i en ruta spelas in.
- **CLEAR** tar bort den valda kurvan mellan IN och OUT. Utan IN/OUT: hela. Två snabba tryck (steg 133): spårets alla fyra, efter samma regel; UNDO tar tillbaka alla.
- **UNDO** i vyn: senaste ändringen (rensning, ritning, inspelning, Learn över en skriven ratt) på det valda spåret. Igen: tillbaka.
- **DRAW**: fingret ritar den valda rattens linje på tidslinjen. Ett tryck utan drag skriver inget. Ett drag som börjar i linjalen flyttar markören.
- På sida 1 och 2 har ett spår med automation glesa ljusgrå prickar på sin rad, ovanpå klippen (steg 129), från första till sista punkten (inga i OFF).
- **B går runt**: tidslinjen, automationen, klippvyn (om en tagning ligger vid markören), tidslinjen. Två snabba tryck på en tagning öppnar också klippvyn.
- Den vanliga ratten, skärmen och en mappad MIDI-CC räknas lika. En scen som ändrar värdet räknas också som en rörelse.
- Efter Stop ligger gamla punkter längre fram kvar. Finns inga sådana ligger sista värdet kvar. Före första punkten gäller dess värde.
- Level-automationen är fadern: Post Fader och Post Bypass spelar in den i tagningen, precis som när man drar i fadern.
- Nytt projekt ur DEFAULT och SaveAs Template: det skrivna försvinner med klippen, rattarnas parametrar är kvar.

- **PASTE igen** (steg 135, 138): markören flyttar till kopians slut, så nästa kopia hamnar direkt efter, här och på tidslinjen. UNDO tar bort den sista och flyttar tillbaka markören.
- **COPY och PASTE** (steg 126): den valda kurvan mellan IN och OUT, klistras in vid markören. Går också till en annan ratt eller ett annat spår; en annan parameter får samma form över sitt eget område.
- **Automationen följer klippen** (steg 126): COPY, CUT, PASTE, RIPL, ALL och MOVE i klippvyn tar med alla fyra rattarna på spåret, och UNDO/REDO tar tillbaka dem. Bara rattar som har punkter i området följer med. CUT lämnar en rak linje. På ett annat spår hamnar kurvan på ratten med samma parameter, annars på en ledig (finns ingen följer den inte med).

## Så fungerar den
- `auto_clip`/`auto_move` (auto4:s andra block, 0x080D0000) anropas av clip4 via pekare i `edit_state`. `struct auto_more` (cirka 400 kB, görs bara om heapen har en MB kvar efter den): banorna före varje klippändring (`undo`, `redo`, samma gruppnummer som klippens UNDO) och urklippen. MOVE börjar om från banan som den var när vridningen började, så det klippet bara passerar står kvar.
- `src/auto_params.h`: ett block i M4-heapen (SDRAM, cirka 800 kB): 48 banor (ratt × 12 + spår) med 2048 punkter {tick, värde}; `id[bana]` är parametern.
- `src/auto_m4.c` (eget M4-block, 0x080CC000): `auto_main` körs i huvudloopen. En rörelse syns som att lagrad Level inte är det värde koden senast såg eller satte. Punkter som ligger inom 0,15 dB (annars 0,3 % av området) från linjen sparas inte. Learn jämför spårets parametrar med hur de var när LEARN trycktes. Vyn ritas av `auto_view_paint`, värdena som text av stockens egen rattfunktion (0x081278b0). Under uppspelning skrivs läget till skärmen var 40:e ms, utan att skickas till M7 och utan att markera projektet som ändrat.
- `src/auto_m7.c` (eget M7-block, 0x080CF000): `auto_block` körs en gång per ljudblock från `rb_mix`, före kanalstripparna, och sätter fadern genom stockens egen funktion (0x0805211c), som sedan glider på högst 5 ms. Värdet räknas ur låtens position, så uppspelningen är oberoende av hur upptagen skärmen är. De andra tre rattarna: `auto_events` körs i grafens första nod (`ext_input_process`) och lägger värdet i mixerns händelsekö (12: pan, sends) och spårets egen (EQ, insert), precis som stockens 0x08051a8c gör med en ratt. Högst var fjärde block (2,7 ms) och bara när värdet ändrats.
- Delat minne: bara M4 skriver. M7 kastar sin cachekopia av en rad (DCIMVAC) före varje läsning. `seq` per bana är udda medan den ändras. `hold` har en bit per spår och ratt som handen har (alla i OFF). Bara `play` (var banorna för ratt 2–4 spelar) är M7:s eget, på egna cacherader; det ligger här och inte i DTCM, som Post Bypass och Freeze behöver. Blockets adress skickas som händelse 0x2ad till huvudutgången en gång per sekund.
- Projektet: `<autom><lane track= param= knob=><p d="ticks värde ..."/>`, ticks räknade från punkten före. En bana utan punkter säger bara vilken parameter ratten har. Ett projekt utan automation ser ut som förut; originalfirmware bryr sig inte om elementet men sparar inte om det.
- Pekaren ligger sist i scenbanken (`AUTO_PTR_AT`).
