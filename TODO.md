# Att göra (Rikards lista, 2026-12-20)

Senast byggt: steg 119 (`~/bluebox/steg/119-cc-buttons/BLUEBOX.BIN`, innehåller 78–118).

- [x] (steg 119, bekräftad på lådan 2026-12-24) **Två tryck på nanoKONTROL2** för mute/arm efter en ändring på lådan (samma på USB och TRS): nanon i Toggle
      flyttar lampan men inte knappens eget läge. MIDI Settings → **CC Buttons: Toggle**, nanons S/M/R på Momentary 0–127.
- Lampor via TRS (Behringer GO MIDI HOST): Map CC Sync = MIDI Out, CC Echo = On (fungerar, Rikard 2026-12-24).


## Från test 2026-12-21/22
- [x] (steg 91, testa på lådan) **Lådan kraschar** (frysning, digitala pip, sedan svart) när man väljer ingångar, slår kanaler av/på och växlar till MIXER. Kom med steg 86 (84 och 85 kraschar inte). Blocken ligger nu i DTCM i stället för SDRAM-arenan. Steg 91 testat: verkar fixat.
- [x] (steg 92, testa på lådan) FX Duck med Src = klocka duckar inte.
- [x] (steg 92, testa på lådan) Post Bypass: ingången hörs samtidigt som tagningen på samma spår.
- [-] (Rikard 2026-12-31: nästan aldrig, bara med USB inkopplat; släpps) Digitalt pip (0,5–1 s) ibland vid uppspelning från tidslinjen, samma som när USB sätts i/dras ur. Mest direkt efter inspelning (loop/punch) och vid start av uppspelning; CPU-stapeln inte röd. (Rikard 2026-12-29: någon gång ibland, oftast med USB inkopplat.) Steg 93: tagningslistan sparas vid Stop i stället för två gånger under uppspelning. Rikard provar ett snabbare SD-kort.
- [x] (steg 96, testa på lådan) Masterplupp vid tidslinjen: armad röd, mutad ihålig.
- [x] (steg 100, testa på lådan) Ingen blinkning och tomt klipp över loopen när Record trycks mitt i loopen (steg 99 på lådan).
- [x] (steg 103, testa på lådan) Efter en loop-tagning spelades ett varv till med det gamla klippet eller ingången; ingen blinkning när loopen väntar (steg 102 på lådan: arm står kvar och klippet hörs).
- [x] (Rikard 2026-12-23: farten får vara som den är) (steg 110: mixern bekräftad; steg 111: touch en åttondel, testa) **Acceleration på alla rattar** (Rikard 2026-12-23): mixerns volymer, pan, cue, sends m.fl. ska kunna vridas snabbt; Cobalts rattar på TRACK (gate, allt på insert) går för fort med touch. Steg-rattar (få värden) utan acceleration. DJ EQ: inte tillbaka. Kvar (önskemål, inte viktigt): vridning på gate ska kännas exakt som originalets rattar (gate har Cobalts egen acceleration; insertens rattar går redan som originalets).
- [x] (Rikard 2026-12-29: inga fler) **ERROR-räknaren** (stock: inspelat ljud utan ledigt buffertblock, M7 0x805a73c, +0x362c, nollas vid inspelningsstart) visade 7.1k på steg 107 under loop- och vanliga inspelningar efter en lång session. Efter omstart: ingen ERROR, varken vanlig eller loop följd av vanlig (2026-12-23). Rikard håller utkik i daglig användning och rapporterar; vid återkomst: jämför steg 108 mot 106 med samma förlopp.
- [x] Nya loop-tagningen hörs från nästa takt (steg 107, bekräftat på lådan 2026-12-23, inget hack; väntan till nästa takt behålls). Diagnoskoden borttagen i steg 108.
- [x] **Medhörningen följer inte arm direkt** (löst: felaktiga tagningar; fungerar på lådan sedan steg 102) (Rikard 2026-12-22): när arm stängs av hörs ingången ibland en stund till; ska direkt gå tillbaka till det inspelade. Med arm på ska bara ingången höras. Post Fader, arm och plupp släckta, hjälper inte att stoppa. Bara vid ett visst klipp; spola till klippet innan så fungerar det: troligen en felaktig tagning från det för tidiga stoppet (steg 94–100). Ta bort den; steg 101 ska hindra nya.
- [x] (steg 98, testa på lådan) Punch-linjerna röda och blinkande när inspelningen väntar på nästa varv; bandet turkost med loop.
- [x] **Loop + Punch: Record medan loopen spelar stoppar inspelningen direkt** (löst steg 102–107, bekräftat på lådan 2026-12-23) (Rikard 2026-12-22): arm släcks, tomt klipp över loopen, tyst inspelning nästa varv, krasch; även med Auto Disarm Off. Steg 99/101 rättade fel ställe (steg 101 på lådan: samma fel). Orsak: loopen stänger av inspelningen vid REC inuti fönstret och slår på den nästa varv; M4 tog det som ett stopp. (steg 102, testa på lådan) Medhörningen stängs inte av när arm släcks: kolla efter steg 99.
- [x] (steg 97, testa på lådan) SLIP tänkt om: mitten = ingen förskjutning oavsett START/END/MOVE, +/−-värde, ingen gul markör.
- [x] (steg 95, testa på lådan) Masterinspelningen (13-Main) i tagningslistan för spåret man stod på när inspelningen startade, på rätt position och inaktiv.
- [x] Krasch och pip vid tung belastning finns också i originalfirmwaren 1.5.2 med den vanliga 2,5 A-adaptern; med Xiaomi 3 A och kort kabel ingen krasch (2026-12-22). Använd den.
- [x] (steg 94, testa på lådan) Krasch (pip, sedan krasch) vid start av det gamla projektet med 8 stereospår: bara med FX Duck på (Src spår 1 och 3); steg 85 och Duck Off kraschar inte. Pipen fanns redan i 85 (SD-kortet).
## Från test av steg 77 på lådan (2026-12-20)
- [x] (steg 78, testa på lådan) **Bounce kraschar maskinen.** (allvarligast)
- [x] (steg 78, testa på lådan) Bounce med ALL på, markören på ett tomt spår: säger "nothing to bounce" trots data på andra spår.
- [x] (steg 80, testa på lådan) Takträknaren visar som förut, inte tre siffror (steg 67 tar inte på lådan). Måste ha tre.
- [x] Minuter/sekunder: stock visar timmar (%02d:%02d:%02d), så timmarna är kvar (Rikard 2026-12-22).
- [x] (steg 80, testa på lådan: rubrik överst) Duck-sidorna: namnet (FX1/FX2 Duck Src) syns inte på lådan.
- [x] (steg 80, testa på lådan) Spårpluppar: den vita ringen runt valt spår är ful. Bara färgen, och valt spår större.
- [x] (steg 81, testa på lådan: ett steg per 12 pixlar, fortare vid snabb dragning) Klippvyn, dra på skärmen: ingen acceleration märks, går väldigt fort hela tiden.
- [x] (steg 81, testa på lådan; beslutat 2026-12-20: stegen följer SNAP, bra för långa klipp) Klippvyn START/END: inte bundna till takt. START-ratten står på 0 längst till vänster och ökar åt
      höger (bara plus), längst till höger = klippets slut. END tvärtom. Behåll takt/slag som värde.
