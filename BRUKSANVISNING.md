# Bruksanvisning: bluebox:studio 1.0

**bluebox:studio**, av Riko Mods, är en fri och inofficiell modd till
1010music bluebox desktop (firmware 1.5.2). Den bygger på **Cobalt** 1.3 av
sbsmnt och har inget samband med 1010music. Den här bruksanvisningen går
igenom allt som skiljer sig från originalet, alltså stock:

- **Del 1** beskriver det som är nytt i den här modden: EDIT och tidslinjen,
  klippen, inspelningen, ducking, extern insert, MIDI-styrning med mera.
- **Del 2** beskriver det som kommer från Cobalt. Allt där är **Cobalts
  arbete**, inte den här moddens. Cobalts egen manual (engelska) finns i
  `MANUAL.md`.

Gäller bluebox:studio 1.0 (steg 141).

---

# Del 1: den här modden

## 1. Innan du börjar

- **Ström:** använd en adapter på minst 3 A. Med en 2,5 A-adapter kan lådan
  pipa digitalt och starta om när många spår spelar.
- **SD-kort:** använd ett snabbt kort (A2). Ett långsamt kort ger pip och
  tappat ljud vid inspelning.
- **Installera:** sätt lådan i Disk Mode, kopiera `BLUEBOX.BIN` till kortet,
  mata ut, slå av strömmen och håll A medan du slår på den.
- **Kontrollera versionen:** startskärmen visar `1.5.2 Studio 1.0`, och
  mittenfältet överst i TOOLS visar `STUD 1.0`.

## 2. EDIT-sidan

EDIT har två sidor med knappar under tidslinjen. **A** byter sida och
**B** går runt: tidslinjen, automationen (avsnitt 8) och klippvyn (avsnitt 4).
Tryck EDIT en gång till för fillistan (avsnitt 5).

```
 båda sidorna   [ IN  ][<CLP>][ OUT ][ BAR  ]
 1 inspelning   [PUNCH][ LOOP][ UNDO][ REDO ]
                [ <  ][ S  ][ M  ][ >  ][ AUTO ]
 2 redigering   [ ALL ][ RIPL][ UNDO][ REDO ]
                [SPLIT][ COPY][ CUT ][PASTE ]
```

**Översta raden (båda sidorna)**
- **IN** och **OUT:** tryck för att sätta punkten vid markören, på
  SNAP-rutnätet. Står markören redan där tas punkten bort. Två snabba tryck
  öppnar rutan där du skriver in en tid.
- **<CLP>:** sätter IN och OUT exakt runt klippet vid markören på valt spår.
- **BAR:** SNAP, alltså rutnätet för markören, IN, OUT och redigering. Tryck
  för att stega Off → 1/16 → 1/8 → 1/4 → Bar.

**Sida 1: inspelning och platser**
- **PUNCH** och **LOOP:** se avsnitt 6. Båda använder IN och OUT.
- **S** (START): stockens Play From, alltså platsen där uppspelningen börjar.
  Tryck för att sätta den vid markören. Två snabba tryck ger tidsrutan.
- **M:** sätter en marker vid markören, eller tar bort den som står där.
  Högst 8 per projekt.
- **<** och **>:** hoppar till föregående eller nästa marker (eller START).
  Under uppspelning sker hoppet vid nästa taktgräns, till samma ställe i
  takten, så att takten och MIDI-klockan löper vidare.

**Sida 2: redigering** (gäller valt spår och området IN–OUT)
- **SPLIT:** delar klippet vid markören.
- **COPY**, **CUT** och **PASTE:** kopierar eller klipper ut området IN–OUT
  och klistrar in vid markören. CUT och sedan PASTE flyttar alltså.
- **PASTE flera gånger:** varje nytt tryck lägger nästa kopia direkt efter
  den förra. Kopiera fyra takter och tryck tre gånger, så har du tolv.
  Markören följer med och står vid slutet av den senaste kopian. UNDO tar
  bort en i taget och flyttar tillbaka markören. Flyttar du markören själv
  börjar det om där.
- **ALL:** redigeringen gäller alla spår på en gång. PASTE lägger då
  bitarna på sina egna spår.
- **RIPL:** CUT drar ihop luckan, så att det som kommer efter flyttas bakåt.
  PASTE skjuter det som kommer efter framåt. Med ALL följer markers och
  START med.

**UNDO** och **REDO** finns på båda sidorna. De ångrar redigeringar och
inspelningar: en tagning blir avstängd men filen finns kvar. Upp till 1024
steg.

