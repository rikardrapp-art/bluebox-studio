# Auto Disarm

TOOLS → **User Settings** → **Auto Disarm** (`Off` som standard, `On`).
Med `On` avarmas alla armade spår när en inspelning stoppas, så att nästa
tryck på Play inte spelar in igen. Inställningen är global (settings.tml,
nyckel `autodisarm`), inte per projekt.

## Läge

Byggt och emulatortestat (`tests/test_disarm.py`, 9 kontroller), ingen
hårdvarutest. Filer:
- `src/disarm_params.h`: id 0x157 (ledigt i stock och Cobalt, utanför
  transportens id 0x17c–0x19b).
- `src/disarm_m4.c` + `src/disarm4.ld` (0x0809B800, 0x800 byte; loop-knappens
  gap 0x0809A800 krympt till 0x1000).
- `src/pc_m4.c`: definition, standardvärde, rad på User Settings, dold i
  Tools-listan.

## Stock (spårat)

- Arm är kanalparametern `0x162 chrecenable` (spår 0–11 i
  `session+0xc08+ch*48`, ingångar 12–14 i `session+0xe78+(ch-12)*16`).
- Parametersättaren `0x08124b44(session, &kanal, id, värde, 0)` (samma väg
  som ett tryck på arm): sparar värdet, skickar det till M7 och uppdaterar
  skärmarna. Den vägrar ändra arm medan inspelning pågår
  (`session+0x73d7`).
- `0x08126160(session, spelar)` är transportens play/stop. När uppspelningen
  stoppas under inspelning anropar den inspelningsstoppet `0x08125fe8` (vid
  0x08126188), som stänger filerna och nollar inspelningsflaggan.
- Ett andra stopp, `0x08122cf8`, är ett avbrott (projektladdning,
  SD-fel). Det rörs inte.

## Patch

Anropet vid 0x08126188 går till `disarm_rec_stop`: först stockens stopp,
sedan, med Auto Disarm `On`, sätts varje armad kanal till 0 genom
sättaren.

## Punch-tagning klar: inspelning av, uppspelning fortsätter

Med Punch på (In eller Out Enable) slutar M7 skriva vid Punch Out, eller vid
loopens hopp efter ett varv, men stock står kvar i inspelningsläge tills
man trycker Stop. `disarm_tick` (från M4:s huvudloop i `pc_m4.c`) läser
M7-transportens räknare (T = motorn + 0x7880, motorn i `*0x3000a894`; samma
minne som spelpositionen M4 redan läser vid T+0x30): när båda räknarna
till Punch In (T+0x180) och Punch Out (T+0x184) är ≤ 0 under inspelning och
uppspelning är tagningen klar. Då körs stockens inspelningsstopp
(`0x08125fe8`) medan transporten spelar vidare, och sedan Auto Disarm om
den är On. Stockens stopp sätter tagningens slut till spelpositionen; en
klar tagning slutar alltid vid Punch Out, så slutet sätts dit och spåret
byggs om.

- En tagning som väntar på nästa varv (loopen, startad mitt i fönstret)
  har räknarna parkerade långt fram och påverkas inte.
- Punch av: som stock, inspelningen pågår tills Stop.
- **Att prova på maskinen:** att T-adressen stämmer (räknarna läses rätt),
  att inspelningsstoppet under uppspelning inte stoppar transporten eller
  ger ett hack, och att tagningen får rätt längd.

## Teststeg på maskinen

1. User Settings visar Auto Disarm (Off). Sätt On; finns kvar efter omstart.
2. Arma två spår, spela in, stoppa: båda avarmas, armknapparna släcks.
3. Off: spåren förblir armade, som stock.
4. Punch på, spela in från före Punch In: vid Punch Out släcks
   inspelningen och låten spelar vidare; med Auto Disarm On avarmas spåren
   där. Tagningen går från Punch In till Punch Out.