- [x] (steg 78, testa på lådan: Play skickade fel kommando, Rec skickade aldrig "släppt") **MIDI Controls:** Learn tar emot rätt CC, men kontrollen gör inget sedan (provat med Play). Stockens
      inbyggda learn (arm) fungerar, och lamporna lyser rätt.
- [x] (steg 78, testa på lådan) **PROJ, B-sidan:** dölj Loop, Markers, Snap och Sort (samma värden som EDIT:s knappar, syns bara
      för att listan visar alla transportinställningar). Värdena ska fortfarande sparas i projektet.
- Ändrat: timmar i tidsvisningen får vara kvar om stocken har dem. MIDI Controls: Track -/+ fungerar, Play inte. Rec fungerar men kräver flera tryck.
- [ ] **Störning vid djup bas** (Tanzmaus BD på individual out, monokabel): troligen jordslinga, inte modden. Det mesta
      försvann när T-Resonatorns strömadapter drogs ur; main out är ok. Lägre BD + mer Gain gör det värre (störningen läggs
      på efter källan). En svag rest finns kvar med bara Tanzmaus inkopplad: oklart om den kommer från Tanzmaus, strömmen
      eller bluebox. Inget fel hittat i insertens kod. Åtgärd: isolator på T-Resonatorns kablar.
