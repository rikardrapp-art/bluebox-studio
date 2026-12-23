# Pekarklipp

Klipp är vanliga stock-tagningar (assets) med två extra fält. Inga WAV-filer
skrivs vid redigering; EXPORT (senare) skriver en projektkopia med riktiga
filer. Design: `EDIT_PAGE.md` ("klipp som pekare") och samtalet om B-sidan.

## Steg 1: klippfälten (klart i emulatorn)

| Fält | Id | assets.xml | Betyder |
|---|---|---|---|
| Start i filen | 0x86 | `trackofs` | var i filen tagningen börjar spela, ticks (0 = början, som stock) |
| Loop | 0x87 | `trackloop` | bit 0–29: loop-längd i ticks (0 = spelar igenom); bit 30: pekarklipp (egen färg) |
| Fas | 0x88 | `trackphase` | hur långt in i ett varv ett loopat klipp börjar, ticks (steg 48) |

- **Plats:** stock återställer alla 1024 tagningar med plats för 68 fält när
  ett projekt laddas (`0x08122ea0` → `0x081202b8` typ 6), och fyller i
  standardvärdena *innan* `assets.xml` läses. Vi grenar stockens
  standardvärden (`0x081209d4`) till `clip_take_defaults`, som lägger till
  de två fälten. Stocks egen kod sparar och läser dem då.
- **Fil:** varje tagning har sitt eget filnamn (`+16` i tagningen). Ett klipp
  är en tagning med samma filnamn som originalet. Inget källfält behövs.
- **Spellistan** (`clip_list`, via resolver-kroken i `0x08124030`): när ett
  spår har en tagning med start i filen, loop eller delad fil byggs listan
  från tagningarna: varje tagning från sin start i filen, varv för varv vid
  loop, prioritet = tagningsnummer som i stock.
- **Strömmar:** stock har 64 strömmar för hela projektet, en per tagning på
  ett spår (`0x08124004`). Klipp ur samma fil på samma spår delar ström:
  segmenten pekar på filens första tagning på spåret, och de andras
  lane-poster tas bort innan stock öppnar strömmar för dem. Play ändras inte.
- **Utan klippfält** är allt som i stock (testat).

**Att prova på maskinen:** hopp inom samma ström vid klippkanter och varv
(övertoningen 5 ms och om SD-läsningen hinner med). Fungerar det inte kan
klippen få två växelvisa strömmar per fil.

Test: `tests/test_clip_fields.py`. Kod: `src/clip_m4.c` (avsnittet
"clip fields"), `src/clip_params.h`, krok i `tools/make_release.py`.

## Steg 2: CUT, COPY, PASTE, UNDO på tagningarna (klart i emulatorn)

Ersätter ändringslistan i `edits.bin` (borttagen). Valt spår, IN–OUT,
transporten stoppad.

- **COPY** sparar det som *hörs* på spåret mellan IN och OUT som bitar av
  filer (filnamn, start i filen, längd). Varv av ett loopat klipp som börjar
  på ett varv blir en loopad bit.
- **CUT** gör COPY och tar sedan bort IN–OUT ur alla tagningar med Play på
  spåret. **En inspelad tagning ändras aldrig** (steg 6): den stängs av
  (Play av) och ett pekarklipp med hela tagningen tar dess plats, och det är
  klippet som klipps. Ligger tagningen helt inne i området stängs den bara
  av. Slår man på originalet igen hörs det i hålen (klippen ligger med samma
  tagningsnummer ovanpå och spelar samma ljud där de finns). För klipp:
  - klipp över hela området: slutet blir IN, och resten efter OUT blir ett
    nytt klipp av samma fil, med samma tagningsnummer så att det ligger kvar
    på samma lager;
  - bara slutet eller början inne i området: tagningen kortas (början flyttas
    med start i filen, så ljudet ligger kvar på sin plats);
  - hela tagningen inne i området: den tas bort ur listan med stockens egen
    funktion (`0x08126194`, stänger strömmen, filen ligger kvar);
  - i ett loopat klipp: resten av ett varv blir en egen bit, sedan hela varv.
- **PASTE** lägger varje bit som en ny tagning vid markören, med nästa
  tagningsnummer (överst), pekarflagga och rätt start i filen. CUT + PASTE
  flyttar.
- **UNDO** återställer tagningarna som den senaste ändringen rörde (namn och
  fält), och tar bort de som den skapade. Upp till 1024 ändrade tagningar (256 till och med steg 42)
  bakåt, bara i RAM: historiken och klippbordet töms när ett annat projekt
  laddas.
- Efter varje ändring byggs spåren om, projektet markeras som ändrat och
  stock sparar `assets.xml` (`0x08123454`), precis som efter en inspelning.
- Nya tagningar tas från stocks lediga platser (tomt filnamn,
  `0x08123218`), högst 1024 per projekt.

Test: `tests/test_clip.py` (22 kontroller).

## Steg 3: B-sidans lista (klart i emulatorn)

Stockens Edit Configuration-lista (`0x081293ac`) har tre kolumner: spårnamn
(på spårets första rad), tagningens namn och ACTIVE. Fyra krokar:

- **Ordning** (`b_takes`, efter `0x08121f4c`): spårets tagningar grupperas
  per fil, i den ordning filerna först dyker upp, och sorteras efter start
  inom filen. Ett klipp hamnar alltså direkt under sitt original.
- **Namn** (`b_name`, efter `0x081233b0`): pekarklipp dras in två steg; efter
  namnet står var tagningen spelar, `9:1-13:1`, och `x4` för ett loopat
  klipp (antal varv).
- **Färg** (`b_color`, i stället för `0x0813f950`): pekarklipp i färg 23
  (turkos), tagningar som stock (20). Under uppspelning blir det som *hörs*
  vitt (15).
- **Highlight** (`clip_tick`, från huvudloopen i `pc_m4.c`): när B-sidan
  visas kollas tio gånger i sekunden vilken tagning som hörs på varje spår.
  När något ändras sätts stockens flagga för att bygga om listan
  (`view+0x1a30`), och den ritas med de nya färgerna.