5. Loop + Punch: efter ett varv släcks inspelningen, loopen spelar vidare.

## Sparningen efter en punch-tagning (steg 93)
Stockens inspelningsstopp sparar tagningslistan (0x08123454, vid 0x0812614c), och `disarm_tick` sparade den en gång till efter att ha rättat slutet. Båda under uppspelning, medan alla spår läses från kortet: korta digitala pip direkt efter en tagning. Nu skjuts sparningen upp till nästa Stop:
- `disarm_assets_save` (stockens sparanrop i inspelningsstoppet): medan `disarm_tick` kör stoppet noteras bara att en sparning är skyldig.
- `disarm_play_state` (transportens play/stop-anrop vid 0x08126b0e) och `disarm_tick` när transporten står: sparar en gång om något är skyldigt.
- Flaggan ligger i backup-SRAM 0x38800fd8 (skyldig) och 0x38800fdc (stoppet körs från tick), nollas vid start.
- Kvar under uppspelning: stockens filstängning och ombyggnad av spåret.

## Masterinspelningen till tagningslistan (steg 95)
Stock spelar in huvudutgången (kanal 12, mastern armad) till `13-Main-...wav` med en tagning i assets.xml: Track ID 12, rätt starttid, Play 0. Ingen spårlista visar Track ID 12. `disarm_tick` noterar spåret som är valt (session+0x7398) när inspelningen startar (backup-SRAM 0x38800fdc bit 8–15, +1); `disarm_rec_stop` (både Stop och klar punch-tagning) flyttar masterns tagningar dit efter stockens stopp: Track ID = det spåret, Play 0, start och slut som stock satte. Sparas direkt, eller vid Stop om transporten spelar vidare (steg 93).

## Record medan loopen spelar (steg 99)
Rapporterat på lådan: med Loop + Punch och Record tryckt medan loopen spelar släcktes arm direkt, ett tomt klipp lades över hela loopen, nästa varv tändes inspelningen men blev tyst, och lådan kunde krascha; även med Auto Disarm Off. Inspelningsflaggan sätts innan M7 hunnit sätta räknarna till PUNCH IN/OUT, så `disarm_tick` såg båda på 0 och körde stockens inspelningsstopp direkt. Nu räknas en tagning som klar först när räknarna setts > 0 i den här inspelningen (backup-SRAM 0x38800fdc bit 1, nollas när inspelningen slutar).

## Steg 101: klar först efter att tagningen setts skriva
Steg 99 räckte inte på lådan: räknarna kan vara > 0 (kvar från förra varvet) när Record trycks och sedan stå på 0 en stund innan M7 satt dem, så stoppet kom ändå direkt (arm släcktes, en tagning lades över loopen innan något skrivits). Nu räknas en tagning som klar bara om den här inspelningen setts skriva: räknaren till PUNCH IN ≤ 0 och till PUNCH OUT > 0. Sådana felaktiga tagningar från steg 94–100 kan ligga kvar i projekt; där spelar spåret ingången i stället för klippet. Ta bort dem (UNDO eller Delete på B-sidan).

## Steg 102: REC mitt i loopen, den verkliga orsaken
Steg 99 och 101 rättade fel ställe. Loopen på M7 (loop_m7.c, steg 56) stänger av inspelningen direkt när REC trycks inuti loopfönstret och slår på den igen vid nästa varv, så att tagningen börjar vid PUNCH IN. Den avstängningen når M4 som ett vanligt inspelningsstopp (0x08126188): stock stängde tagningen den gjort vid REC (det tomma klippet över loopen) och Auto Disarm släckte arm, så nästa varv spelade inte in (tyst). Nu ser `disarm_rec_stop` loopens läge (backup-SRAM 0x388000fc, LAP_WAIT = 2): då tas den tomma tagningen bort (stockens 0x08126194), spåret byggs om och arm står kvar. Övriga stopp som förut.

