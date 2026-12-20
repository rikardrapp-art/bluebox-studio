# Att göra (Rikards lista, 2026-12-20)

Senast byggt: steg 77 (`~/bluebox/steg/77-insert-pa-ingangen/BLUEBOX.BIN`). Lådan har steg 77.

## Från test av steg 77 på lådan (2026-12-20)
- [ ] **Bounce kraschar maskinen.** (allvarligast)
- [ ] Bounce med ALL på, markören på ett tomt spår: säger "nothing to bounce" trots data på andra spår.
- [ ] Takträknaren visar som förut, inte tre siffror (steg 67 tar inte på lådan). Måste ha tre.
- [ ] Minuter/sekunder: ta bort timmarna, bara minuter och sekunder.
- [ ] Duck-sidorna: namnet (FX1/FX2 Duck Src) syns inte på lådan.
- [ ] Spårpluppar: den vita ringen runt valt spår är ful. Bara färgen, och valt spår större.
- [ ] Klippvyn, dra på skärmen: ingen acceleration märks, går väldigt fort hela tiden.
- [ ] Klippvyn START/END: inte bundna till takt. START-ratten står på 0 längst till vänster och ökar åt
      höger (bara plus), längst till höger = klippets slut. END tvärtom. Behåll takt/slag som värde.
- [ ] **MIDI Controls:** Learn tar emot rätt CC, men kontrollen gör inget sedan (provat med Play). Stockens
      inbyggda learn (arm) fungerar, och lamporna lyser rätt.
- [ ] **PROJ, B-sidan:** dölj Loop, Markers, Snap och Sort (samma värden som EDIT:s knappar, syns bara
      för att listan visar alla transportinställningar). Värdena ska fortfarande sparas i projektet.
- **Läget för nästa pass (inget av detta är byggt än):**
  - Bounce (steg 78): M4 kör FreeRTOS. PcmThread gör allt filarbete i stocken, men Bounce, Reverse, REV och
    File Add läser/skriver kortet från skärmtråden. FatFs och SD-drivern saknar lås, så de stör varandra och
    vakthunden startar om efter 8 s. Orsaken är läst ur koden, inte återskapad i emulatorn.
    Plan: kör jobben i PcmThread via anropet 0x0810bd06 (`bl 0x0811fc2c`), en brevlåda med ett jobb.
    Utkast till gränssnitt: `src/sd_m4.h` (inget använder den än). Kommentaren "There is no RTOS" i wav_m4.c är fel.
  - MIDI Controls: orsaken är inte hittad. Learn och mottagningen fungerar. Testet i test_midi_out.py ersätter
    SC_KNOB (0x08124b44) och tangenten (0x08123c04) med attrapper: prova med de riktiga. Kolla också om
    sidkontrollen i `mc_main` (app+0x2b4, cell 0x1f) släpper när man lämnar sidan, och Ctrl Ch efter Learn.
  - PROJ B: raderna läggs till i stockens listbyggare 0x08121cf4, som `ext_rows` (ext_insert_m4.h) anropar.
    Filtrera bort 0x17d, 0x17e, 0x17f, 0x180, 0x181, 0x189, 0x18a där.
- OK på lådan: gul räknare borta, fadelinje/FADE OUT (B4), Bounce-texten får plats, mono-ingång i båda
  öronen (C1–3), nanoKONTROL2:s lampor (H). Ej testat: C4, D, E, F, G, I, J.

## Från test av steg 66
- [x] (steg 70) **Bounce sel** i File-menyn (B-sidan): texten går utanför knappen. Kortare text
      ("Bounce") eller smalare.
- [x] (steg 70) **Spårpluppar på EDIT visar solo och mute.** Solo: turkos som i mixern. Mute: grå räcker
      inte (pluppen är redan grå), så något annat, till exempel mörk/ihålig pluppa. Arm (röd)
      finns redan.
- [x] (steg 71, testa på lådan) **MIDI åt andra hållet (nanoKONTROL2):** arm- och mute-knapparna ska lysa när de är på.
      Skicka CC/not tillbaka till kontrollern när läget ändras (även när det ändras på lådan).
- [ ] **Auto Disarm** behöver testas på lådan (DISARM.md).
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
- [ ] (kanske senare) Extern insert även på Out 1 + In5: totalt 2 stereo eller 4 mono. Mixen hörs då
      bara i hörlurarna.
- [ ] (kanske, inte efterfrågat) Inbyggda SPRD och resonatorerna i stereo på monospår: prövat
      2026-12-20, borttaget. Rikard har inte testat de inbyggda inserterna än.

## Kvar sedan tidigare
- [ ] PUNCH + LOOP: exakt ett varv (kontrollera på lådan).
- [x] (steg 75, testa på lådan) Mono-ingång i båda öronen.
- [ ] Bounce som knapp på EDIT.
- [ ] Mjuk overdrive bland distorsionerna.
- [ ] Kolla om SPEC kostar något när den inte används.
- [ ] Fadelinjer på tidslinjen med tolv spår är svåra att se: se efter på lådan med steg 69 (1 px).

## Testa på lådan (steg 67–76, inte flashade än, TESTPLAN 67–76)
- Räknarna: takt:slag:sextondel överallt, den gula räknaren borta (TESTPLAN 67).
- Duck-sidornas första rad: "FX1 Duck Src" / "FX2 Duck Src" (TESTPLAN 68).
- Fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch (TESTPLAN 69).

## Kanske senare
- [ ] **Inspelning av volymvridningar per spår** (automation): vrid mixerns volym eller skicka
      CC under uppspelning, så spelas rörelsen in och spelas upp. Utan punktredigering. Stort:
      överskrivning, glesning av punkter, vem vinner mot ratten, undo/split/bounce.

Lagt åt sidan: scener på tidslinjen (för många knappar; i så fall en SCN-knapp på EDIT).