**Att prova på maskinen:** att namn + position får plats i kolumnen (annars
kortar stock texten), att färgerna syns bra, och att listan inte hoppar
eller tappar markeringen när den byggs om under uppspelning.

Test: `tests/test_bpage.py` (9 kontroller, stockens listbygge körs).

## Steg 4: rattarna på vald tagning i B-listan (klart i emulatorn)

Stock låter alla fyra rattar flytta markeringen i listan (händelse 50); den
valda tagningen finns i `view+0x1a2c`. Med en tagning vald och transporten
stoppad (`b_notify`, i stället för stockens `0x08129a08`):

| Ratt | Gör |
|---|---|
| 0 | väljer rad, som i stock |
| 1 | **REP**: varv +/−. En tagning som inte loopar börjar loopa hela sin längd (2 varv vid första steget åt höger); minst 1 varv |
| 2 | flyttar tagningen, med samma längd, i SNAP-steg |
| 3 | flyttar slutet i SNAP-steg |

SNAP är EDIT-sidans (Off = 1/64). Vridningar på samma ratt och tagning
inom 1,5 s blir ett UNDO-steg (UNDO på EDIT sida 2). Efter varje vridning
byggs spåret om, `assets.xml` sparas och listan visar de nya värdena.
Under uppspelning gör rattarna som i stock.

**Ändrat mot designen:** ratt 0 behöll stockens radval (annars går det inte
att bläddra i listan med ratt), så *start* har ingen egen ratt. Början
kortas med SEL + IN/OUT + CUT på EDIT. DUP är inte byggd än: samma sak går
med SEL, COPY och PASTE på EDIT.

Test: `tests/test_bpage.py` (17 kontroller).

## Steg 5: skydd vid radering (klart i emulatorn)

Stock raderar en ljudfil på ett enda ställe: **Del** på B-sidan
(`0x08126378`, som anropar `0x0810a5d8` för filen och sedan tar bort
tagningen). Raderingen går först hit (`clip_delete`): om någon annan
tagning, på vilket spår som helst och med Play på eller av, har samma
filnamn, ligger filen kvar och bara den valda raden försvinner. Annars
raderas filen som i stock.

**Inte ändrat:** filbläddrarens "Del unused WAVs?". Den jämför troligen mot
projektets tagningar, och klippen står där med sitt filnamn, så deras filer
räknas som använda. Det bör kontrolleras på maskinen innan den används på
ett projekt med klipp.

Test: `tests/test_bpage.py` (19 kontroller).

## Steg 6: originalet ligger kvar (klart i emulatorn)

En edit ändrar aldrig en inspelad tagning, bara pekarklipp (`to_clip`):

- **CUT** mitt i en tagning: originalet stängs av och två nya klipp gör
  delarna före och efter. Över en hel tagning: originalet stängs bara av.
- **Rattarna på B-sidan** på en inspelad tagning: originalet stängs av, ett
  klipp med hela tagningen skapas och väljs, och det är klippet som ändras.
- I listan blir originalet gruppens huvudrad (utan ACTIVE) med klippen
  indragna under. Att slå på det igen fungerar som en ångra som sparas med
  projektet.
- UNDO återställer originalet (Play på) och tar bort klippen.

Test: `tests/test_clip.py` (23), `tests/test_bpage.py` (19).

## Steg 7: Sort på B-sidan (klart i emulatorn)

B-sidans **File**-meny (stock: Add, Remove, Rename, Delete, byggd med
`0x0813dd90`) får ett femte val, **Sort** (händelse 0x12b, `b_menu` på
anropet för Delete vid `0x08129c66`). Valet når B-vyns händelsehanterare
(vtable `0x0814b540`, stock `0x08129790`) via `b_event`, som växlar:

- **Take** (standard): klipp grupperade under sin fil, sorterade efter start.
- **Time**: en platt lista per spår efter start, utan indrag; vid samma
  start står den nyaste (den som hörs) först.

Inställningen sparas med projektet (transportinställning 0x18a,
`transsort`). Menyn stängs och listan byggs om som efter stockens val.
Menytexten är alltid "Sort"; listan visar vilket läge som gäller.

Test: `tests/test_bpage.py` (26).

## Steg 8: Delete behåller ett original som klipp spelar (klart i emulatorn)

Delete på B-sidan (anropet vid `0x081299da` till stockens `0x08126378`) går
först till `clip_del`: är raden en inspelad tagning och spelar något
pekarklipp samma fil, stängs den bara av (Play av, spåret byggs om,
`assets.xml` sparas). Raden och filen ligger kvar som klippens huvudrad.
När inget klipp längre använder filen raderas originalet som i stock.
Annars (klipp, eller original utan klipp) som stock.

Test: `tests/test_bpage.py` (28).

## Strukna eller vilande

- **DUP**: byggd i steg 11 (File → Dup), efter Rikards önskan 2026-12-13.
- **FADE**: byggd i steg 59 i ljudkärnan (FADE.md). Tidigare stryks: Stocks övertoning vid skarvar har fast längd (256 steg,
  cirka 5 ms, rampen i `0x0805cfb0`/`0x0805cfd0` i spelaren `0x08056e34`).
  Längre fades per klipp skulle kräva en egen volymramp i M7-uppspelningen,
  vilket bedömdes som för riskabelt för nyttan.
- **Export**: behövs inte som egen funktion. Stock spelar redan in
  huvudmixen (spår 12, "Main", med alla effekter) och FX1/FX2 (Rec FX WAV).
  En stamexport i ett svep kan byggas på det om det behövs.

## Del unused WAVs (stock, projektmenyn)

Stock har rensningen redan: projektmenyn, "Del unused WAVs?" (`0x0813e51e`,
bekräftelse id 330, `0x08122478` lägger kommando 36 i filkön
`0x30016fd0`). Själva jämförelsen körs i filkön och är inte spårad.
Pekarklipp bär samma filnamn som sin originaltagning, och originalet ligger
kvar (inaktivt) så länge ett klipp spelar filen, så en fil som något klipp
använder står alltid i projektets tagningslista. Ingen egen Clean up i
TOOLS behövs. Prova ändå på en kopia av ett projekt först på maskinen:
spela in, klipp, stäng av originalet, kör rensningen, kontrollera att
klippen spelar.