**Rattarna på EDIT**

| Ratt | Gör |
|---|---|
| Övre vänster | Zoom: hela låten, 64, 32, 16, 8, 4 takter. Bredden visas en stund i tidslinjen |
| Nedre vänster | Markören, i SNAP-steg. Snabb vridning tar större steg |
| Övre höger | Valt spår (samma som mixerns val) |
| Nedre höger | Hoppar markören till nästa punkt: låtens början, START, IN, OUT, markers och klippkanter på valt spår |

Ett tryck på en spårrad i tidslinjen väljer också spåret.

## 3. Tidslinjen

- **IN–OUT:** området mellan IN och OUT har ett band i överkant och linjer
  vid IN och OUT. Linjerna är cyan när LOOP är på, röda när PUNCH är på och
  annars grå. Med båda på är linjerna cyan och bandet rött.
- **Blinkande PUNCH-linjer:** inspelningen väntar på nästa varv i loopen.
- **Rutnät:** slag, takter och grupper av takter, efter zoomen.
- **Markers:** små gula flaggor med nummer i överkant.
- **SNAP:** visas nere till höger.
- **Spåren:** en ruta till vänster om varje rad. Valt spår har en bred vit
  ruta och en tunn linje längs raden. Armade spår är röda, mutade gråa.
  Längst ner till vänster sitter mastern, som också visar armad eller
  mutad.
- **Klippen:**
  - Klippet vid markören på valt spår är markerat.
  - Vartannat varv av ett upprepat klipp är mörkare.
  - Fades ritas som linjer.
  - Mutade klipp och klipp på mutade spår är gråa.
- **Inspelning:** det som spelas in ritas i rött medan det pågår.

## 4. Klippen

Klippen är **pekare** in i inspelningarna. När du klipper, kortar,
flyttar eller upprepar skrivs ingen ny fil, och själva inspelningen ändras
aldrig. Klippet minns bara var i filen det börjar, hur långt det är och hur
det upprepas. Därför går allt att ångra, och originalet finns alltid kvar.

**Klippvyn:** tryck två gånger snabbt på klippet, eller ställ markören på det
och tryck **B** två gånger (automationen kommer emellan). B igen går tillbaka. Rattarna har två grupper, och **A** byter mellan dem:

| Grupp | Övre vänster | Nedre vänster | Övre höger | Nedre höger |
|---|---|---|---|---|
| 1 | START (klippets början) | REPEAT (antal varv) | END (klippets slut) | ZOOM |
| 2 | MOVE (flyttar hela klippet) | SLIP (ljudet inuti klippet) | FADE IN | FADE OUT |

- **SLIP** visar hur långt in i inspelningen klippets början ligger: `0`
  betyder att inspelningens början spelas vid START.
- **Dubbeltryck** på en ratt på skärmen ställer tillbaka den, till exempel
  SLIP till 0, REPEAT till ett varv och FADE av.
- Rattarna går också att dra på skärmen.
- Knapparna till höger:
  - **<** och **>** byter till föregående eller nästa klipp.
  - **SNAP** ställer rutnätet.
  - **MUTE** tystar bara det här klippet. Det ligger kvar, grått, och kan
    slås på igen, även medan du spelar.
- Ett tryck på ett annat klipp i vyn väljer det.
- Ett klipp som växer över ett annat ligger överst. Det undre finns kvar
  under, tills du lämnar vyn. Då tas det täckta bort, i samma UNDO-steg.

Klippvyn fungerar när transporten står still, utom MUTE.

## 5. Fillistan (B-sidan)

Tryck EDIT en gång till. Listan visar en rad per fil och spår, med filens
riktiga namn, till exempel `01-1-00003` eller `13-Main-00001`.

- Bredvid namnet står hur många klipp som spelar filen, till exempel
  `2 CLIPS`, eller `UNUSED` i grått.
- Det som hörs just nu är cyan.
- **File-menyn:**
  - **Add:** lägger en WAV-fil vid markören, lika lång som filen.
  - **Remove:** tar bort filen ur projektet. Filen ligger kvar på kortet.
  - **Rename:** byter namn på filen.
  - **Delete:** raderar filen från kortet.
  - **Clean:** tar bort alla filer som inget klipp använder.

  Remove och Delete fungerar bara på filer som inget klipp spelar.

## 6. Spela in

### Rec Source

SETTINGS → **Rec Source** bestämmer vad en tagning innehåller. Valet gäller
hela projektet, så välj det innan du spelar in.