- [x] (steg 82, testa på lådan: heter SLIP, gult streck) **Klippvyn, SOUND:** svårt att hitta tillbaka till ursprungsläget (märk ut det), och ett tydligare namn.
- [x] (steg 79, testa på lådan: en rad, "Select 1-12") **MIDI Controls: Select Track 1-12** (nanoKONTROL2:s S-knappar), vald lyser och övriga släckta. Steg 83: varje knapp lärs in för sig, CC behöver inte ligga i följd.
- [x] (steg 79, testa på lådan) **MIDI Controls: Cycle (Loop), Rec och Play ska lysa** på nanoKONTROL2 när de är på.
- [x] (steg 82, testa på lådan) **Dubbeltryck på en ratt** ger originalvärdet, överallt utom BPM och START/END/MOVE.
- **Anteckningar:**
  - REC när maskinen står still växlar bara inspelningsberedskap (stocken); PLAY startar.
- OK på lådan: gul räknare borta, fadelinje/FADE OUT (B4), Bounce-texten får plats, mono-ingång i båda
  öronen (C1–3), nanoKONTROL2:s lampor (H). Ej testat: C4, D, E, F, G, I, J.

## Från test av steg 84 på lådan (2026-12-20)
- [x] (steg 86, OK på lådan) **Extern insert gör inget:** spåret går inte ut på Out 2 och ersätts inte av returen. FX-duckingen hade samma fel.
- [x] (steg 85, OK på lådan) **Grå OUT2-rutor ska säga varför:** INS (insertens spår i färg) eller CLK.

- [x] (steg 87, OK på lådan) **Insertens retur går att välja som Source:** In 6 kom in på ett annat spår också. Returen visar
      INS i ingångsväljaren (TRACK B) och går inte att välja. Ett spår som redan har den tystas medan inserten är på.
- [x] (steg 86, OK på lådan) FX1/FX2 Duck med Src = spår fungerar.
- [x] (steg 88, OK på lådan) **FX2 Duck Src visar Off** efter att Depth ändrats (fungerar ändå). Stocken sparade aldrig id 501/502:
      FX2 Duck Src och FX1 Duck Release skickades till ljudet men sparades inte, och var Off/gamla efter omladdning.

## Framtida önskemål
- [-] (överflödigt: spela in mastern, Rikard 2026-12-23) **Bränn in effekter på spår i efterhand:** rendera ett spår med EQ, insert, volym med mera till en ny tagning (som Bounce, men med ljudkedjan).
- [x] (steg 90, testa på lådan; steg 89: inspelningen OK, uppspelningen fick dubbla effekter) **Spela upp utan effekter:** Rec Source **Post Bypass**, för hela projektet (REC_BYPASS.md).
      Inspelningen tar EQ, insert, gate, komp och volym, inte pan. Tagningarna spelas förbi effekterna; fadern och pan gäller.

## Från test av steg 66
- [x] (steg 70) **Bounce sel** i File-menyn (B-sidan): texten går utanför knappen. Kortare text
      ("Bounce") eller smalare.
- [x] (steg 70) **Spårpluppar på EDIT visar solo och mute.** Solo: turkos som i mixern. Mute: grå räcker
      inte (pluppen är redan grå), så något annat, till exempel mörk/ihålig pluppa. Arm (röd)
      finns redan.
- [x] (steg 71, testa på lådan) **MIDI åt andra hållet (nanoKONTROL2):** arm- och mute-knapparna ska lysa när de är på.
      Skicka CC/not tillbaka till kontrollern när läget ändras (även när det ändras på lådan).
