# Att göra (Rikards lista, 2026-12-20)

Senast byggt: steg 71 (`~/bluebox/steg/71-midi-tillbaka/BLUEBOX.BIN`, innehåller 67–71). Lådan har steg 66.

## Från test av steg 66
- [x] (steg 70) **Bounce sel** i File-menyn (B-sidan): texten går utanför knappen. Kortare text
      ("Bounce") eller smalare.
- [x] (steg 70) **Spårpluppar på EDIT visar solo och mute.** Solo: turkos som i mixern. Mute: grå räcker
      inte (pluppen är redan grå), så något annat, till exempel mörk/ihålig pluppa. Arm (röd)
      finns redan.
- [x] (steg 71, testa på lådan) **MIDI åt andra hållet (nanoKONTROL2):** arm- och mute-knapparna ska lysa när de är på.
      Skicka CC/not tillbaka till kontrollern när läget ändras (även när det ändras på lådan).
- [ ] **Auto Disarm** behöver testas på lådan (DISARM.md).
- [ ] **Fler saker att styra med MIDI CC** (MIDI_CONTROLS.md). Förslag att ta ställning till:
  - Vilka: transport (play/stop/rec), loop på/av, PUNCH, spårval upp/ned, mute/solo/arm per
    spår, FX1/FX2 send per spår, scenbyte, markör nästa/förra, undo.
  - Egen sida eller avdelning bara för CC, med per rad: CC-nummer och **Invert**. Kanske
    min/max. Ska vara enkelt.
- [ ] **Extra utgångar och ingångar som insert** på valfri kanal, som en inställning:
      skicka spåret ut på de två extra utgångarna, tillbaka in på två ingångar (extern effekt).
      Behöver undersökas: latens, routning i ljudmotorn, CPU.

## Kvar sedan tidigare
- [ ] PUNCH + LOOP: exakt ett varv (kontrollera på lådan).
- [ ] Mono-ingång i båda öronen.
- [ ] Bounce som knapp på EDIT.
- [ ] Mjuk overdrive bland distorsionerna.
- [ ] Kolla om SPEC kostar något när den inte används.
- [ ] Fadelinjer på tidslinjen med tolv spår är svåra att se: se efter på lådan med steg 69 (1 px).

## Testa på lådan (steg 67–71, inte flashade än, TESTPLAN 67–71)
- Räknarna: takt:slag:sextondel överallt, den gula räknaren borta (TESTPLAN 67).
- Duck-sidornas första rad: "FX1 Duck Src" / "FX2 Duck Src" (TESTPLAN 68).
- Fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch (TESTPLAN 69).

## Kanske senare
- [ ] **Inspelning av volymvridningar per spår** (automation): vrid mixerns volym eller skicka
      CC under uppspelning, så spelas rörelsen in och spelas upp. Utan punktredigering. Stort:
      överskrivning, glesning av punkter, vem vinner mot ratten, undo/split/bounce.

Lagt åt sidan: scener på tidslinjen (för många knappar; i så fall en SCN-knapp på EDIT).