## Steg 9: start, slut och flytta på rattarna, REP som knappar (klart i emulatorn)

B-sidans rattar på vald tagning (transporten stoppad): 0 väljer rad (stock),
1 **start**, 2 **slut**, 3 **flytta**. Start och slut flyttar kanten,
ljudet ligger still: start läser filen längre in (`trackofs`) och går
aldrig före filens början. På ett loopande klipp går start i hela varv, så
varven ligger kvar på sina platser. En inspelad tagning blir först ett
klipp, som förut.

REP sitter i stockens knapprad (38 px hög, överst): File 0–64, **−**
64–112, **xN** 112–176, **+** 176–224, Learn 224–320 (File och Learn
smalnas av efter stockens layout, händelse 212). xN visar varven på vald
tagning, tomt utan vald tagning. Tryck på samma knapp och tagning är ett
UNDO-steg, liksom vridningar på samma ratt.

Test: `tests/test_bpage.py` (34 kontroller).

## Steg 10: Make WAV

**File → Make WAV** på B-sidan, på ett valt pekarklipp, med transporten
stoppad:

- Biten av filen som klippet spelar (ett varv om klippet loopar) kopieras
  till `<fil>-L<n>.wav` i projektmappen, första lediga n. Stockens
  512-bytes huvud (fmt från källan, JUNK till 504, data vid 512).
- Ticks räknas om till samplingar med projektets tempo (0x85 i setet på
  session+0xe68), som uppspelningen: rate / (bpm · 16).
- Klippet spelar sedan den nya filen från början: vanlig tagning, vanlig
  färg, inget indrag. Ett loopande klipp behåller sina varv (xN).
- UNDO ger tillbaka pekarklippet. Den nya filen ligger kvar tills
  *Del unused WAVs*.
- När inga klipp längre pekar in i en lång inspelning tar Delete bort den
  från kortet, som i stock.

Kod: `src/wav_m4.c` (egen payload `wav4` på 0x0809C800, kopieringen med
stockens FatFs: f_open 0x0811a190, f_read 0x0811a4ac, f_write 0x0811a64c,
f_lseek 0x0811a9dc, f_close 0x0811a86e) och `make_wav` i `src/clip_m4.c`
(menyval 0x1b3, uppdaterar tagningen). M4 har ingen RTOS; huvudloopen kör
gränssnitt och filarbete efter varandra, så anropen krockar inte med
stockens. Test: `tests/test_make_wav.py` (SD-kortet simulerat).

Att prova på maskinen: att filen skrivs och spelar likadant som klippet,
hur lång väntan blir (uppskattat ~1 s per 10 s stereo), att projektet
laddas om med den nya filen, och att Del unused WAVs inte tar den.

## Steg 11: Dup (borttagen i steg 38: REPEAT och COPY/PASTE gör samma sak)

**File → Dup** på B-sidan, med transporten stoppad: en kopia av vald
tagning (inspelad eller klipp) läggs direkt efter den, som ett pekarklipp
överst (nästa tagningsnummer): samma fil, start i filen och varv. Originalet
ändras inte. Välj den nya raden och Dup igen för nästa kopia. UNDO tar bort
kopian. Menyhändelse 0x1b4.

Test: `tests/test_bpage.py` (Dup-kontrollerna efter UNDO).

## Steg 12: Flatten (B-sidan, File → Flatten)

Det som hörs på ett spår (spåret för vald rad, annars valt spår), från
första tagningens start till sista tagningens slut, skrivs till en fil
`<första filen>-F<n>.wav` med stockens 512-byte-huvud. Underlaget är samma
lista som COPY bygger (så urklippet får den också): bitar ur filerna,
loopande klipp varv för varv, tystnad mellan bitarna. Alla filer måste ha
den första filens samplingsfrekvens och ramstorlek, annars görs inget.
Tagningarna som spelade slås av och en vanlig tagning spelar den nya filen.
UNDO slår på dem igen och tar bort den nya tagningen; filen ligger kvar
(Del unused WAVs tar den). Inte under uppspelning eller inspelning.

Kod: `wav_flatten` i wav4 (`src/wav_m4.c`), `flatten` i clip4. B-sidans
menykod ligger i clip4:s andra område 0x08096000 (PC map-området krympte
från 32 till 24 KB; pcm4 använder 21 KB).

Tid: kopieringen går i huvudloopen, så skärmen står still medan filen
skrivs (ungefär som Make WAV, men för hela spåret: några sekunder per
minut ljud, beroende på kortet).

## Fel på maskinen i steg 12–29, rättat i steg 30

Stock reserverar plats för 6 fält per tagning vid start (0x0811e1aa,
0x0811e2b4, 0x08126d20). Med `trackofs` och `trackloop` blir det 7, och det
sista kastades utan fel. Inget klipp blev då märkt som pekarklipp: varje CUT
gjorde kopior tills UNDO-listan tog slut (128 tagningar), B-sidans rattar
gjorde ett nytt klipp per klick, och UNDO sparade projektet en gång per
tagning. Nu 8 platser; `make` ångrar dessutom ett klipp vars fält inte tog.
Testerna reserverar nu som maskinen. Projekt redigerade i de stegen kan ha
många skräptagningar i `assets.xml`.

## Steg 31: markeringen på B-sidan följer klippet

Stock sparar radnumret och läser vald tagning ur det när listan byggs om
(slutet av 0x081293ac). När en ratt gjorde ett klipp av en inspelad tagning
kom en rad till, originalet valdes igen och nästa klick gjorde ännu ett
klipp. `b_build` (anropet vid 0x08129d74) letar upp raden för den tagning som
var vald. Test: `tests/test_bpage.py` med stockens riktiga tabell.

## Steg 33: CUT och COPY på tomt område