- [x] **Auto Disarm** testat på lådan (fungerar, även med Loop + Punch, 2026-12-23).
- [x] (steg 73–74) **MIDI Controls (beslutat 2026-12-20): alla förslag med, utom tap tempo** (steg 73: egen sida, grupper, Learn; steg 74: nya funktioner), egen sida sorterad i
      grupper (Transport, Spår, Redigering, Förflyttning, Scener, Sidor, Övrigt), en LEARN-knapp
      (välj rad, tryck LEARN, nästa meddelande), Läge Tryck/Växla per rad om han vill (frågat).
      Ursprungliga förslag:
  - Vilka: transport (play/stop/rec), loop på/av, PUNCH, spårval upp/ned, mute/solo/arm per
    spår, FX1/FX2 send per spår, scenbyte, markör nästa/förra, undo.
  - Egen sida eller avdelning bara för CC, med per rad: CC-nummer och **Invert**. Kanske
    min/max. Ska vara enkelt.
- [x] (steg 76, testa på lådan) **Extern insert på Out 2** (`EXT_INSERT.md`): OUT2 Insert/Return och i Mono
      även OUT3 Insert/Return, under OUT2 Mode på huvudkanalens sida. 1 stereo eller 2 mono, fri retur.
- [x] (steg 77, testa på lådan) **Inserten inspelad**: Ins Pos Input/Track, retur L+R, stereotagning vid
      stereoretur, Post Fader på monospår = (L+R)/2.
- [-] (Rikard 2026-12-24: behövs inte) Extern insert även på Out 1 + In5: totalt 2 stereo eller 4 mono. Mixen hörs då
      bara i hörlurarna.
- [ ] (kanske, inte efterfrågat) Inbyggda SPRD och resonatorerna i stereo på monospår: prövat
      2026-12-20, borttaget. Rikard har inte testat de inbyggda inserterna än.

## Kvar sedan tidigare
- [x] PUNCH + LOOP: exakt ett varv (testat intensivt på lådan 2026-12-23).
- [x] (steg 75, testa på lådan) Mono-ingång i båda öronen.
- [-] Bounce som knapp på EDIT (Rikard 2026-12-23: behövs inte).
- [-] (överflödigt: spela in mastern, Rikard 2026-12-23) **FX1/FX2 som insert på ett spår** (bara om det blir utan krångel): spårets ljud går in i FX och returen tillbaka
      till spåret före fadern, så Post / Post Bypass spelar in effekten. Ett block (0,67 ms) fördröjning på det våta ljudet,
      som den externa inserten. FX:en är då upptagen av det spåret. Bedöms efter inbränningen.
- [ ] Kolla om SPEC kostar något när den inte används.
- [x] Fadelinjer på tidslinjen med tolv spår: ok som de är (Rikard 2026-12-23).

