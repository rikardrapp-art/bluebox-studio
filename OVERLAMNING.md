# Överlämning – bluebox:studio (Rikard, Riko Mods)

Fork: `rikardrapp-art/bluebox-cobalt-riko`, branch `duck` (bygger på Cobalt 1.3, commit 908073b).
Maskin: 1010music bluebox **desktop**, firmware 1.5.2. Teknisk beskrivning av duckingen: `DUCK.md`.

## Bygga och testa (Fedora)

```sh
T=~/tools/arm-gnu-toolchain-13.2.Rel1-x86_64-arm-none-eabi/bin
ARM_CC=$T/arm-none-eabi-gcc ARM_OBJCOPY=$T/arm-none-eabi-objcopy ARM_NM=$T/arm-none-eabi-nm \
  sh build.sh ~/bluebox/BLUEBOX.BIN
python3 tests/run_checks.py ~/bluebox/BLUEBOX.BIN
```

Officiell firmware: `~/bluebox/BLUEBOX.BIN` (committas aldrig). Värdtestet för ducking-DSP:n: `tests/duck_host.c`.

## Läge 2026-12-20 (läs detta först)

- **Branch `duck`**, cirka 70 commits före `origin/duck`, inte pushad (pusha bara om Rikard ber om det).
  Commit direkt på `duck`. Commit-raden slutar med `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- **Senaste steg: 119** (`~/bluebox/steg/119-cc-buttons/BLUEBOX.BIN`). **Lådan har steg 119** (flashad 2026-12-24).
  Det som inte är testat på lådan står under "Inte testat på lådan" i `TODO.md` (genomgång 2026-12-23).
- **Att göra:** `TODO.md` (Rikards lista, hålls aktuell; bocka av när något committas).
- **Arbetssätt:**
  - Ett steg i taget.
  - Hela testsviten (`python3 tests/run_checks.py ~/bluebox/BLUEBOX.BIN`, 7–10 min) före varje commit.
    Kontrollera att sista raden är "All ... passed". Kör den i bakgrunden, och ändra inte i `src/` medan den kör.
  - Firmware per steg: `python3 patch_bluebox.py ~/bluebox/BLUEBOX.BIN --output ~/bluebox/steg/NN-namn/BLUEBOX.BIN`.
  - Flasha med `tools/flash.sh <steg> /run/media/rikard/3766-6532` när lådan är i Disk Mode (nytt 128 GB-kort sedan 2026-12-22; gamla 64 GB-kortet 3735-3262, kopia i `~/bluebox/sd-backup-2026-12-22/`)
    (TOOLS → DiskMode → Yes). Ingen projektbackup behövs.
  - Borttagningar ska vara helt rena, inklusive gränssnittet.
- **Senaste stegen:**

  | Steg | Innehåll |
  |---|---|
  | 59–65 | klippfades (realtid, `FADE.md`), COPY/PASTE och Bounce med fades, REV av/på, SOLO via stock, FX-knappens varv genom Duck-sidorna (FX1 → FX2 → XY → FX1 Duck → FX2 Duck), Granulr-bufferten bara i Granulr/Reverse, klippvyn i två A-grupper plus ett knappfält (`< > REV SOLO SNAP`) |
  | 66 | knappfältet syns, touch på rattarna åt båda hållen (stockens ratt: typ 5, start +0x84), FADE OUT åt rätt håll, FX tillbaka till samma Duck-sida, fadelinjer på tidslinjen |
  | 67 | alla räknare takt:slag:sextondel (stockens 0x081302a8 ersatt), den gula räknaren borta |
  | 68 | Duck-sidornas första rad "FX1/FX2 Duck Src" |
  | 69 | fadelinje 1 px, FADE OUT-ratten speglad, acceleration med touch |
  | 70 | "Bounce" i File-menyn, spårpluppar: solo cyan, mute ihålig |
  | 71–72 | MIDI-återkoppling: ändrade mappade CC skickas direkt (nanoKONTROL2-lampor), bara med **CC Echo** (MIDI Settings, Off som standard) |
  | 73–74 | MIDI Controls på egen sida (MIDI Settings → MIDI Controls) i grupper, Learn-knapp, 36 kontroller (`MIDI_CONTROLS.md`) |
  | 75 | mono-ingång i båda öronen när tidslinjen rullar: ett anrop i stockens spelarnod (0x0805752c) |
  | 76 | extern insert på Out 2: 1 stereo eller 2 mono, fri retur (`EXT_INSERT.md`). Clk Out i OUT2 Mode Mono rättad |
  | 77 | inserten på spårets ingång (Ins Pos Input, förval): effekten spelas in, spelas inte dubbelt. Stereoretur ger stereotagning. Retur L+R. Post Fader på monospår tar båda sidor |
  | 78 | Bounce, Reverse och REV läser och skriver kortet på PcmThread (`sd_m4.c`). MIDI Play skickar rätt kommando, Rec släpps. PROJ B utan våra rader |
  | 79 | MIDI Controls: Select 1-12 (en rad) och lampor för valt spår, Play, Rec, Loop m.fl. (`MIDI_CONTROLS.md`) |
  | 80 | takträknaren i transportraden med tre siffror (0x08139810), spårpluppar utan vit ring, rubrik på Duck-sidorna |
  | 81 | klippvyn: dragning räknar sträcka (12 px per steg), START/END-rattarna visar platsen i inspelningen |
  | 82 | dubbeltryck på en ratt ger originalvärdet, SOUND heter SLIP |
  | 83–84 | Select 1-12 lärs in knapp för knapp, lampor på knappar som hålls in |
  | 85 | extern insert och FX-ducking kördes aldrig på lådan: stockens allokerare (0x080412a4) lägger block under 17 kB i DTCM, koden godtog bara SDRAM. Nu `sdram_take`. INS/CLK på grå sends |
  | 86 | samma fel, andra halvan: gränsordet 0x24000000 är 0xc4000000 på lådan, koden krävde högst 0xc3400000 och tog inget minne. Testet startar nu med stockens egna startvärden |
  | 87 | insertens retur: INS i ingångsväljaren (TRACK B, `ext_input_tap`/`ext_input_event`), spår med returen som Source tystas i M7 medan inserten kör. Extern insert OK på lådan (steg 86) |
  | 88 | stockens knob-väg (0x08124b44) skickar id 501/502 som specialfall utan att spara: FX1 Duck Release (0x1f5) och FX2 Duck Src (0x1f6) sparas nu av `pc_fx_knob`. FX-ducking OK på lådan |
  | 89 | Rec Source **Post Bypass** (REC_BYPASS.md): tagningarna förbi spårets effekter (spelarens röst till en egen buss, tillbaka före mixern), inspelningen efter fadern före pan. 12 800 byte SDRAM (steg 91: 6 600 byte DTCM), länk 0x3880065c |
  | 90 | Post Bypass med en röst: spelaren renderar en ensam röst direkt i spårets buss (0x08057590/0x0805759e), nu till den egna bussen (`rb_voice`). Steg 89 tog bara övertoningen; på lådan fick tagningarna dubbla effekter |
  | 91 | krasch vid byte av ingångar/mixer (sedan steg 86): insert-, duck- och Post Bypass-blocken ur stockens DTCM-pool (`block_take`) i stället för SDRAM-arenan; Post Bypass-bussarna 32 samplingar |
  | 92 | Post Bypass: ett armat spår hör ingången i stället för tagningen (inte båda); FX Duck och Stasis Time med klocka: transporten godtas i SRAM4/SDRAM som klockutgången (`clk_ram`) |
  | 93 | en klar punch-tagning under uppspelning sparar tagningslistan en gång vid Stop i stället för två gånger mitt i uppspelningen (pip efter inspelning) |
  | 94 | FX2 Duck: proxyn länkas aldrig till sig själv (krasch med 8 stereospår och duck på, där lådan annars bara pep) |
  | 95 | masterinspelningen (13-Main) hamnar i tagningslistan för spåret som var valt när inspelningen startade: rätt position, inaktiv |
  | 96 | masterpluppen vid tidslinjen: röd när mastern är armad, ihålig när den är mutad |
  | 97 | SLIP visar bara förskjutningen i klippet: 0 i mitten oavsett START/END/MOVE, +/- värde, inget gult streck (nytt fält trackslip) |
  | 98 | punch-linjerna röda (bandet turkost med loop) och blinkar när inspelningen väntar på nästa varv |
  | 99 | Record medan loopen spelar (Loop + Punch): stoppades direkt, tyst inspelning och krasch; nu väntar den på räknarna |
  | 100 | blinkar även när Record trycks mitt i loopen; inget tomt klipp över loopen under inspelningen |
  | 101 | Auto Disarm med Loop + Punch: släckte arm direkt vid Record; nu först när tagningen setts skriva |
  | 102 | REC mitt i loopen: loopens tillfälliga stopp tar bort den tomma tagningen och släcker inte arm |
  | 103 | nya loop-tagningen hörs från nästa takt (inte efter ett varv till); blinkar när loopen väntar på nästa varv |
  | 104 | diagnoskod uppe till höger på EDIT: vilken väg inspelningsstoppet tar och om omladdningen begärs |
  | 105 | omladdningen efter en loop-tagning skickas när uppspelningen syns igen (diagnosen 3101: "spelar inte") |
  | 106 | omladdningen går på M4:s spelflagga; diagnoskoden skiljer på vilken flagga som säger stopp |
  | 107 | loop-tagningens slut sätts till Punch Out även när stoppet kommer via play/stop (den nya tagningen var några ms lång) |
  | 108 | den gula diagnoskoden på EDIT borttagen (steg 107 fungerade: ny loop-tagning hörs från nästa takt) |
  | 109 | SLIP räknas från inspelningens början vid klippets START (0 = början; START+END fram och SLIP lika mycket bak = 0) |
  | 110 | rattarnas acceleration som stock igen (upp till 6x; Cobalt hade 2x), gate-ratten utan dubbel acceleration; touch-dragning på Cobalts rattar (gate, insert, id 0x1ae–0x1ff) en fjärdedel så långt |
  | 111 | touch-dragning på Cobalts rattar en åttondel så långt (en fjärdedel gick fortfarande för fort på lådan) |
  | 112 | touch en åttondel bara på TRACK-sidans gate och insert (0x1ae, 0x1bb–0x1be); FX1-rattar (Tape Lo/Hi m.fl.) som stock igen |
  | 113 | Mark borta ur File-menyn på B-sidan |
  | 114 | Bounce, File → Reverse och klippvyns REV borta (filskrivaren med); MUTE i klippvyn, ett mutat klipp grått i timelinen |
  | 115 | Touch på insert-rattarna: läget behålls när sidan binds om (ratten rusade vidare när fingret vände) |
  | 116 | Touch på insert- och Gate-rattarna: läget behålls bara medan fingret är kvar (steg 115 började om från det gamla läget), stockens fart (ingen åttondel); SOLO borta ur klippvyn, MUTE ensam |
  | 117 | File → Add: en fil utanför projektmappen (till exempel `Samples\`) läses från kortets rot som stock namnger den, så tagningen hamnar vid markören med filens längd (den hamnade i början); en fil som inte går att läsa hamnar ändock vid markören |
  | 118 | TOOLS: MIDI Controls-raderna från steg 74 (id under PC_TAG0) och rubrikerna visades också direkt på TOOLS; nu bara på MIDI Controls-sidan |
  | 119 | MIDI Settings **CC Buttons** (id 0x2a7, Value / Toggle): med Toggle växlar varje tryck på ett CC mappat till Mute, Solo eller Arm lådans läge (`cb_main`, `cb_irq` i `mo_next`), släppet släpps inte vidare; vilar medan stockens Learn är på (session+0x73b3). Definitionstabellen 0x2a8 poster. 0x15b, 0x16c och 0x16f ser lediga ut men är händelser/meddelanden i stocken |
  | 120 | LFO på spårvolym (MAIN B: LFO Vol, Depth, Rate, Shape; id 0x2a8–0x2ab i huvudsetet), grunden för automationen: `lfo_m7.c` räknar en gång per block i `rb_mix`, `rb_fader` lägger rampen efter fadern, tagningen kopieras före (aldrig LFO i tagningen). Fasen följer låtens position. Tillståndet ligger i den externa insertens DTCM-block. **Ny definitionsgräns 0x2ac: ändra även slutet av namnsökningen (0x08136180), annars sparas värdena men läses inte tillbaka.** Id över 0x20a går inte att MIDI-lära (M7:s tabell slutar där) |
  | 121 | **Volymautomation** (AUTOMATION.md): AUTO på EDIT sida 1 (`B_AUTO`, 17 knappar) och `Auto:` i MIDI Controls (id 0x2ac), latch till Stop. `auto_m4.c` (0x080CC000) spelar in och sparar, `auto_m7.c` (0x080CF000) sätter fadern per block. Punkterna i M4-heapen, M7 läser med DCIMVAC. Definitionstabellen 0x2ad poster; nollställningen av den gick 2 byte för långt sedan flera steg, rättad. Händelse 0x2ad = blockets adress |
  | 122 | **AUTO i tre lägen** (READ, REC, OFF; `auto_button`, samma för MIDI) och **automationsvyn på B** (sida 4 i `edit_page_m4.c`, ritas av `auto_view_paint` i auto4; 20 knappar, `EDIT_BUTTONS`). Fyra rattar per spår (bana = ratt × 12 + spår, `id[bana]`), Learn genom jämförelse av spårets parametrar, CLEAR med ångra. De andra rattarna spelas av `auto_events` i grafens första nod, in i både mixerns (12) och spårets händelsekö, som stockens 0x08051a8c (köerna är per nod, inte per spår). Klippvyn: CLIP i vyn, dubbeltryck, MIDI-kontrollen Clip (`edit_page_flip(2)`). SaveAs Template (0x0813e85c) och New ur DEFAULT går via `pc_save_template`, som tömmer punkterna. Tidslinjens lilla typsnitt saknar J, K, Q och W |
  | 123 | automationsvyn: A = Zoom/Cursor/Track/Range (`auto_other`), `armed` (vridet i REC när låten står: skrivs från Play), `auto_draw`/`span` (DRAW, CLEAR mellan IN och OUT), `undo`, B två gånger inom 450 ms = klippvyn, `auto_marks` på sida 1 och 2. IN/OUT i vyn visar alltid sina namn (för smala för en position) |
  | 124 | IN/OUT med markören redan där: ingen markering, punch av (`set_edge`, även Set In/Out via MIDI). Två snabba tryck är kvar som stockens tidsruta |
  | 125 | automationsvyns två sidor (`auto_curve`: kurvan, B_LEARN visar kurvans namn; annars rattarna), `AV_CURVE`, B går runt i `edit_page_flip` (måste ligga i edit4:s första block: `pc_edit_flip` kontrollerar adressen), `open_clip` ger klippvyn tidslinjens zoom, `cv.end` 2 = ZOOM kring markören |
  | 126 | automationen följer COPY, CUT, PASTE, RIPL, MOVE och UNDO/REDO (`auto_clip`, `auto_move`, nytt block auto4b 0x080D0000; `struct auto_more`), COPY/PASTE av en kurva i vyn (AV_COPY, AV_PASTE) |
  | 127 | automationsvyns kurvsida har knapparna där tidslinjens sida 1 har dem, namnet bläddrar, COPY/PASTE på A-sidan, inga <TR TR>; prickar i stället för gul linje (`auto_marks`) |
  | 128 | Save döper om den förra project.xml/assets.xml till .bak innan den nya skrivs och lägger tillbaka den om skrivningen misslyckas (`sd_write_project`, `sd_write_assets`, sd4); Save på DEFAULT frågar först, scener sparar inte DEFAULT (`pc_project_save`, `pc_autosave`) |
  | 129 | DEFAULT-frågan är en ruta mitt på skärmen (`pc_present`, meddelanden med radbyte), automationens prickar ljusa och ovanpå klippen (`auto_marks`) |
  | 130 | LFO-sidan på MAIN A: fyra LFO:er på valfri parameter (`lfo_m4.c` 0x080D2000, `lfo_m7.c` nu i auto7, sida 5 i EDIT-vyn), `<lfos>` i projektet, raderna på MAIN B borta; se LFO.md |
  | 131 | FX1/FX2 Duck i **originalets duck-vy** (app+0x54138, UI-händelse 0x8f {cell 0x1d/0x1e, 0 kurva / 1 lista}); läsaren `pc_duck_read` (0x08121b64), `duck_edit` i `pc_knob`, `pc_fx_b` (B av/på), `pc_duck_tick`/`pc_duck_notify` (vyns vtable), `pc_learn_cc`; tider i tiondels ms + 10000 (mindre = gamla ms), MIDI-not i Src; se DUCK.md |
  | 132 | SIDE (0x15b) på FX-sidorna, `fx_side` i `pc_m4.c`, platserna i `place()` (`delay_m4.h`); PITCH-knappen borta i Warp och Ducked. LFO: RETRIG även i SYNC (`from` i `lfo_m7.h`) |
  | 133 | automationsvyn på en sida: rutorna överst (`auto_view_paint`, `AV_PICK`, `tl_auto_touch`), `clear` med alla fyra (`auto_more.all`), rubriker (`tl_title`, `AUTO_BOX`, `VIEW_TITLE`; `tl_boxes` flyttar flaggor och område nedåt); FX-sidornas knappar 47 x 43, SIDE CHAIN på två rader |
  | 134 | `box_draw` (`lfo_m4.c`) ritar rutorna i automationsvyn och på LFO-sidan, `tl_box` tar trycken, `AUTO_BOX` 27; rubrikerna borta; LFO: `LO_CLEAR`, `LO_HALF`, `LO_DOUBLE` |
  | 135 | PASTE igen efter den förra kopian: `edit_state.paste_*` (`clip_button`), `auto_more.again*`; LFO `LO_COPY`, `LO_PASTE`, CLEAR igen = tillbaka; `split`, `any`, `cut_under` flyttade till .cave4 |
  | 136 | Gate Learn: `src/gate_learn.h` (cm4), läser `GD_AUDIO` (knappen på MIXER är borta, se 140); minne från bootarenan, länk 0x388001d0 |
  | 137 | **Hear Inputs** (User Settings, id 0x158, Auto / Armed): `hear_input` i `loop_m7.c` i spårspelaren (0x08057334), bit 1 i `LOOP_LINE->on`; Gate Learn släpper igenom ingångarna medan den mäter; se HEAR_INPUTS.md |
  | 138 | PASTE flyttar markören till kopians slut, UNDO/REDO tar den med sig (`clip_button`, `paste_next` i auto4) |
  | 139 | Save på DEFAULT öppnar tangentbordet (`pc_name_song`, knappens anrop 0x0813e4a8 med sidan i r4); `pc_song_named` i `pc_rename`: mappen byter namn, sparas, och `template_back` (sd4) lägger den ersatta project.xml (.bak) i en ny DEFAULT-mapp. Märket 0xa5 efter det gamla namnet skiljer det från File → Rename. Frågan från 128/129 är borta |
  | 140 | Gate borta från MIXER (alla dess patchar och `gate_mix_*`, mätarna i M7). Gate Learn: rad 0x16c i User Settings (`GL_ROW`, sparas aldrig), logiken i cm4 (`gate_learn_def/value/press/tick`), tryck i `pc_list_event`; sidan byggs om via edit+0xa3e2. Bit 2 (`LINE_LISTEN`) i `LOOP_LINE->on` får M7 att mäta alla spår medan den lyssnar |
  | 141 | Namnbyte till **bluebox:studio** 1.0: `dly_tools_version` och `mod_boot_version` (`delay_m4.h`), manifestet 1.0.0, patchern (fliken Studio), manualer, README, CHANGELOG, NOTICE, hemsidan. Interna namn i koden och referensfilerna i `tests/references` heter fortfarande cobalt |

- **Minne och adresser:**
  - `cue4` är full (2046 av 2048 byte).
  - Små minnesblock på M7: använd `block_take` (`duck_engine_m7.c`, stockens DTCM-pool). **Ta inget ur SDRAM-arenan efter start:** steg 86–90 gjorde det och lådan kraschade (frysning, digitala pip, svart) när man bytte ingångar och mixer; 84–85 utan det gick bra. Testernas låtsasallokerare ger alltid SDRAM, lådans gör det inte. Lådans startvärden (`booted()` i `test_ext_insert.py`): arena 0xc0000000, gräns 0xc4000000, DTCM tom.
  - Clip4-områdena är nästan fulla (cirka 7,9 kB av 8 kB vardera).
  - Lediga parameter-id: `tools/duck_free_ids.py`. Undvik 501–520 (0x1f5–0x208): stockens knob-väg sparar dem inte. 0x18d–0x19a, 0x1c1–0x1cf, 0x1d7–0x1dd är nu använda av MIDI Controls och CC Echo, 0x1bf, 0x1d1–0x1d3, 0x1da och 0x1db av den externa inserten.
  - Inställningsminnet använder 194 av 200 platser.

## Läge (gammalt, 2026-12-06)

- **Ducking på FX1 (delay) och FX2 (reverb):** skriven. Bygget går igenom. Ingen hårdvarutest än.
- **Tester:** alla gröna (2026-12-06, 91 sviter). `test_insert_shared` ligger på 3429 instruktioner mot gränsen 3430, se `DUCK.md` (Idle cost).
- **Duck-id:n:** FX1 0x1e1–0x1e5 och 0x1f5, FX2 0x1f6, 0x151–0x154 och 0x156. Lediga i stock enligt `tools/duck_free_ids.py`. 0x1f2–0x209 är till största delen upptagna i stock.
- **Regler från testerna:** `cm7.bin` och flera andra hårdvarutestade delar måste vara byte-identiska. Lägg ny kod i egna områden (duck-motorn ligger i 0x0808A100–0x0808C000, `src/duck7.ld`). Det är bara cirka 250 byte ledigt i delay-området (0x080A8000).

## Kvar att kontrollera på hårdvaran

1. Att A på FX1/FX2 öppnar Duck-sidan och att A tar dig tillbaka.
2. Ljudet: Track-, Clock- och MIDI-källor på båda FX, inga klick, CPU-mätaren.
3. Att scenerna sparar och läser tillbaka duck-inställningarna.

## Nästa steg

1. Få alla tester gröna och provkör duckingen på maskinen.
2. Bygg tids- och editfunktionerna enligt designen nedan, i den ordning som står där.

## Design: markers, loop och edit (beslutad med Rikard 2026-12-06)

Allt utgår från stockens **EDIT-skärm**. Den har redan tidslinjen (spår uppifrån och ned, tid åt höger, rosa staplar för aktiva WAV-filer, en markör som flyttas genom att röra tidslinjen), kolumnerna PLAY FROM och PUNCH IN/OUT i takter, samt Edit Configuration (B) med filer per spår och en ACTIVE-kolumn. Rikard spelar **alltid in mot blueboxens klocka**, så alla positioner räknas i takter och slag från projektets BPM.

### Så fungerar stock (enligt manualen)
- Varje inspelning ger en egen WAV-fil per armat spår (till exempel `02-DRUMS-003`). Mixen sparas som `13-Main` och listas inte i EDIT.
- Ett spår kan ha flera AKTIVA filer. Där de överlappar spelas den nyaste och de äldre tystas. En punch-in ger en ny fil ovanpå originalet.
- Punch In/Out finns redan, per hel takt. Play From finns också. Två tryck på STOP går till början.
- Det finns **ingen** A–B-loop, inga markers, ingen spolning och ingen städning av oanvända filer.

### Funktioner, i byggordning
1. **Markers:** 8 per projekt, avrundade till närmaste slag. Sätt en marker vid markören och hoppa till den. En marker ska också kunna sätta Loop-, Punch- och editområdet. Sparas i projektets XML (som Cobalts scener).
2. **Loop (viktigast för Rikard):** en LOOP-kolumn på EDIT (av/på, från takt, till takt). När markören når slutet hoppar den till början med samma positionshopp som stock använder när man rör tidslinjen. Undersök om hoppet blir glappfritt (filströmning från SD). Loop och Punch fungerar tillsammans och ger en ny fil (tagning) per varv.
3. **Copy, Cut, Paste med undo, som nya lager:**
   - Området är från–till (takt eller marker). Spåren är de armade, eller alla om inget är armat.
   - **Copy** läser det som faktiskt hörs i området (det översta aktiva lagret på varje ställe) till ett klippbord, i form av temporära filer på SD-kortet.
   - **Cut** lägger en ny tyst fil över området. Inget dras ihop.
   - **Paste** lägger en ny fil med klippbordet vid markören och flyttar markören till slutet av det inklistrade. Upprepning görs genom att trycka igen. Repeat×N, riktig cut och insert behövs inte.
   - **Undo** inaktiverar och raderar den senaste edit-filen.
   - Befintliga filer skrivs aldrig om. Edits skriver bara områdets längd.
4. **Flatten track:** räknar ut det som hörs till en fil och tar bort de gamla lagren från projektet. **Clean up:** raderar oanvända WAV-filer i projektmappen efter en bekräftelse med antal filer och storlek.
5. **Fade In / Fade Out** över området, som en ny lagerfil (om det går utan krångel).

### Regler
- Edits görs bara när transporten står still. Ljudet tystas medan en edit pågår och en förloppsindikator visas.
- Kontrollera ledigt utrymme innan något skrivs. Spara projektet efter varje edit.
- Mikrofades på 3–5 ms i varje skarv.
- `13-Main` påverkas inte av edits.
- Senare, när funktionerna finns: MIDI-styrning av loop och markers.

### Att spåra i BLUEBOX.BIN
- EDIT-skärmens sida och kolumner (för att lägga till LOOP och edit-raden).
- Hur positionen flyttas när man rör tidslinjen (seek/locate) och var markören ligger.
- Projektets fillista: aktiva filer, deras startpositioner och lagerordning. Hur WAV-filer skapas, skrivs och registreras (utgå från inspelningshooken i `pcm24_m4.h`) och hur projektet sparas.

Arbetssätt: håll varje funktion separat och lätt att backa ur (egna filer och egna commits), och dokumentera i en egen `.md` per funktion.
