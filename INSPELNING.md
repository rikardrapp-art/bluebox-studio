# Spela in med Cobalt-modden

Den här guiden handlar om inspelning: vad som spelas in, vad du hör medan du
spelar in och hur punch, loop och masterinspelning fungerar. Den gäller
firmware från steg 116.

## 1. Innan du börjar: Rec Source

SETTINGS → **Rec Source** bestämmer vad en tagning innehåller. Valet gäller
hela projektet, så välj det innan du spelar in.

| Rec Source | Spelas in | Uppspelningen av tagningen |
|---|---|---|
| **Pre Fader** | Ingången, rå | går genom spårets EQ, insert, gate och kompressor |
| **Post Fader** | Ingången efter EQ, insert, gate, kompressor och volym | går genom dem en gång till |
| **Post Bypass** (rekommenderas) | Ingången efter EQ, insert, gate, kompressor, extern insert och volym, men utan pan | går förbi EQ, insert, gate och kompressor, så inget hörs två gånger |

**Post Bypass** är modden egna läge, och det är det som oftast är rätt.
Det låter som när du spelade in, och efteråt kan du mixa volym och pan
fritt. Gör så här:

1. Ställ in ljudet med EQ, insert och gate medan du lyssnar på ingången.
2. Spela in.
3. Ställ fadern på 0 dB. Då låter tagningen som när du spelade in.

Att tänka på:
- FX1 och FX2 spelas aldrig in, i inget av lägena. De räknas alltid live.
- Byter du Rec Source mitt i ett projekt ändras alla tagningar. Med Post
  Fader får gamla tagningar effekterna en gång till, med Post Bypass tappar
  de dem.

## 2. Välj ingång

På TRACK trycker du B för att välja ingång. En monoingång på ett spår hörs
i båda öronen.

## 3. Arma och lyssna

- **Armat spår:** du hör ingången, inte det som redan är inspelat. Det gäller
  stillastående, under uppspelning och, med punch, inom punch-fönstret.
- **Avarmat spår:** du hör tagningarna.
- Arm går inte att ändra medan en inspelning pågår.

**Auto Disarm** (TOOLS → User Settings): med **On** avarmas alla spår när en
inspelning slutar, så att nästa tryck på Play inte spelar in igen. **Off**
är standard: spåren förblir armade, som i originalet.

## 4. Spela in

Arma spåret och tryck REC och sedan PLAY. Tryck Stop när du är klar.

Varje tagning blir en WAV-fil. B-sidan på EDIT visar filerna med sina
riktiga namn, till exempel `01-1-00003`.

## 5. Punch och loop (EDIT)

På EDIT finns **PUNCH** och **LOOP**. Båda använder samma två punkter, IN
och OUT.

**Punch in en del:**
1. Sätt IN och OUT runt det som ska spelas om.
2. Slå på PUNCH.
3. Starta uppspelningen före IN med REC på.

Inspelningen börjar vid IN och slutar av sig själv vid OUT. Låten spelar
vidare.

**Spela in i en loop:**
1. Sätt IN och OUT och slå på LOOP och PUNCH.
2. Tryck REC.
   - Före IN: inspelningen börjar vid IN.
   - Mitt i loopen: PUNCH-linjerna **blinkar**. Inspelningen väntar till
     nästa varv och börjar då vid IN.
3. Ett varv spelas in, sedan spelar loopen vidare.

Arm står kvar efter tagningen, om inte Auto Disarm är på. Den nya tagningen
hörs från nästa takt.

**Den gamla tagningen finns kvar.** Den nya ligger ovanpå. Ångra med UNDO
om du ångrar dig, eller ta bort filer på B-sidan.

Utan PUNCH spelar REC in allt tills du trycker Stop, som i originalet, även
när loopen går runt.

## 6. Spela in mastern

Du kan spela in det du hör, alltså hela mixen med FX1 och FX2, och lägga
tillbaka det på ett spår. Så kan du till exempel slå ihop spår eller bränna
in effekter.

1. Välj det spår som tagningen ska hamna på.
2. Arma mastern och spela in, gärna med solo på de spår du vill ha med.
3. Tagningen heter `13-Main-…`. Den hamnar på spåret du valde, på samma tid
   som den spelades in, men är inte aktiv.
4. Slå på den i listan på B-sidan, och muta eller ta bort de spår den
   ersätter.

Se till att spåret med mastertagningen inte är armat när du spelar upp den.

## 7. Extern insert på Out 2

En extern effekt kan kopplas in på ett spår: ljudet går ut på Out 2,
genom effekten och tillbaka in på en ingång. Inställningarna finns på
huvudkanalens inställningssida under **OUT2 Mode**:

- **OUT2 Insert:** spåret (Off, Track 1–12).
- **OUT2 Ins Pos:** **Input** (standard) lägger effekten på ingången. Du hör
  den medan du lyssnar, och den **spelas in**. Tagningen spelas sedan upp
  utan effekten. **Track** lägger effekten på hela spåret, tagningar
  inräknade. Då spelas den bara in med Post Fader eller Post Bypass.
- **OUT2 Return:** ingången som effekten kommer tillbaka på.
- **OUT2 Mode Mono** ger två monoinserts: OUT2 på Out 2 vänster och OUT3 på
  Out 2 höger. Båda kan komma tillbaka på ett ingångspar, In6L och In6R.

Med Ins Pos Input bestämmer returen vad ett monospår spelar in:
- ett par (In6) ger en stereotagning
- In6L, In6R eller In6 L+R ger en monotagning

Ett stereospår spelar alltid in i stereo.

Medan en insert är på visar de OUT2- och OUT3-sends den ersätter **INS**,
och returingången går inte att välja i ingångsväljaren. OUT2/OUT3-volymen
styr nivån in i effekten. Insertens inställningar går inte att ändra medan
du spelar in.

## 8. Efter inspelningen: klippen

På EDIT, i klippvyn (välj spåret, ställ pekaren på ett klipp och tryck B):
- **START, END, MOVE, SLIP, REPEAT, FADE IN, FADE OUT** formar klippet. Själva
  inspelningen ändras aldrig, bara klippet.
- **MUTE** tystar klippet. Det ligger kvar, grått, och kan slås på igen. Det
  fungerar även medan du spelar.
- **File → Add** på B-sidan lägger en WAV-fil vid pekaren, lika lång som
  filen.
- **File → Clean** tar bort filer som inget klipp använder.

## 9. Om något låter fel

- **Korta digitala pip eller att lådan startar om** när mycket spelas: byt
  till en strömadapter på minst 3 A och ett snabbt SD-kort (A2). En
  2,5 A-adapter räcker inte när många spår spelar.
- **ERROR och en siffra** vid räknaren under inspelning: kortet hann inte
  skriva allt, och det som räknas har tappats. Spela in igen, och säg till
  om det återkommer.
- **Ett spår är tyst efter en tagning:** står det armat hör du ingången i
  stället för tagningen. Avarma det.