## Inte testat på lådan (genomgång 2026-12-23)
Bekräftat på lådan: Bounce, extern insert, Post Bypass, FX Duck med spår som Src, Auto Disarm och Loop+Punch, masterpluppen, SLIP (109), mixerns acceleration (110), touch en fjärdedel (110, för fort).
- [x] (steg 114; Add rättad i steg 117, bekräftad 2026-12-23: vid markören på spåret valt i fillistan) **Bounce, Reverse och REV borta** (Rikard 2026-12-23): File-menyn Add, Remove, Rename, Delete, Clean; File → Add fungerar som förut.
- [x] (steg 116, bekräftad 2026-12-23) **Touch på insert- och Gate-rattarna**: vänder direkt, nästa drag fortsätter där förra slutade, fart som stockens rattar.
- [x] (steg 116, bekräftad 2026-12-23) **Klippvyn utan SOLO**: MUTE ensam, bred.
- [x] (steg 114) **MUTE i klippvyn** (Rikard: funkar): tyst klipp, grått i timelinen och klippvyn, knappen tänd; UNDO; även medan det spelar; SPLIT och COPY/PASTE behåller muten; kvar efter omstart.
- [x] Steg 113: File-menyn utan Mark (Rikard: ser bra ut); Remove/Delete på den valda filen, Clean.
- [x] (ersatt av steg 116) Steg 111/112: touch på gate/insert en åttondel; FX1-sidans rattar (gick svinsakta med steg 110) som stock igen.
- [x] (Rikard 2026-12-23: funkar som den ska) Steg 95: masterinspelningen hamnar på spåret (fungerar), men ska få samma timing som ursprungsloopen, inte där pekaren står (Rikard 2026-12-23; detaljer frågade).
- [x] (bekräftat 2026-12-23) Steg 92: FX1/FX2 Duck med Src = klocka (rapporterat trasigt, rättat, ej bekräftat); Stasis med Time i takt.
- [x] (bekräftat 2026-12-23: tagningarna ligger kvar efter omstart) Steg 93: Stop efter punch-tagning.
- [x] (bekräftat 2026-12-23) Steg 88: FX2 Duck Src står kvar när Depth/Thresh ändras (rapporterat: blev Off), sparas i projekt och scen.
- [x] (bekräftat 2026-12-23) Steg 87: insertens returingång visar INS i ingångsväljaren och går inte att välja; spår med samma ingång tyst.
- [x] (bekräftat 2026-12-23: Post Bypass och extern insert inspelad fungerar) Steg 89 p. 5–9: duck på tagningen, Post Fader/Pre Fader, Rec Source sparas, stereobalans, extern insert i tagningen.
- [x] (ok 2026-12-23; EQ har inga rattar) Steg 82: dubbeltryck på rattarna ger originalvärdet (mixer, TRACK, EQ, FX, OUT); BPM påverkas inte.
- [x] (ok 2026-12-23) Steg 80: takträknaren tre siffror, spårplupparna utan vit ring, rubrikerna FX1/FX2 DUCK.
- [x] (2026-12-23: mutade spår kom ändå med; Rikard: ta bort Bounce, masterinspelningen ersätter den) Steg 78 p. 2–5: Bounce med ALL och tomt spår, mutat spår, avbryt, REV/Reverse utan omstart; MIDI Play/Rec/Stop; PROJ B utan Loop/Markers/Snap/Sort.
- [x] (fungerar efter ny inlärning 2026-12-23) Steg 79/83/84 (nanoKONTROL2): Select 1-12 en knapp per spår och lampan följer, Play/Rec/Cycle lyser, lampor medan knappar hålls in, finns kvar efter omstart.
- [x] (fixat 2026-12-23) Steg 75: mono-ingång i båda öronen (pip i ena kanalen rapporterat 2026-12-18).
- [x] **Manual (Rikard 2026-12-23):** `BRUKSANVISNING.md` (svenska): hela modden mot stock (EDIT, tidslinjen, klippen, fillistan, inspelning, extern insert, ducking, MIDI), och Cobalts delar för sig.
- [ ] Rensa kortet: kopian "New Project 2 ORIGTEST".

## (gammalt, ersatt av listan ovan) Testa på lådan (steg 67–76, TESTPLAN 67–76)
- Räknarna: takt:slag:sextondel överallt, den gula räknaren borta (TESTPLAN 67).
- Duck-sidornas första rad: "FX1 Duck Src" / "FX2 Duck Src" (TESTPLAN 68).
- Fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch (TESTPLAN 69).

## Kanske senare
- [ ] **Inspelning av volymvridningar per spår** (automation): vrid mixerns volym eller skicka
      CC under uppspelning, så spelas rörelsen in och spelas upp. Utan punktredigering. Stort:
      överskrivning, glesning av punkter, vem vinner mot ratten, undo/split/bounce.

Lagt åt sidan: scener på tidslinjen (för många knappar; i så fall en SCN-knapp på EDIT).
- [ ] (2026-12-26: riktiga skärmbilder ur `tools/site_screens.py`, PASTE-demo, automation och LFO; ingen video, Rikard orkar inte; väntar på namn) (utkast 2026-12-25 i `~/mods-hemsida/`: startsida, bluebox med patcher, acidtribe med filgenerator, engelska; inte publikt än) **Hemsida** (Rikard 2026-12-23): sida för folk, kanske gjord av vanliga Claude; ett paraply för flera moddar (bluebox Cobalt, monotribe, Model:Cycles, Model:Samples).