| Rec Source | Spelas in | Uppspelningen av tagningen |
|---|---|---|
| Pre Fader (stock) | Ingången, rå | går genom spårets EQ, insert, gate och kompressor |
| Post Fader (stock) | Ingången efter EQ, insert, gate, kompressor och volym | går genom dem en gång till |
| **Post Bypass** (nytt, rekommenderas) | Ingången efter EQ, insert, gate, kompressor, extern insert och volym, men utan pan | går förbi EQ, insert, gate och kompressor, så inget hörs två gånger |

Med **Post Bypass** gör du så här:
1. Ställ in ljudet medan du lyssnar på ingången.
2. Spela in.
3. Ställ fadern på 0 dB. Då låter tagningen som när du spelade in, och volym
   och pan kan mixas fritt efteråt.

Att tänka på:
- FX1 och FX2 spelas aldrig in, i inget av lägena.
- Byter du Rec Source mitt i ett projekt ändras alla tagningar.

### Ingång, arm och lyssning

- På TRACK trycker du B för att välja ingång. En monoingång hörs i båda
  öronen.
- **Armat spår:** du hör ingången, inte det som redan är inspelat. Det gäller
  stillastående, under uppspelning och, med punch, inom punch-fönstret.
- **Avarmat spår:** du hör tagningarna.
- **Hear Inputs** (TOOLS → User Settings) bestämmer när ingångarna hörs:
  - **Auto** (standard, som stock): ett spår utan tagning att spela släpper
    igenom sin ingång, även oarmat. Det gäller när låten står still, efter
    spårets sista tagning och på tomma spår.
  - **Armed:** ingången hörs bara på armade spår, även när låten står still
    eller tidslinjen är slut.
- **Auto Disarm** (TOOLS → User Settings): med **On** avarmas alla spår när
  en inspelning slutar. **Off** är standard.

### Inspelning, punch och loop

- **Rakt:** arma spåret, tryck REC och PLAY, och Stop när du är klar. Varje
  tagning blir en fil i fillistan.
- **Punch:**
  1. Sätt IN och OUT och slå på PUNCH.
  2. Starta före IN med REC på.

  Inspelningen börjar vid IN och slutar av sig själv vid OUT. Låten spelar
  vidare.
- **Loop:**
  1. Slå på LOOP och PUNCH.
  2. Tryck REC.
     - Före IN: inspelningen börjar vid IN.
     - Mitt i loopen: PUNCH-linjerna blinkar, och inspelningen börjar vid
       nästa varv.
  3. Ett varv spelas in, sedan spelar loopen vidare. Den nya tagningen hörs
     från nästa takt. Arm står kvar, om inte Auto Disarm är på.
- Den gamla tagningen finns kvar under den nya. Ångra med UNDO, eller ta
  bort filer i fillistan.
- Utan PUNCH spelar REC in allt tills Stop, som i stock.

### Spela in mastern

Du kan spela in det du hör, alltså hela mixen med FX1 och FX2, och lägga
tillbaka det på ett spår. Så kan du slå ihop spår eller bränna in effekter.

1. Välj det spår som tagningen ska hamna på.
2. Arma mastern och spela in, gärna med solo på de spår du vill ha med.
3. Tagningen heter `13-Main-…`. Den hamnar på spåret du valde, på samma tid
   som den spelades in, men är inte aktiv.
4. Slå på den i fillistan, och muta eller ta bort de spår den ersätter.

### Om något låter fel

- **Pip eller omstart:** byt till en adapter på 3 A och ett A2-kort.
- **ERROR och en siffra vid räknaren:** kortet hann inte skriva allt, och
  ljud har tappats. Spela in igen.
- **Tyst spår efter en tagning:** står spåret armat hör du ingången. Avarma
  det.
- **Ingången hörs inte:** står Hear Inputs på Armed måste spåret vara armat.
- **Brus eller brum från maskinerna:** se Gate Learn i avsnitt 13.

## 7. Extern insert på Out 2

En hårdvarueffekt kan kopplas in på ett spår: ljudet går ut på Out 2,
genom effekten och tillbaka in på en ingång. Inställningarna finns på
huvudkanalens inställningssida under **OUT2 Mode**:

- **OUT2 Insert:** spåret (Off, Track 1–12).
- **OUT2 Ins Pos:**
  - **Input** (standard): effekten ligger på ingången. Den hörs medan du
    lyssnar och **spelas in**, och tagningen spelas sedan upp utan den.
  - **Track:** effekten ligger på hela spåret, tagningar inräknade.