Gör inget (NOTHING) och behåller urklippet. Förut sa CUT "CUT" fast inget
ändrades, och urklippet tömdes. CUT, UNDO, CUT på samma område fungerar i
emulatorn (384 slumpade fall), men rapporterades på maskinen (steg 30) som att
den andra CUT inte tog förrän OUT flyttats. Orsaken är inte hittad.

## Steg 34

- **Listan växte även i steg 32:** ett original som stängts av av sitt klipp
  gav ett nytt klipp varje gång raden valdes och en ratt vreds. Nu väljs det
  klipp som finns (`b_change`).
- **En sparning per ändring** (`clip_save`, anropen 0x08126306 och
  0x081263f4): stock sparade assets.xml för varje släppt tagning, så UNDO
  av ett delat klipp sparade tre gånger. Trolig orsak till att ett tryck på
  CUT direkt efter UNDO försvann; inte bekräftat på maskinen.
- (borttaget i steg 113, Rikard 2026-12-23) **File → Mark** (0x12b, förut Sort): tryck på rader markerade dem ("* ",
  rosa; File-knappen visar antalet). Remove och Delete gäller alla markerade,
  Mark igen avslutar. Remove går att ångra, Delete inte.
- **File → Merge** (0x1b5, förut Flatten): markerade tagningar per spår till
  en fil. Luckor upp till 4 takter blir tystnad; längre luckor, eller luckor
  där en omarkerad tagning spelar, delar upp resultatet. Utan markering hela
  spåret som förut. Klippen som gick in tas bort, inspelade tagningar slås av.
- Make WAV heter **To WAV** i menyn (texten gick utanför knappen). Sort är
  borttaget; inställningen `transsort` läses men används inte.

## Steg 36

- **SPLIT** (`split`, CLIP_B_SPLIT): klippet som hörs vid markören delas där.
  Mitt i ett varv på ett loopat klipp blir resten av varvet en egen bit.
- **Timelinen ritar klippen själv** (`clip_paint`): äldst först, så ett nyare
  täcker det under. Stocks 64 rutor ritas inte; ramarna låg i skärmens övre
  lager och syntes igenom. Varvstreck och mute ritas här.
- **IN–OUT i färg** (`in_range`): tagningar på valt spår helt inom IN–OUT är
  cyan på timelinen och B-sidan. `clip_tick` bygger om listan när det ändras.
- **B-sidan är en ren lista:** efter starttid, takterna före namnet. En
  avstängd inspelning som har klipp på spåret listas inte (`replaced`).
  Rattredigeringen och − xN + är borta; de kommer på EDIT (steg 37).
- Tankar till senare: File → Clean, som efter en fråga raderar inspelningar
  som inget klipp använder.

## Steg 37

- **SEL och in_range med inräkning:** en inspelning med inräkning börjar före
  0 (till exempel -3840). SEL gjorde då inget och raden fick ingen färg.
  Starten räknas nu som 0.
- **Färg på B-sidan:** `0x0813f950` sätter radens **höjd** (4 px mellan spår,
  20 px för en tagning), inte färg; därför blev rader smala i steg 2–36.
  Färgen ligger i varje cell: tabell+0x11c, 272 byte per cell, rad +50,
  textfärg +143. Raden mellan två spår har inga celler, så en rads första
  cell söks upp. Spelar nu: grönt; inom IN–OUT: cyan; av: grått; markerad:
  gult.
- **B på taklistan** går till EDIT (`pc_button_b`, sida 26). Stocks B på EDIT
  fortsätter annars in i samma kod och skulle gå direkt tillbaka, så den
  vägen har en egen krok (`pc_button_b_edit`, 0x08123a60).

## Steg 38: klippvyn

- **EDIT sida 3** (`page` 3 i `edit_page_m4.c`, logik och ritning i
  `clip_m4.c`: `clip_view_op`, `clip_view_paint`). Två snabba tryck på SEL
  (klippet vid markören) eller på ett klipp i timelinen öppnar den; trycket (vtable-plats 4, 0x0814b95c) skiljs från drag (plats 5).
  A går tillbaka.
- **Rattarna** ritas där de sitter: 0 uppe till vänster, 1 nere till vänster,
  2 uppe till höger, 3 nere till höger. Grupp 1: START, REPEAT, END, ZOOM.
  Grupp 2 (SET): MOVE, LAP, SOUND (var i filen ljudet börjar), ZOOM.
- **START** låter ljudet ligga kvar (på ett loopat klipp hela varv; från steg 48 efter SNAP, med fas; från steg 51 är START–END varvet som repeteras). **END** går
  högst till inspelningens slut utan loop. Filens längd tas från den
  oförändrade inspelningen (`file_len`), även när den är avslagen.
- **Förlängning över en granne** (`lift`): klippet får högre tagningsnummer och
  hamnar överst; det som redan låg ovanpå stannar där. Grannen är orörd.
- En UNDO per vridning. `assets.xml` sparas när ratten vilat 0,7 s
  (`clip_tick`), inte för varje steg.
- Valda klipp på timelinen är hela cyanfärgade block med svart emellan; varv i
  ett valt loopat klipp är mörka streck.
- Kvar: volym och fades (M7), vågform, ändringar under uppspelning.

## Steg 39: valt klipp och IN–OUT var för sig

- `clip_store.sel`: det valda klippet + 1. Gäller bara när dess spår är valt
  (`picked`). Väljs med ett tryck på timelinen (CV_TAP) eller SEL (CV_SEL),
  och i klippvyn. CUT och COPY tar det valda klippet (en bit, med varven),
  annars IN–OUT. Cyan på timelinen och B-sidan är bara det valda.
- **<->** (0x185, CV_RANGE) sätter IN och OUT på klippets kanter, igen: inget.
- Har markören flyttats till ett annat klipp väljer SEL det i stället för att
  avmarkera.
- SNAP och <-> ligger överst till vänster på båda sidorna, START under på
  sida 1 (texten START när den är av).

## Steg 42: inget valt klipp