## Steg 103: den nya tagningen hörs direkt, indikatorn när loopen väntar
- Rapporterat på lådan (steg 102): efter en klar loop-tagning spelades ett varv till med det gamla klippet (eller ingången) innan den nya hördes. Loopen hoppar tillbaka till IN innan M4 hunnit stänga och bygga tagningen, och M7 läser tagningarna bara vid ett hopp. Nu begär `disarm_reload` (efter stockens stopp, när transporten spelar) ett markörhopp till samma plats i nästa takt (LOOP_LINE jump_from/jump_to, MARKERS.md): den nya tagningen hörs från nästa takt.
- Andra kodytan för disarm4 på 0x0808D000 (noll i stock); clip4:s fjärde yta krympt till 0x1000.
- Blinkningen: medan loopen väntar på nästa varv är inspelningen avstängd (LAP_WAIT, 0x388000fc), så steg 100:s räknare syntes aldrig. Nu blinkar linjerna även i det läget.

## Steg 104: diagnoskod (tillfällig)
Steg 103:s omladdning hördes inte på lådan (ingen hack vid nästa takt: hoppet sker aldrig). En kod med fyra hexsiffror visas uppe till höger på EDIT (bara när den inte är 0000), från backup-SRAM 0x38800fdc bit 16–31:
- 1:a siffran: senaste omladdningen: 1 begärd, 2 ingen motor, 3 spelar inte, 4 fel position, 5 upptagen (ingen loop-rad eller ett hopp väntar).
- 2:a: antal loop-väntestopp (REC mitt i loopen).
- 3:e: antal stopp från disarm_tick (klar punch-tagning).
- 4:e: antal stopp från transporten (play/stop-ändringen).
Räknarna går 0–F och börjar om. Nollas vid start.

## Steg 105: omladdningen skickas när den spelar igen
Diagnosen på lådan (steg 104) gav `3101`: väntestoppet och den klara tagningens stopp kom båda, den senare via play/stop-ändringen, och omladdningen avbröts med "spelar inte": loopens eget stopp ser ut som att M7 står still just då. Nu blir omladdningen skyldig (backup-SRAM 0x38800fdc bit 2) och `disarm_tick` skickar markörhoppet så fort både M4 och M7 spelar. Diagnoskoden finns kvar; efter en loop-tagning ska första tecknet vara 1.

## Steg 106: vilken flagga säger "står still"
Steg 105 på lådan: fortfarande 3101 efter inspelningen (0100 under). Omladdningen skickas nu när M4:s spelflagga (session+0x7408) är på, oavsett M7:s T+0x38, eftersom det är M4:s flagga som rensar markörhoppet. Första tecknet i koden: 1 skickad, 3 skickad fast M7:s T+0x38 var 0, 6 M4 säger stopp (M7 spelar), 7 båda säger stopp.

## Steg 107: loop-tagningens slut vid Punch Out även via play/stop-vägen
Steg 106 på lådan: koden 3101 (omladdningen begärdes; M7:s T+0x38 såg 0 ut från M4) och markörhopp fungerar, ändå hördes den nya tagningen ett varv för sent. Orsak: varvets tagning stoppas via play/stop-ändringen (koden: 4:e tecknet), inte `disarm_tick`, så slutet sattes aldrig till Punch Out. Stock sätter slutet vid spelpositionen, strax efter IN efter hoppet: tagningen var några ms lång tills en senare ombyggnad. Nu (`lap_end_fix`): med Loop på, båda punch-punkterna på och positionen högst en fjärdedels takt efter IN slutar tagningarna vid Punch Out och spåren byggs om. Ett Stop mitt i varvet påverkas inte.

## Steg 108: diagnoskoden borta från skärmen
Steg 107 fungerade på lådan: den nya loop-tagningen hörs från nästa takt, inget hack (Rikard behåller väntan till nästa takt). Den gula koden på EDIT är borttagen; räknarna i 0x38800fdc bit 16–31 finns kvar.