- **OUT2 Return:** ingången som effekten kommer tillbaka på. Den måste stämma
  med kabeln, annars hörs effekten genom ett annat spår (In6 är standard).
- **OUT2 Mode Mono** ger två monoinserts: OUT2 på Out 2 vänster och OUT3 på
  Out 2 höger. Båda kan komma tillbaka på ett ingångspar, In6L och In6R.

Med Ins Pos Input bestämmer returen vad ett monospår spelar in:
- ett par (In6) ger en stereotagning
- In6L, In6R eller In6 L+R ger en monotagning

Ett stereospår spelar alltid in i stereo.

Medan en insert är på visar de sends den ersätter **INS**, och returen går
inte att välja i ingångsväljaren. OUT2/OUT3-volymen styr nivån in i
effekten. Clk Out på samma sida går före insert. Insertens inställningar går
inte att ändra medan du spelar in.

## 8. Automation

Spelar in upp till fyra rattar per spår medan låten går, och spelar upp dem
igen. Level finns alltid med, Pan går att byta och två är lediga.

**AUTO** sitter på EDIT, sida 1, och i automationsvyn. Den går också att lära in
på en MIDI-knapp: MIDI Controls, **Auto**. Varje tryck går ett steg:

| AUTO | Gör |
|---|---|
| **READ** (turkos, efter start och laddning) | Automationen spelas. En ratt du rör är din till Stop, men inget skrivs |
| **WRITE** (röd) | Som READ, men ratten du rör skrivs från den stunden till Stop, över det gamla. Rattar du inte rör spelar vidare |
| **OFF** (grå) | Automationen spelas inte |

- I en loop slutar skrivningen när loopen börjar om. Rör igen för att fortsätta.
- Vrider du i WRITE medan låten står still skrivs det från Play.
- Ratten, skärmen och en mappad MIDI-CC räknas lika. Det gör också en scen som
  ändrar värdet.
- Ett spår med automation har små prickar på sin rad i tidslinjen.
- Level-automationen är fadern, så tagningar i Post Fader och Post Bypass
  spelas in med den.

**Automationsvyn:** tryck **B** på EDIT. Den visar det valda spåret.

```
 [LEVEL][ PAN ][ ... ][ ... ]     de fyra rutorna, ovanför kurvan
 [ IN  ][<CLP>][ OUT ][ BAR ]
 [COPY ][PASTE][ DRW ][ UNDO][ CLR ]
 [  <  ][  S  ][  M  ][  >  ][ AUTO]
```

- **Tryck på en ruta** för att välja kurvan. Strecket är gult när det finns
  automation och rött medan den skrivs.
- **Tryck igen, eller på en ledig ruta: LEARN.** Rutan blinkar. Vrid på ratten
  som ska dit, på vilken sida som helst eller på kontrollern. Det går med Pan,
  FX1, FX2, CUE, OUT2, OUT3, Gain, Comp, Gate, EQ-banden och insertens rattar.
  Levels ruta är fast.
- **DRW:** rita kurvan med fingret. Drar du i linjalen flyttas markören.
- **CLR:** tömmer kurvan mellan IN och OUT, eller hela om de inte är satta. Två
  snabba tryck tömmer alla fyra.
- **COPY** tar kurvan mellan IN och OUT och **PASTE** lägger den vid markören,
  även på en annan ratt eller ett annat spår. Tryck PASTE igen för en till
  direkt efter. Markören följer med till kopians slut. Medan låten spelar står
  den kvar, men kopiorna läggs ändå på rad.
- **UNDO** ångrar den senaste ändringen här, en gång till tar tillbaka den.
- Rattarna är samma som på tidslinjen.

**Med klippen:** COPY, CUT, PASTE, RIPL och MOVE tar med automationen, och UNDO
och REDO likaså.

## 9. LFO

Fyra LFO:er, var och en på valfri parameter som automationen kan ha. Tryck
**A** på MAIN för sidan. A eller B går tillbaka. (Håll A i 2 s sparar
fortfarande en scen.)

- **De fyra rutorna** överst visar vad varje LFO styr, med ett turkost streck
  när den är på. Tryck för att välja.
- **LEARN:** tryck igen på den valda, eller på en ledig. Rutan blinkar. Vrid på
  ratten som LFO:n ska styra, eller välj TRACK och TARGET med de två vänstra
  rattarna.