- Steg 39 är borttaget: IN–OUT är det enda som CUT och COPY tar, och klippet
  vid markören på valt spår är det som B och <-> gäller. `sel`, SEL-knappen
  och cyan klipp finns inte längre; på B-sidan är grönt det som hörs.
- **<->** (0x17d, CV_RANGE) sätter IN och OUT på klippets exakta kanter. CUT och
  COPY ger då hela klippet som en bit, med varven.
- **<** och **>** i klippvyn flyttar markören till klippet (stillastående).

## Steg 43: ALL

- `clip_store.all` (knappen ALL): SPLIT, COPY, CUT och PASTE går över alla tolv
  spår i samma grupp, så en UNDO tar tillbaka allt.
- Varje bit i klippbordet minns sitt spår (`clip_piece.track`). `board_all`:
  kopierat med ALL, då lägger PASTE bitarna på sina egna spår, annars på det valda.
- Tar platsen slut mitt i (tagningar, klippbord, UNDO) återställs alla spår och
  tidslinjen säger FULL. Tidigare kunde en sådan CUT bli halv.
- Större gränser: 256 bitar, 1024 ändringar, 128 filnamn (cirka 80 KB SDRAM).
- Test: `tests/test_clip.py`.

## Steg 44: inget gömt under ett klipp

- I klippvyn ligger det som klippet växer över kvar helt (som förut). När vyn
  lämnas (CV_CLOSE) eller ett annat klipp visas (CV_NEXT) tar `settle` bort det
  nytäckta: tagningar med lägre nummer förkortas, delas eller tas bort. En
  inspelad tagning stängs bara av. Det som klippet låg på redan när det öppnades rörs inte.
- Det hör till den sista vridningens UNDO. Efter UNDO i vyn tas inget bort
  förrän något ändrats igen.
- Klippet man lämnat är cyan i 3 s (`glow`; från steg 51 lyser i stället alltid klippet vid markören), och markören flyttas till det om
  den stod någon annanstans.

## Steg 45: REDO, och UNDO för inspelningar

- `undo(s, back, keep)`: samma funktion åt båda hållen. Innan tagningarna ställs
  tillbaka noteras de som de är i den andra listan (`redo`, 1024 ändringar).
  En ny ändring (`remember`) tömmer REDO. En ändring som inte fick plats
  (FULL) kan inte göras om.
- Har en tagnings plats tagits av en annan får den en ny, och de äldre
  ändringarna i listan pekas om dit (förut blev det en dubblett).
- Inspelning: stock skapar tagningarna när den börjar spela in, så de
  aktiva noteras 10 gånger i sekunden när den inte spelar in (`rec_tick`). 0,5 s
  efter stopp (eller vid nästa knapp) blir de nya ett eget steg: UNDO ställer
  Play av, REDO på. Tagningen och filen ligger kvar.

## Steg 46: RIPL

- CUT med RIPL: efter `cut` flyttas allt på spåret som börjar vid OUT eller
  senare bakåt med områdets längd (`shift`). Även inspelningar, men bara deras
  plats ändras. Är området tomt tas de tomma takterna bort och klippbordet är kvar.
- PASTE med RIPL: allt som ligger över markören delas där (`split_take`, även
  det som ligger under), resten flyttas med längden på det kopierade området
  (`board_len`), sedan läggs bitarna in.
- Med ALL flyttas markers och START också (`marks_shift`): i ett klippt område försvinner
  markers, START hamnar vid snittet, två markers på samma plats blir en.
  I UNDO är de en egen post (`CLIP_MARKS`).
- Koden för UNDO och RIPL ligger i clip4:s tredje område 0x0808E000 (8 KB).
- Klippvyn: det valda klippet ritas sist och helt, ett tryck på ett annat klipp
  väljer det (CV_PICK). Varven ritas av samma kod som på tidslinjen (`laps`).

## Steg 47: Bounce (ersätter Merge)

- `bounce_start` samlar bitarna mellan IN och OUT (samma som COPY, men klippbordet
  lämnas i fred), `bounce_tick` blandar 40 ms åt gången från huvudloopen
  (`mix_step` i `src/wav_m4.c`), `bounce_put` klipper ut området och lägger in filen.
- Volym och panorering som i M7: 10^(dB/20), tyst från -60 dB; panorering sänker bara
  den andra kanalen. Gain (id 3) sitter på ingången och ingår redan i filen.
- Övergångar som i spelaren: 256 samplingar in och 256 ut efter slutet.
- 24 bitar ut. Läser 16, 24, 32 bitar och float, mono och stereo, alla med samma takt.
  Läsningen börjar på en sektor. Starkare än full nivå: filen skrivs om, sänkt, och
  spårets volym höjs lika mycket (högst +6 dB).
- UNDO har en post för volym och panorering (`CLIP_LEVEL`). REDO lämnade kvar ett
  klipp när redigeringen hade återanvänt dess plats; rättat.
- Filnamn: `<första filen>-B<n>.wav` (från steg 48 `<spår>-<namn>-BNC<n>.wav`). En avbruten bounce lämnar en ofärdig fil (Del unused WAVs).

- Klippvyn: START och END halverar steget när ett helt SNAP-steg inte får plats (`within`); 24 zoomlägen i steg om 3/4 och 2/3 (från steg 51 fasta bredder från 256 takter).

## Steg 48: listan visar filer, repeat-klipp mitt i ett varv

- **Fas** (0x88, `trackphase`): ett loopat klipp kan börja mitt i ett varv.
  `lap0` ger var varvet började; spellistan, `file_at`, ritningen (`laps`) och
  bounce räknar från den. CUT, SPLIT, COPY och PASTE mitt i ett varv ger ett
  loopat klipp (`part_of`), inte längre [resten av varvet][hela varv]. START i
  klippvyn går efter SNAP och ändrar fasen så att varven ligger kvar. Tagningarna
  har nu åtta fält (stockens fem och tre klippfält), precis vad platsen räcker till.