## Automation, sedan LFO (Rikard 2026-12-25: automationen är viktigast, "en grundbult"; LFO bara ibland, t.ex. pan)
- [x] Steg 120 (provad på lådan, OK): gemensam grund, volymen styrs mjukt efter fadern (tagningen förblir ren). Provas med en enkel LFO på spårvolym (MAIN, B: LFO Vol, Depth, Rate, Shape).
- [x] (provad på lådan 2026-12-25, allt funkar) Steg 121: volymautomation, inspelning och uppspelning; skriver bara över där ratten rörs. Sparas i projektet.
  Beslutat 2026-12-25: latch till Stop (i loop slutar skrivningen när loopen börjar om); AUTO av = ratten tar över till Stop utan inspelning; 4 parametrar per spår (Volym fast, Pan, 2 lediga, Learn); vy, ratt och MIDI likvärdiga; **AUTO på/av ska kunna läras in på en MIDI-CC** (MIDI Controls).
  Rikard 2026-12-25: **latch** både för uppspelning och inspelning (ratten behåller sitt läge tills Stop, skriver över fram till dess).
  Förslag: ett fast antal parametrar per spår, bundna (Learn), styrs lika från vyn, den vanliga ratten och mappad MIDI-CC.
- [x] (på lådan 2026-12-29: funkar) Steg 122: tre lägen på AUTO, automationsvy (Rikards idé): B på EDIT växlar till automation för ett spår, tidslinjen kvar överst, nederdelen spårets automatiserbara rattar och inställningar.
  Rikard 2026-12-25: tre lägen på AUTO: REC, READ (latch) och OFF (automationen spelas inte). Förslag: tryck växlar READ/REC, två snabba tryck = OFF, READ efter laddning; tömning av ett spår flyttas till vyn.
  Rikard 2026-12-25: CPU-topp när låten startas första gången efter omladdning, troligen även före 121. Jämför med ett projekt utan automation.
