# Att göra (Rikards lista, 2026-12-20)

Senast byggt: steg 74 (`~/bluebox/steg/74-midi-funktioner/BLUEBOX.BIN`, innehåller 67–74). Lådan har steg 66.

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
- [ ] **Extra utgångar och ingångar som insert** på valfri kanal, som en inställning:
      skicka spåret ut på de två extra utgångarna, tillbaka in på två ingångar (extern effekt).
      Behöver undersökas: latens, routning i ljudmotorn, CPU.

- [ ] **Stereo-insert på monospår:** på ett monospår ska inserten kunna ge stereo (SPRD
      vänster/höger, resonatorns spridning), i stället för att allt blir mono. En plats i
      kedjan räcker (där inserten sitter i dag, efter EQ/gate). Gäller också extern insert via
      ut/in 3/4 om den byggs. Beslut 2026-12-20: stereo på monospår är bättre än att tvinga mono;
      mono bara om det krävs (CPU). Extern insert på monospår i mono: helst dela kanalen till båda
      utgångarna, ta emot stereo och summera till mono; enklare alternativ: bara vänster ut och
      in. Undersök: monospåret går i en kanal fram till pan, så resten av
      spårets kedja måste bli stereo efter inserten (CPU, panorering).

## Kvar sedan tidigare
- [ ] PUNCH + LOOP: exakt ett varv (kontrollera på lådan).
- [ ] Mono-ingång i båda öronen.
- [ ] Bounce som knapp på EDIT.
- [ ] Mjuk overdrive bland distorsionerna.
- [ ] Kolla om SPEC kostar något när den inte används.
- [ ] Fadelinjer på tidslinjen med tolv spår är svåra att se: se efter på lådan med steg 69 (1 px).

## Testa på lådan (steg 67–74, inte flashade än, TESTPLAN 67–74)
- Räknarna: takt:slag:sextondel överallt, den gula räknaren borta (TESTPLAN 67).
- Duck-sidornas första rad: "FX1 Duck Src" / "FX2 Duck Src" (TESTPLAN 68).
- Fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch (TESTPLAN 69).

## Kanske senare
- [ ] **Inspelning av volymvridningar per spår** (automation): vrid mixerns volym eller skicka
      CC under uppspelning, så spelas rörelsen in och spelas upp. Utan punktredigering. Stort:
      överskrivning, glesning av punkter, vem vinner mot ratten, undo/split/bounce.

Lagt åt sidan: scener på tidslinjen (för många knappar; i så fall en SCN-knapp på EDIT).