- **Listan** (B-sidan): en rad per fil och spår, med filens riktiga namn
  (`b_takes`, `b_name`); radens tagning är inspelningen om filen har den.
  Kolumn 2 (förut ACTIVE) visar hur många tagningar som spelar filen, på alla
  spår (`2 CLIPS`), annars UNUSED och grått (`b_color`).
- **Remove och Delete** tar filen med alla dess tagningar, och bara om ingen av
  dem spelar (annars *In use* på File-knappen). Märkta rader räknas som filer.
- **File → Clean** (0x1b3): alla filer som inget spelar, efter stockens
  Delete-fråga med texten "Clean N files?". Ett annat menyval glömmer den.
- **To WAV är borta** (`make_wav`, `wav_copy`, `wav_buf`, menyraden, UNDO:s
  namnbyte). `<CLP>` + Bounce sel gör samma sak, med alla varv.
- **Bounce** heter `<spår>-<namn>-BNC<n>.wav`: den första filens namn fram till
  andra bindestrecket, så att en bounce av en bounce inte växer.

## Steg 49: Add vid markören

- **File → Add** (stock 0x0812642c): Play sätts genom `clip_added` (anropet vid
  0x081264b2), som lägger tagningen vid markören och ger den filens längd
  (`wav_ticks` i wav4 läser WAV-huvudet: frames × 16 × bpm / takt). Stock lämnade
  den på 0 utan längd. En UNDO tar bort tagningen (filen ligger kvar). En fil som
  inte går att läsa: som stock.

## Steg 50: DJ EQ borttagen

- `dj_m4.c`, `dj_m7.c`, `dj_eq.h`, `dj4.ld`, `dj7.ld` och deras tester är borta.
  Krokarna går direkt till nästa led igen, som före DJ EQ: parameterdefinitioner
  → `pc_defs_hook`, standardvärden → `sat_default` / `gate_default`, TRACK-knappar
  → `synth_track_button_action` / `synth_track_b_action`, kodaren → `gate_turn`,
  knappändringar → `insert_track_local` / `insert_track_bind`, scensidan →
  `pc_page_rows` / `pc_knob`, ritkollen → `cue_ui_tick`, M7: `dly_construct` och
  `gate_process`. EQ-knappens, LED:ens och B:s krokar är borta (stock).
- Fria: M4 0x0808C000 (8 KB), M7 0x080B4000 (16 KB), SDRAM-blocket, backup-SRAM
  0x110, 0x1d0, 0xc40–0xcbf. Parameter-id 0x18d–0x19b är lediga.
- Scener tar inte längre DJ-id:n. FLTR-insertens DJ-filter är kvar.

## Steg 51: rapporter från steg 49

- **In use** är en ruta i stället för text på File-knappen (`b_notice`): stockens
  Delete-fråga med texten "Used by N clips" (en fil) eller "N files in use" (märkta).
  Båda svaren stänger bara rutan: Ja skickas vidare som Nej (`info`). Clean utan
  något att ta bort säger "No unused files" på samma sätt.
- **START och END på ett repeat-klipp**: START–END är det första varvet, och det
  är det som repeteras. Först flyttas fasen in i `trackofs` och varvet kortas till
  det som syns. Sedan ändrar END varvets längd och START dess början (ljudet
  ligger kvar), och antalet varv (REPEAT) är detsamma. Förut drog REPEAT ut det
  första varvet till hela loopen igen. LAP (SET) behåller klippets slut.
- **ZOOM i klippvyn**: 25 fasta bredder, från 256 takter ner till en sextondel i
  steg om 3/4 och 2/3 (`cv_span`). Vyn öppnar på den smalaste där klippet får
  plats. Ratten är vänd så att den går som tidslinjens. Klippet hålls i mitten när
  det får plats, annars kanten som vreds sist (för END på ett repeat-klipp: varvets slut).
- **Klippet vid markören** på det valda spåret lyser alltid (det B öppnar och
  <CLP> menar). `glow` är borttaget. CUT och COPY tar fortfarande IN–OUT.
- **REPEAT accelererar** som de andra rattarna i klippvyn; bara ZOOM går ett steg i taget.
- **Bounce** säger varför det inte gick: No file, Not WAV, Format (olika
  samplingstakt eller format), Read err, Too long, Card err (`mix_why`).
- **LOOP under inspelning**: stock låser EDIT-sidan medan den spelar in (+0x4537,
  från transportblocket). LOOP släpps igenom så att loopen går att stänga av.

## Steg 52: rapporter från steg 51

- **Sökväg till filerna**: Bounce och Add öppnade `.\01-1-00003.wav`, men på
  M4 utgår FatFs från kortets rot. Stock bygger `Projects\<projekt>\<fil>`
  (0x0811f0e0 och 0x08122458), och så gör nu `card_path` i wav4. Det var därför
  Bounce sa "No file" på boxen. Tagningarna behåller sina relativa namn.
- **Frågerutan**: stock stänger den med händelse 293 (0x081297ae), inte 302. Därför
  krävdes två tryck på OK. Svaren går nu till 293 när Ja inte ska göra något.
- **Remove och Delete på en fil som spelar** frågar nu, till exempel "Del file+2 clips?"
  eller "Remove 3 files+5 clips?". Ja tar filen med alla tagningar som spelar den
  (`marks_whole`; Delete genom `clip_del` med `INFO_DELETE`), Nej gör ingenting.
  Remove kan ångras med UNDO, Delete tar bort filen från kortet.
- **Bounce** visar hur det slutade i rutan ("Bounce: No file", "Nothing to bounce",
  "Bounce: Stopped"). File-knappen visar bara hur långt den har kommit.
- **LAP är borttagen** från klippvyn: START–END och REPEAT gör samma sak. Ratten
  nere till vänster på sida 2 är ledig.

## Steg 53: synten borta

- **Synthspåren är helt borttagna**: M7-motorn (Plaits VA och Cluster, `vendor/mutable/`),
  syntsidorna på TRACK, B-menyn, inställningarna 0x1bf–0x1d4 och 0x1d7–0x1dd,
  MIDI-learn-intervallen och CC-kurvorna, Input None-ersättaren (`synth_send`)
  och omsändningen efter start.
