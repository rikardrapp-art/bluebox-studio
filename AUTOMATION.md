# Automation (steg 121: volym)

Spårets Level spelas in medan låten går och spelas upp igen, på varje spår för sig.

## Så används den
- **AUTO** på EDIT, sida 1 (nere till höger). Även `Auto:` under Transport i MIDI Controls. Av efter start och efter att ett projekt laddats.
- **AUTO på:** från första rörelsen skrivs ratten (latch), över det gamla, till Stop. Orörda spår spelar sin automation som vanligt. När loopen börjar om, eller vid ett markörhopp, slutar skrivningen; nästa rörelse skriver igen.
- **AUTO av:** en rörelse tar över fadern till Stop, inget skrivs. Vid nästa Play gäller automationen igen.
- Ratten i mixern, skärmen och en mappad MIDI-CC räknas lika. En scen som ändrar Level räknas också som en rörelse.
- **Två snabba tryck på AUTO** tömmer det valda spårets automation (AUTO blir som den var). Samma sak igen tar tillbaka den.
- Efter Stop ligger gamla punkter längre fram kvar. Finns inga sådana ligger sista värdet kvar. Före första punkten gäller dess värde.
- Automationen är fadern: Post Fader och Post Bypass spelar in den i tagningen, precis som när man drar i fadern. Till skillnad från LFO:n, som aldrig hamnar i tagningen.

## Så fungerar den
- `src/auto_params.h`: ett block i M4-heapen (SDRAM, cirka 800 kB): 48 banor (4 parametrar × 12 spår, bara volymen används än) med 2048 punkter {tick, värde}.
- `src/auto_m4.c` (eget M4-block, 0x080CC000): `auto_main` körs i huvudloopen. En rörelse syns som att lagrad Level inte är det värde koden senast såg eller satte. Punkter som ligger inom 0,15 dB från linjen sparas inte. Under uppspelning skrivs läget till skärmen var 40:e ms, utan att skickas till M7 och utan att markera projektet som ändrat.
- `src/auto_m7.c` (eget M7-block, 0x080CF000): `auto_block` körs en gång per ljudblock från `rb_mix`, före kanalstripparna, och sätter fadern genom stockens egen funktion (0x0805211c), som sedan glider på högst 5 ms. Värdet räknas ur låtens position, så uppspelningen är oberoende av hur upptagen skärmen är.
- Delat minne: bara M4 skriver. M7 kastar sin cachekopia av en rad (DCIMVAC) före varje läsning. `seq` per bana är udda medan den ändras. `hold` har en bit per spår som handen har. Blockets adress skickas som händelse 0x2ad till huvudutgången en gång per sekund.
- Projektet: `<autom><lane track= param=4><p d="ticks värde ..."/>`, ticks räknade från punkten före. Ett projekt utan automation ser ut som förut; originalfirmware bryr sig inte om elementet men sparar inte om det.
- Pekaren ligger sist i scenbanken (`AUTO_PTR_AT`).

## Kvar
Steg 122: B på EDIT visar spårets automation och fyra bindbara rattar. Steg 123: pan, sends, filter; undo, split, ripple och kopiera tar med automationen (än så länge ligger den kvar på sin plats i låten när klipp flyttas).