| Kontroll | Gör |
|---|---|
| RATE | 1/32 till 16 takter, även trioler. Med FREE 0,02 till 20 Hz |
| DEPTH | Hur mycket den rör |
| SHAPE | Sine, Triangle, Fall, Rise, Square, Random |
| PHASE | Var i vågen den börjar, 0–360° |
| ON | Av behåller inställningarna |
| CLEAR | Gör LFO:n ledig. En gång till direkt tar tillbaka den |
| SYNC / FREE | I takt med låtens position, eller fritt |
| RETRIG | Varje Play startar vågen från början. Släckt i SYNC följer den låtens position |
| COPY / PASTE | Kopierar vågen till en annan LFO, som behåller sitt mål |

- Level går neråt från fadern, aldrig över, och kommer inte med i tagningar.
  Andra parametrar svänger kring rattens läge.
- Vrider du ratten, eller automatiserar den, flyttas mitten.
- Sparas i projektet.

## 10. Ducking av FX1 och FX2

FX1 (delay) och FX2 (reverb) kan duckas, alltså sänkas när något slår an,
och sedan svälla tillbaka. Duckningen ligger efter effekten, så svansarna
fortsätter under.

- **SIDE CHAIN** på FX1:s och FX2:s sidor slår på och av den.
- Sidorna **FX1 Duck** och **FX2 Duck** kommer efter XY när du trycker FX:
  FX1 → FX2 → XY → FX1 Duck → FX2 Duck. De ser ut som spårens Sidechain:
  kurvan, **A** för listan med alla värden och **B** för av och på.
- Triggern är ett spår (dess ingångsnivå), klockan (medan låten spelar) eller
  en MIDI-not.
- Depth, Attack (0–20 ms), Hold och Release (0–500 ms) fungerar som på ett
  spår. Ett spår som trigger har också en tröskel.
- Till skillnad från spårens duck hålls effekten nere så länge spåret ligger
  över tröskeln.
- På Warp och Ducked sitter SIDE CHAIN där PITCH-knappen satt. Vrid på Pitch för
  att slå på den, 0 är av.

Inställningarna sparas i projektet och i scener, och kan läras in med MIDI.

## 11. MIDI-styrning

### MIDI Controls

TOOLS → MIDI Settings → **MIDI Controls**. Här styr du transport, spårval,
loop, markers och redigering från en MIDI-kontroller, till exempel en
nanoKONTROL2. Inställningen är global, så kontrollern lärs in en gång.

- **Ctrl Ch:** kanalen för alla kontroller (All, None eller 1–16).
- **Raderna:**
  - Play, Stop, Rec
  - Track − / +, Select 1–12
  - Loop, Punch, Metronome, Auto (automationen: READ, WRITE, OFF)
  - Marker − / +, Set Marker
  - Rewind och Forward: håll knappen för att spola
  - Mute / Solo / Arm för valt spår
  - Undo, Redo, Split, Copy, Paste
  - To Start / To IN / To OUT, Set IN / Set OUT
  - Zoom − / +
  - Scene − / +, Save Scene
  - MAIN / TRACK / FX / EDIT, Clip View
- **Lära in:** välj raden, tryck **Learn** och tryck på knappen på
  kontrollern.
- **Select 1–12:** tryck Learn och sedan knapparna för spår 1, 2, 3 och så
  vidare i tur och ordning.
- **Lampor:** med **CC Echo** On och Map CC Sync på USB tänds kontrollerns
  lampor: valt spår, Play, Rec, Loop, Punch, Metronome och Mute / Solo /
  Arm. Knapparna lyser också medan du håller in dem. På en nanoKONTROL2
  måste LED Mode vara External (Korg Kontrol Editor). På vanliga MIDI-kablar
  (TRS): sätt Map CC Sync på MIDI Out.
- **CC Buttons:** för knappar som är mappade till ett spårs Mute, Solo eller
  Arm. **Toggle**: varje tryck växlar från läget på bluebox. Ställ knapparna
  på Momentary, 0–127. **Value** (förval): 127 är på och 0 är av.

### Övrigt

- **CC Echo** (MIDI Settings): **On** gör att ett inlärt värde som ändras
  skickas direkt, så att kontrollerns lampor följer med.
- **USB Clock** (MIDI Settings): skickar lådans klocka, start och stopp till
  enheten på USB-A, på Port 1 eller Port 2. Off är standard.

## 12. Rattarna i övrigt

- **Dubbeltryck** på en ratt på skärmen ställer tillbaka den till sitt
  utgångsvärde, till exempel 0 dB eller pan i mitten. Det fungerar på
  mixern, TRACK, EQ, FX och OUT.