- **Stock igen**: TRACK-knappens krokar (0x08123af4, 0x08123b00, 0x08123a12 och
  0x08123a98), Sidechain-menyns krokar (0x08128e8c, 0x0814b4ac och 0x08128fbe),
  inställningsåterställningen (0x081202c0), alla värdesändningar (bl 0x08108784)
  och M7:s spårkälla (konstruktor, allokering och destruktorer).
- **FX duck via MIDI** räknar noter som förut. Kroken 0x0804f5dc går nu till
  `duck_midi_dispatch` i duck7, sedan vidare till stockens MIDI-karta.
- **Inserts**: knappen GAIN blir INSRT som förut (`ins_button_restore`).
  A-cykeln är Normal, Inserts och tredje sidan.
- Parameterutrymmet 112 är kvar eftersom Main har 68 (stockgränsen). Spåren har nu 59.
- Med i bygget: REPEAT i klippvyn går ett varv per steg (ingen acceleration).

## Steg 58: klippvyn i tre grupper

- Tolv platser i tre grupper: START REPEAT END ZOOM | MOVE SNAP SOUND – | REV SOLO – –.
  Platserna FADE IN/OUT och GAIN fylls senare.
- MOVE ritas som pilar, där den som vreds lyser i 400 ms. SNAP ställer stockens SNAP_ID.
- REV byter bara detta klipp mellan filen och `<namn>-REV<n>.wav`, speglat (rev_swap). En
  befintlig REV-fil används direkt, annars görs den först som File → Reverse, för klippet ensamt.
- SOLO: steg 60 gör den till spårets eget solo (C_SOLO, som mixerns SOLO). Den stannar kvar
  när klippvyn stängs.

## Steg 60: SNAP, REV, SOLO, knappar, COPY/PASTE med fades

- SNAP lagras nu Off, 1/16, 1/8, 1/4, Bar (kortast till vänster). Ratten i klippvyn: höger
  grövre. SNAP-knappen på EDIT stegar Off → 1/16 → … → Bar → Off. Standard är Bar (SNAP_BAR 4).
- REV och SOLO är stockens knappar (BUTTON_CTOR, som på EDIT och FX-sidan) i cellerna för ratt
  8 och 9. Deras rattwidgetar länkas inte där. clip_tick (cv_buttons) tänder dem; REV visar
  procent medan filen görs. EDIT_BUTTONS är 17 (EB_REV, EB_SOLO).
- REV gick inte att slå av på lådan: när REV-filen gjorts pekade klippvyn kvar på den gamla,
  nu tysta tagningen. reverse_put flyttar nu vyn till den nya tagningen.
- COPY och PASTE tar med fades (FADE.md).

## Steg 57: Reverse i File-menyn

- **File → Reverse**: filen på den valda raden läses baklänges till en ny fil,
  `<namn>-REV<n>.wav`. Den får samma format som originalet, alltså bitar, kanaler och
  samplingsfrekvens, med stockens huvud på 512 byte (wav_m4.c, `rev_step`). Den görs ett
  block i taget, som bounce.
- Alla tagningar som spelar filen byter till den nya, speglad på samma plats. Det som
  spelade ofs..ofs+n av en fil med längden F spelar nu F-ofs-n..F-ofs, så varje klipp
  låter baklänges där det ligger. Ett varv speglas på samma sätt. De gamla tagningarna
  stängs av och kommer tillbaka med en UNDO. Originalfilen ligger kvar.

## Steg 56: egen rattgrafik i stockens storlek

- Lyssningen i klippvyn (steg 54) är borttagen. Du lyssnar med vanliga PLAY.
- Rattarna ritas exakt som stockens lilla ratt (0x0812808c): bilden börjar 18 px ovanför
  cellens mitt, och visaren är en linje från 4 till 14 px runt mitten plus 4 px.
- SOUND: den gula linjen för filens början är borttagen. I stället går en remsa längs klippets
  nederkant. Hela filen är grå, och den del som spelas är gul.
- Klippvyn ritar rattarna själv igen, med namn ovanför och värde under samtidigt, i litet
  typsnitt. Rattbilden är stockens lilla (28×24, 0x0814b3d4), samma som på TRACK-sidan.
  Rattarna sitter i fyra kolumner om 48 px mitt under tidslinjen, och ramen sluter tätt
  om gruppen.
- Stockens rattobjekt finns kvar på samma ställen för tryck och drag. De har en egen kopia
  av vtabellen där ritfunktionen inte gör något, och clip_tick ställer tillbaka dem i
  mitten efter ett drag.

## Steg 55: stockens rattobjekt i klippvyn

- Klippvyns rattar är nu stockens egna rattobjekt, samma som TRACK-sidan använder
  (konstruktor 0x08127198, 0x3d0 byte, placeras med 0x08127f88). De ritas med samma
  bildstorlek och samma typsnitt som stock. Steg 54 ritade en egen kopia i den stora
  storleken med eget typsnitt.
- EDIT-sidan bygger 8 rattar och länkar dem bara på sida 3. `clip_view_knobs` (clip4)
  skriver in värdet som en ring på 0..1000 och texten: namnet, eller värdet i 1 s
  efter en vridning, som stock gör. Tidslinjen ritar bara ramen runt gruppen.
- Ratt q skickar id 0xff00+q. Ett tryck (0x16a) flyttar ramen till dess grupp, och ett drag
  (0x6e, nytt värde på +16) vrider den ett steg åt det hållet. Steget har ingen acceleration.
- Snap är symmetrisk. På väg från andra änden tar `away()` det grövsta av g, g/2, g/4 … som
  punkten ligger på, alltså samma steg som `within()` tog dit.
- Bounce kör 40 ms per varv igen. Med 250 ms (steg 54) kraschade boxen med ALL.
- EDIT-koden fick ett tredje område i tomt flash på 0x080C8000 (synthens fram till
  steg 53).

## Steg 54: klippvyn som stock, lyssning, snabbare bounce