- [x] Save As / Save Copy: struket (Rikard 2026-12-25: "skit i save as"). Template = projekt som heter DEFAULT + File → New.
- [x] (på lådan 2026-12-29: funkar) Steg 123: A = vanliga rattar i automationsvyn, latch från stillastående, DRAW med fingret, CLEAR mellan IN och OUT, UNDO, B två gånger = klippvyn, gul linje på tidslinjen.
- [x] (på lådan 2026-12-29: funkar) Steg 124: IN eller OUT med markören redan där tar bort markeringen.
- [x] (på lådan 2026-12-29: funkar) Steg 125: automationen i två sidor (kurvan med vanliga rattar och < >, A = de fyra rattarna med LEARN), B går runt tidslinje/automation/klipp, klippvyn behåller zoomen.
- [x] (på lådan 2026-12-26: bra) Steg 128 (Rikard 2026-12-26: ja): säkerhetskopia av projektfilen vid Save, och fråga innan DEFAULT skrivs över.
- [x] (på lådan 2026-12-29: funkar) Steg 129: frågan om DEFAULT mitt på skärmen, prickarna ovanpå klippen (Rikard: frågan svår att se uppe, prickarna syntes bara mellan klippen)
- [x] (på lådan 2026-12-29: funkar) Steg 131: FX1 Duck och FX2 Duck i originalets duck-vy: kurvan, A listan, B av/på (Rikard 2026-12-26: "exakt likadan som stock"). Se DUCK.md.
- [ ] (SIDE CHAIN funkar på lådan 2026-12-29; RETRIG i SYNC provas) Steg 132: SIDE på alla sidor för FX1 och FX2 (i Warp och Ducked där PITCH-knappen satt); RETRIG på LFO-sidan gäller även i SYNC.
- [x] (på lådan 2026-12-29: funkar) Steg 133: automationsvyn i ett fönster (alternativ 1), CLEAR två gånger rensar alla fyra, rubrik överst i automationsvyn och klippvyn; SIDE CHAIN på två rader och smala streck mellan knapparna på FX-sidorna.
- [x] (på lådan 2026-12-29: funkar) Steg 134: rubrikerna bort, större rutor till höger om spårens prickar, LFO-sidan med samma rutor (tryck: välj, igen: LEARN), CLEAR, /2 och X2 där 1 2 3 4 och LEARN satt; DRW och CLR, mittenraden och nedre raden i samma kolumner.
- [x] (på lådan 2026-12-29: funkar) Steg 135: PASTE igen lägger nästa kopia efter den förra (klipp och kurvor), COPY och PASTE på LFO-sidan i stället för /2 och X2, CLEAR två gånger = tillbaka.
- [x] (på lådan 2026-12-31: verkar funka) Steg 136: Gate Learn, sedan steg 140 en rad i User Settings: 3 s tyst, sedan ligger varje spårs tröskel 9 dB över bruset. UNDO = tillbaka. (Scen på markör och Fånga i efterhand: Rikard behöver dem inte.)
- [x] (på lådan 2026-12-28: funkar) Steg 137: Hear Inputs i User Settings (Rikard 2026-12-27). Armed = ingången hörs bara på armade spår, även när låten står eller tidslinjen är slut. Se HEAR_INPUTS.md. Manualerna uppdaterade i steg 141.
- [x] Pulsar-23 på Out 2 (klocka 1x–4x och LRST): struket (Rikard 2026-12-28: klockan på Pulsar nollställs inte av LRST). Steg 138 byggdes och togs bort.
- [-] (Rikard 2026-12-29: kör Pulsar via MIDI från en annan maskin) Klockutgången: ryms bara en puls i loopen (t.ex. 1 PPQ i en loop på ett slag) kommer den troligen bara första varvet. Sett i emulatorn under steg 138, inte provat på lådan.
- [x] (på lådan 2026-12-31: funkar) Steg 138: PASTE flyttar markören till kopians slut, på tidslinjen och i automationsvyn; UNDO tar den tillbaka (Rikard 2026-12-29: annars som en falsk ripple).
- [x] (inte provat på lådan; Rikard utgår från att det funkar, 2026-12-31) Steg 139: Save i DEFAULT frågar efter ett namn, sparar låten där och lämnar DEFAULT orörd (Rikard 2026-12-29: ja). Namnet DEFAULT: mallen själv sparas.
- [x] (på lådan 2026-12-31: verkar funka) Steg 140: Gate-knappen borta från MIXER, sidan som i originalet igen; Gate Learn är en rad i User Settings (Rikard 2026-12-29: fult med 6 knappar, ja).
- [x] (på lådan 2026-12-31: verkar funka) Steg 141: namnbyte till **bluebox:studio** 1.0, by Riko Mods. TOOLS: "STUD 1.0" ("Studio 1.0" får inte plats), startskärmen: "1.5.2 Studio 1.0". Patchern, manualerna (allt till och med steg 140), README, CHANGELOG, NOTICE och hemsidan har nya namnet. Publicerat 2026-12-31, `duck` är standardbranch.
- [-] (Rikard 2026-12-31: CPU-toppen är naturlig; släpps) Senare: CPU-toppen vid första Play efter laddning, och pipet. Nästan aldrig, enligt Rikard 2026-12-26: ingen brådska.
- [x] Automation på Main: nej (Rikard 2026-12-26).
- [x] (på lådan 2026-12-26: bra) Steg 126: kopiera en kurva mellan IN och OUT och klistra in den vid markören; undo, split, ripple och copy/paste tar med automationen (pan, sends, EQ m.m. kom med i 122).
- [x] (på lådan 2026-12-26: bra) Steg 127: automationsvyns knappar som på tidslinjen, diskretare markering på tidslinjen
- [x] (på lådan 2026-12-31: funkar) Steg 130: LFO-sidan, MAIN A, fyra LFO:er på valfri parameter (Rikard 2026-12-26: "bygg hela på en gång"). Raderna på MAIN B är borta. Se LFO.md.
  Rikard 2026-12-25: steg 120 funkar på lådan. LFO:n hellre på MAIN, A, med det vanliga grafiska gränssnittet (rattar) i stället för rader på B. Förslag: kort tryck på A öppnar sidan (håll A = snabbspara scen, finns redan; kolla att kort tryck är ledigt), 4 gemensamma LFO:er som var och en binds till ett spår och en parameter. Per spår eller gemensamt är inte bestämt.