- **Acceleration:** snabb vridning tar större steg, upp till 6 gånger, som
  i stock. (Cobalt hade begränsat det till 2 gånger.)
- Touch-drag på insert- och Gate-rattarna går som på stockens rattar.

## 13. Gate Learn

Lyssnar på bruset från dina maskiner och ställer varje spårs noise gate
strax över det. TOOLS → **User Settings**, sista raden.

1. Stoppa låten. Ha maskinerna på, men tysta.
2. Tryck på **Gate Learn: Start**. Raden räknar ned 3, 2, 1. Ett tryck under
   nedräkningen avbryter.
3. Raden visar **Undo**. Tryck där om du vill ha tillbaka de gamla värdena. Det
   går bara tills du lämnar sidan.

- Tröskeln hamnar 9 dB över det starkaste bruset. Gaten stänger när ljudet
  faller 6 dB under tröskeln.
- Spår som är tystare än −80 dB eller starkare än −36 dB lämnas orörda.
- Raden visar **Stop Song** om låten spelar, och **No Hum** om det inte fanns
  något att ställa.
- Ett enskilt spår ställer du med Gate-ratten på TRACK.

## 14. Spara och mallen DEFAULT

Ett projekt som heter `DEFAULT` är mallen för nya projekt. PROJ → File →
**New** börjar då med mallens inställningar, ingångar och effekter, men utan
klipp, inspelningar och automationskurvor.

**Göra mallen:**
1. Ladda ett projekt som är inställt som du vill ha det.
2. PROJ → File → **SaveAs Template** och spara.
3. File → **Rename** på det nya projektet, och döp det till `DEFAULT`.

**Spara när DEFAULT är laddat:** tangentbordet kommer upp.
- Skriv ett namn på låten. Den sparas där med sina inspelningar, och mallen är
  orörd (`SONG SAVED, DEFAULT KEPT`).
- Skriv `DEFAULT` om du vill ändra själva mallen (`DEFAULT SAVED`). Gör det
  utan inspelningar i projektet.

**Säkerhetskopia:** Save behåller den förra projektfilen som `.bak` tills den
nya är skriven, och lägger tillbaka den om skrivningen misslyckas.

---

# Del 2: från Cobalt

Allt i den här delen är **Cobalts arbete** (Cobalt 1.3.0), inte den här
moddens. Detaljer finns i Cobalts manual, `MANUAL.md` (engelska).

| Område | Funktion |
|---|---|
| **Insert på varje spår** | En insert per spår efter EQ och gate. På TRACK stegar A till insertens rattar, och **INSRT** slår på den. Grupper: **DRV** (CLIP, SAT, FOLD, WRAP), **FLTR** (LP, BP, HP, DJ, med resonans och envelope) och **SPEC** (frekvensskiftare SHFT/SPRD/RING och resonatorer HARM/CHRD/BELL) |
| **Noise gate** | En gate per spår, med tröskeln på TRACK:s åttonde ratt. Gate Learn (avsnitt 13) ställer alla på en gång |
| **FX1 delaylägen** | Utöver stockens Delay och Tape: Warp, Granular, Ducked, Reverse och de spektrala Stasis, Flux och Spiral (FX1 → B) |
| **FX2 Gazer** | En stor, modulerad shoegaze-reverb med fuzz |
| **Master** | Saturation (Soft och Tape), kompressor- och CPU-mätare |
| **Scener** | 16 per projekt med mixer, insert, FX och BPM. Kan hämtas med Program Change. Snabbspara genom att hålla A i 2 s på MAIN |
| **Phones AUTO cue** | Automatisk cue i hörlurarna (av Milan Wulf) |
| **MIDI** | MIDI Learn på alla Cobalt-kontroller, Map CC Sync för kontroller med LED-ringar, MIDI Out thru, Clock Src och projektbyte med Bank Select |
| **Studio** | Klockpulser på Out 2 (1–24 PPQ) och en rättning av overdub-inspelning |
| **User Settings** | Dim No Input, Track Knob 8 (Gate eller OUT3) och Hide DEFAULT, och mallen `DEFAULT` för nya projekt. Auto Disarm, Hear Inputs och Gate Learn är den här moddens |
| **Utseende** | Teman: 20 färdiga eller egna, i patchern |

**Borttaget ur Cobalt i den här modden:**
- synth-spåren
- DJ EQ med kills (FLTR-insertens DJ-filter finns kvar)

Lådan används som mixer och inspelare för extern utrustning.
