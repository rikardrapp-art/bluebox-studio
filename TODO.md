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
- [ ] **Extern insert (önskad 2026-12-20, undersökt, inte byggd):** spåret ut på utgång 1+2, genom en
      extern effekt och tillbaka in på ingång 5+6 (de offras). På valfri kanal, ett spår i taget
      per insert. Inställning: stereo ut/in eller 2 mono ut/in per uttag (4 mono om både ut 1
      och ut 2 används).
  - Motorn: ingångarna är sex stereopar (In1–In6). Utgångarna är tre par: main (buss 12),
    bus 15 (troligen hörlurarna) och OUT2 (buss 16, i OUT2 Mode Mono 16 = vänster, 17 = höger).
  - OUT2 + en ingång: 1 stereo eller 2 mono, utan att main rörs. 4 mono kräver också
    main-utgångens L/R; då hörs mixen bara i hörlurarna. ATT FRÅGA: går det bra?
  - Latens: DMA-ring 64 sampel, block om 32: minst 64 sampel (1,3 ms) runt, plus omvandlarna.
    Mät på lådan (kabel från ut till in).
  - Tänkt plats: efter spårets EQ/gate (gate_process), före duck, sends och pan. OUT2 skrivs som
    klockan gör det (clk_render i cue_out_process). Krockar med OUT2/OUT3-sends och Clk Out L/R.
  - Beslut 2026-12-20: börja med OUT2 och en ingång. Ska integreras snyggt i de inställningar som finns.
  - Finns redan (MAIN-kanalens inställningssida, radlistan 0x0814ae70, värden i 0x0e78-setet):
    OUT2 Mode Mono/Stereo (0x18c), OUT2/OUT3 Send Pre/Post (0x175/0x177), USB Send, Rec Source.
    Mono: OUT2 = Out 2 vänster, OUT3 = höger. Clk Out L/R (0x110/0x111) ligger i projektets
    inställningar och tar samma utgång; cue_clocked / gate_out3_live gråar då OUT2/OUT3.
  - Förslag: raderna "OUT2 Insert" och (bara Mono) "OUT3 Insert": Off, spår 1-12, plus en rad för
    returingången. OUT2 Mode avgör stereo/2 mono. Samma gråning som klockan. (Ej bekräftat.)
  - Stereoretur på ett monospår: EQ, duck, sends och pan klarar att bussen blir stereo mitt i
    kedjan (0x0804ce18).
- [ ] (kanske, inte efterfrågat) Inbyggda SPRD och resonatorerna i stereo på monospår: prövat
      2026-12-20, borttaget. Rikard har inte testat de inbyggda inserterna än.

## Kvar sedan tidigare
- [ ] PUNCH + LOOP: exakt ett varv (kontrollera på lådan).
- [x] (steg 75, testa på lådan) Mono-ingång i båda öronen.
- [ ] Bounce som knapp på EDIT.
- [ ] Mjuk overdrive bland distorsionerna.
- [ ] Kolla om SPEC kostar något när den inte används.
- [ ] Fadelinjer på tidslinjen med tolv spår är svåra att se: se efter på lådan med steg 69 (1 px).

## Testa på lådan (steg 67–75, inte flashade än, TESTPLAN 67–75)
- Räknarna: takt:slag:sextondel överallt, den gula räknaren borta (TESTPLAN 67).
- Duck-sidornas första rad: "FX1 Duck Src" / "FX2 Duck Src" (TESTPLAN 68).
- Fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch (TESTPLAN 69).

## Kanske senare
- [ ] **Inspelning av volymvridningar per spår** (automation): vrid mixerns volym eller skicka
      CC under uppspelning, så spelas rörelsen in och spelas upp. Utan punktredigering. Stort:
      överskrivning, glesning av punkter, vem vinner mot ratten, undo/split/bounce.

Lagt åt sidan: scener på tidslinjen (för många knappar; i så fall en SCN-knapp på EDIT).