- **Klippvyn** ser ut som stockens TRACK-sida. Alla rattar syns i ett fönster i fyra
  kolumner och två rader, och de ritas med stockens rattbild (0x0814af9c) och visare
  i temats rattfärg. A flyttar ramen mellan vänster grupp (START, REPEAT, END, ZOOM)
  och höger grupp (MOVE, SOUND). Knapparna SET, <, >, SNAP, UNDO och REDO och hela
  knappraden är borta. Rattarna har nu hela höjden under tidslinjen. En annan tagning
  väljs genom att trycka på den.
- **Lyssna**: när START eller SOUND har stått still i 400 ms och transporten står,
  spelas klippet från början i 1,5 s med PLAY-tangentens kommando (0x7a). Sedan kommer
  STOP (0x79), och markören går tillbaka till klippets början. En vridning under
  lyssningen stoppar den. Alla spår hörs.
- **SOUND syns**: en gul linje med flagga visar var klippets fil börjar på tidslinjen.
  När ljudet flyttas i klippet flyttas linjen.
- **Bounce**: varje varv får 250 ms i stället för 40, så det går snabbare och skärmen
  blir trögare så länge det pågår.

## Steg 64: två grupper, knappfält

- CV_GROUPS 2, CLIP_KNOBS 8: grupp 1 START REPEAT END ZOOM, grupp 2 MOVE SOUND FADE IN FADE OUT.
- Tredje fältet (kolumn 5–6 av CV_COLS 6) har bara stockknappar: B_PREV, B_NEXT (CV_NEXT),
  B_REV, B_SOLO (CV_REV, CV_SOLO = CV_KNOB+4/+5) och B_SNAP. SNAP-ratten är borta.
- Tidslinjens spårpluppar ritas också i klippvyn. Rattfältets bakgrund är palettplats 2
  (stockens panel, 0x08138658) i stället för 14 (svart).
- B-sidan: hörd nu (B_HEARD) är palettplats 5, cyan, som det markerade klippet.

## SLIP (steg 97)
SLIP visar bara hur mycket ljudet är förskjutet inuti klippet. Nytt klippfält `0x8a` `trackslip` (ticks, bit 29 = negativt; 0 i gamla projekt). Bara SLIP-ratten ändrar det (lika mycket som startpunkten i filen flyttas); START, END och MOVE lämnar det. Ratten står i mitten vid 0 och visar `0`, `+1/16`, `-2 BEATS` osv; vridningen stannar vid 0 på vägen, dubbeltryck går tillbaka till 0. Det gula strecket (steg 82, platsen där det spelades in) är borta. Fältet följer med vid UNDO/REDO, SPLIT, COPY/PASTE och när en inspelning blir klipp. Tagningarna har plats för 10 fält (de tre start-platserna). SPLIT och PASTE ligger i en fjärde kodyta 0x0808C000 (noll i stock, 0x0808A0D0–0x080E0000).

## SLIP (steg 109)
Rikard: START och END framflyttade och SLIP lika mycket tillbaka blir samma som MOVE, då ska SLIP visa ursprungsläget. SLIP visar nu hur långt in i inspelningen klippets START ligger: `0` = inspelningens början spelas vid START, annars `+1/16`, `+2 BEATS` osv. Ratten står till vänster vid 0, till höger vid inspelningens slut (minus klippets längd). START flyttad ensam visar alltså `+` (ljudet låg kvar); MOVE ändrar inte SLIP. Dubbeltryck: tillbaka till 0. Fältet `0x8a` från steg 97 ändras inte längre (finns kvar för gamla projekt).

## Steg 113: Mark borta
Rikard behöver inte Mark. File-menyn: Add, Remove, Rename, Delete, Clean, Bounce, Reverse. Remove och Delete gäller den valda filen (med frågan om dess klipp), Clean alla oanvända. Markeringarna finns kvar internt för Remove, Delete och Clean; fälten `mark_on` och `mark_knob` heter nu `spare_m`.

## Steg 114: Bounce, Reverse och REV borta, MUTE i klippvyn
Rikard 2026-12-23: Bounce behövs inte, masterinspelningen (13-Main till spåret, steg 95) gör samma sak. REV i klippvyn gav tyst ljud på lådan, och File → Reverse behövs inte.

- Borta: File → Bounce och File → Reverse, klippvyns REV, hela filskrivaren (`wav_m4.c` läser nu bara filens längd åt File → Add, `wav_mix.h` heter `wav_ticks.h`) och filjobben på PcmThread (`sd_m4.c` har bara `wav_ticks` kvar). UNDO-posten för spårets volym och pan (`CLIP_LEVEL`) finns inte längre.
- File-menyn: Add, Remove, Rename, Delete, Clean.
- **MUTE** på REV:s plats i klippvyn. Bit 30 i `trackfade` (`CLIP_MUTE`) betyder att klippet ligger kvar men inte spelas: `clip_list` hoppar över det, och spåret går då genom klipplistan. Klippet ritas grått i timelinen och i klippvyn, på samma sätt som ett mutat spår.
  - MUTE fungerar även medan transporten går, men inte under inspelning.
  - Det blir ett UNDO-steg.
  - SPLIT, COPY och PASTE behåller muten. FADE-ratten nollar den inte.

## Steg 116: SOLO borta ur klippvyn
Rikard 2026-12-23: MUTE (klippet) bredvid SOLO (hela spåret) lurade, och orden gick nästan ihop. SOLO är borta ur klippvyn (solo finns i mixern), och MUTE har fått båda knapparnas plats. EDIT-sidan har 16 knappar (`EDIT_BUTTONS`).

## Steg 117: Add vid markören, även utanför projektet
Rikard: Add lade klippet i början. `card_path` lade alla namn i projektmappen, men stock sparar en fil utanför projektet (vald i Add-bläddraren) med sökväg från kortets rot, så `wav_ticks` hittade den inte och `clip_added` gav upp (stockens 0). Nu: bara `.\\namn` läggs i projektmappen, andra namn används som de är. Går filen inte att läsa läggs tagningen ändå vid markören, med den längd stock gav.
