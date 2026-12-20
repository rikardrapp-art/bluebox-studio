# Att göra (Rikards lista, 2026-12-20)

Senast byggt: steg 75 (`~/bluebox/steg/75-mono-ingang/BLUEBOX.BIN`, innehåller 67–75). Lådan har steg 66.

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
