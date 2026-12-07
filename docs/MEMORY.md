# Stare tehnică ServerMT2

## Deploy MartySama x64 (2026-12-08)

- Instalată versiunea Release x64 standard cu fixul ownership texturi și sursele anterioare documentate. SHA-256 instalat: 938262194D823839F21CC10A45DEE75883D5144CF9EA98DE126B69DCB437C344. Backup rollback și limita verificării procesului sunt consemnate în CHANGELOG.md.

## Ownership texturi teren x64 (2026-12-08)

- Sursele M2Dev, MartySama x64 și diagnosticul eliberează o singură referință proprie per mască, curăță toată capacitatea și păstrează textura validă dacă upload-ul înlocuitoarei eșuează. Minimap și shadow își eliberează referințele la cleanup-ul terenului. Cele trei build-uri Release x64 și probele COM au trecut. MartySama standard și diagnosticul au trecut fiecare patru transferuri în instanța izolată. Detalii și rollback în `CHANGELOG.md`.

- În proba izolată de referințe D3D, 675 de eliberări observate ale măștilor de teren au returnat 0 la primul `Release()`. Nu a fost observată o referință COM rămasă în aceste cazuri; asocierea fiecărei alocări WPR cu un obiect D3D rămâne neidentificată. Codul are bucle `Release()` până la zero care necesită analiză separată a ownership-ului. Detalii în `BENCHMARKS.md`.

- Capturile A8 au fost acceptate vizual de utilizator, cu unghiuri diferite ale camerei. După două ture, controlul a păstrat 83 măști de teren și a crescut pool-ul Granny liber de la 110 la 159 buffere. Referințele managerului de resurse cresc, iar cauza tuturor alocărilor grafice WPR rămâne neidentificată. Detalii în `BENCHMARKS.md`.

- Experimentul de diagnostic A8 pentru măștile de teren a scăzut dimensiunea logică cu 20,73 MiB. În comparația celor două curse, la checkpointul final A8 a folosit cu 14,67 MiB mai puțini Private Bytes și cu 14,58 MiB mai puțini din GPU dedicat. Creșterea după teleportări persistă. Rezultatele și verificările vizuale încă necesare sunt în `BENCHMARKS.md`.

## Heap și GPU MartySama (2026-12-07)

- Captura WPR GPU pornită și salvată de utilizator a identificat net +97 alocări grafice / +21,895 MiB declarate între checkpointurile estimate; 901 alocări create în interval și fără stop până la final au adrese în regiuni private write-combined. Aceasta leagă o parte a retenției de alocările grafice, fără a dovedi rezidența VRAM sau ownership-ul resurselor. Vezi `BENCHMARKS.md` pentru metodă, sincronizare și limite.
- Într-o probă izolată cu două ture, Private Bytes a crescut cu 52,070 MiB; `HeapWalk` a arătat +15,482 MiB în blocuri ocupate, dintre care +9,432 MiB în clasa 8–16 KiB. Snapshotul nu are stackuri și nu identifică proprietarii. DXGI local a scăzut, în timp ce contorul GPU dedicat Windows a crescut; diferența rămâne neexplicată. Codex rulează cu token Medium și grupul Administrators `deny only`. Metoda și limitele sunt în `BENCHMARKS.md`.
- Repetarea a confirmat aceeași creștere de 821 blocuri / 9,432 MiB pentru clasa 8–16 KiB. Din creșterea regiunilor private committed de 49,668 MiB, 22,582 MiB au protecție `PAGE_READWRITE | PAGE_WRITECOMBINE`, indiciu pentru investigarea componentelor care folosesc dispozitive, fără atribuire confirmată driverului sau VRAM-ului.

## Audio și UI MartySama la teleportări (2026-12-07)

- În proba izolată cu două ture, cache-ul fișierelor audio a crescut cu doar 0,149 MiB (4,090 → 4,238 MiB); BGM era încărcat în cache și cu volum zero. Nu este măsurată memoria internă a decodoarelor. În aceeași probă, `CharacterWindow` a crescut 2 → 8 și a scăzut la 1 după GC forțat, iar referințele UI au scăzut 7.599 → 5.321; Private Bytes a rămas practic neschimbat după 40 s. Cauza principală a celor aproximativ 50 MiB RAM suplimentari rămâne neatribuită.
- Cu fereastra de detalii deschisă, legătura către fereastra veche a persistat după warp și a dispărut după GC; proba este exploratorie din cauza unui `RecursionError` și a limitării contorului clasei. Detalii, date, hash și limitări în `BENCHMARKS.md` și `CHANGELOG.md`.

## Profilare MartySama x64: buffere generale și Granny (2026-12-07)

- Într-un test izolat cu două ture, la 70 s după revenirea pe aceeași hartă s-au observat +45,787 MiB Private Bytes și +2,660 MiB GPU dedicat. Bufferele fixe Granny aveau descriptori identici, iar registrul wrapperelor arăta 61 buffere vertex suplimentare de 32.000 octeți fiecare. Aceste dimensiuni sunt logice, nu măsuri directe ale VRAM fizice. Restul creșterii rămâne neatribuit; WPR GPU a eșuat cu `0xc5585011`. Vezi `BENCHMARKS.md` pentru metodă, contoare și limite.
- În repetarea instrumentată, pool-ul liber de buffere deformabile Granny a crescut de la 111 / 5,34 MiB la 181 / 7,48 MiB logic; retenția pentru reutilizare este explicită în cod și nu dovedește singură un leak. Pool-ul este inclus în bufferele generale urmărite, nu se adună la acestea. Diferența de Private Bytes în repetare a fost +50,685 MiB, iar cea de GPU dedicat +8,207 MiB.

## Deploy MartySama live (2026-12-07)

- Binarele FreeBSD portate `db_r41023` și `game_r41023` rulează live, cu 11 procese verificate după restart. Clienții locali Win32 și x64 includ fixul SpeedTree. Loginul live Win32 a intrat în joc pe CH1. Cele două curse repetate de warp per client au fost validate anterior în instanța izolată. Backupurile, hashurile și starea verificărilor sunt în `CHANGELOG.md`.

## Crash la revenirea din core2 în MartySama (2026-12-07)

- Corectat local în `SpeedTreeLib/SpeedTreeWrapper.cpp` pentru Win32 și x64. Dump-urile identifică accesul invalid la un slot neinițializat pentru LOD fără frunze la distrugerea pădurii. Aceleași binare de server portate au trecut două ture Joan ↔ core2 pe fiecare client recompilat. Warp-urile blocate au returnat poziția accesibilă în pachetul inițial. Detalii și rollback în `CHANGELOG.md`. Binarele instalate nu au fost înlocuite.

## Build FreeBSD și validare spawn MartySama (2026-12-07)

- SSH la `127.0.0.1:10022` funcționează cu cheia furnizată în workspace. Build-ul FreeBSD i386 `db_r41023` și `game_r41023` a trecut. În instanța izolată au trecut autentificarea, loginul de la coordonate blocate și warp-ul unic Win32 A1 → Joan. Clientul a primit `(55700, 157900)` pentru cererea `(8000, 162500)` și a stat la înălțimea terenului fără mișcare. Traseul Joan → core2 → Joan s-a închis la al doilea transfer în Win32 și x64. Instanța live a continuat să ruleze cu binarele precedente. Locația build-ului, hashurile și dovezile sunt în `CHANGELOG.md`.

## Portare stabilitate MartySama (2026-12-07)

- Portarea locală acoperă AsyncSQL, căile SQL de personaje și războaie de breaslă, snapshot-urile și distribuirea `StateMove`, rezolvarea poziției înainte de loading, precum și callback-urile Python din shop și cube. LensFlare avea deja fixul în Win32 și x64. DB verifică InnoDB pentru tabelele folosite în tranzacțiile noi. MSVC, o instanță izolată MariaDB și probele Python au trecut verificările descrise în `CHANGELOG.md`. Portarea așteaptă build-ul FreeBSD și playtest-ul de server. Binarele jocului nu au fost instalate, iar pack-ul nu a fost reconstruit.

## Inventar runtime D3D MartySama x64 (2026-12-07)

- În copia de diagnostic au fost măsurate bufferele SpeedTree, patch-urile de teren și apă, texturile alfa și umbrele pe ruta A1–B1–C1. La 70 s pe A1 inițial și final, descriptorii obiectelor active instrumentate au fost identici. RAM privată a rămas cu 49,28 MiB mai mare, iar GPU dedicat cu 7,90 MiB. Cauza diferențelor nu este identificată. Inventarul omite buffere generale, alocări interne ale bibliotecilor și driverului și obiecte care nu mai sunt accesibile prin proprietarii instrumentați. Detalii și dovezi în `BENCHMARKS.md`.

## Resurse UI și GC MartySama x64 (2026-12-07)

- Buildul de diagnostic bazat pe clientul x64 curent a arătat același set de 1.744 resurse active pe A1 inițial și final, dar 7.831 → 12.309 referințe totale în `CResourceManager`. Ferestrele Python `CharacterWindow` au crescut 2 → 5 → 8. Un GC forțat exclusiv în proba izolată a colectat 4.334 obiecte și a redus ferestrele la 1; după 40 s, referințele resurselor au scăzut 12.173 → 9.275. O probă de referințe a identificat closure-uri lambda din `uicharacternew.py` liniile 555, 569 și 570 care păstrează `self` în ferestrele vechi. Diferențele reziduale RAM/VRAM rămân de identificat; măsurătorile nu au demonstrat o economie atribuită GC. Vezi `BENCHMARKS.md`.

## Etape RAM și CPU MartySama x64 (2026-12-07)

- Două rulări cu 70 s de repaus pe A1 inițial și final au păstrat +42,73 / +46,36 MiB RAM privată și +11,16 / +11,30 MiB VRAM după două ture. Memoria a scăzut între 10 și 70 s. A doua rulare a folosit trei scripturi UI actualizate. Un al doilea client a apărut la ultimul eșantion, exclus din sinteză. Cauza retenției rămâne neidentificată.
- Probele CPU fără focus și minimizat sunt invalide deoarece starea ferestrei nu a fost confirmată. Alte instanțe de client sunt active, iar la ultima verificare VM-ul avea o sesiune SSH activă cu origine necunoscută. VM-ul de test rămâne pornit cu porturile legate la loopback până se poate verifica închiderea sigură. Rezultate și limite în `BENCHMARKS.md`.

## Profilare memorie MartySama x64 (2026-12-07)

- Handle-ul clientului lansat de script a permis `VirtualQueryEx`. Regiunile private committed au crescut cu 47,20 MiB pe traseul cu două ture. Obiectele urmărite de GC Python au crescut superficial cu aproximativ 0,52 MiB într-o rulare separată, cu limitele descrise în `BENCHMARKS.md`. Alocările native responsabile rămân de identificat. Codul sare deja peste randare pentru fereastra minimizată; CPU multi-client nu a fost încă măsurat.

## Ținta de producție și alegerea bazei (2026-12-07)

- Utilizatorul a stabilit că serverul public va rula pe FreeBSD sau Linux. Alegerea finală dintre ele și dintre M2Dev și MartySama rămâne deschisă. Analiza și criteriile sunt în `ANALIZA_M2DEV_MARTYSAMA.md`.

## OpenHands local pe Windows (2026-12-07)

- Profilul activ `Codex` pornește adaptorul ACP 2.13.0 prin `node.exe`. O conversație nouă a confirmat răspunsul de la `gpt-6.2-sol`. Conversația „salut” a fost creată cu configurația veche și are eroarea de pornire în istoric. Vezi `CHANGELOG.md`.

## MartySama — cache SpeedTree și profilarea CPU în repaus (2026-12-06)

- Cache-ul modelelor de bază inactive este în sursele locale ale clientului și are build Release Win32 în copia de lucru. Executabilul instalat este încă buildul anterior. A/B în ordine inversată la 1280×720 windowed și `IMMEDIATE` a confirmat mai puține încărcări și vârfuri mai mici după warp. Diferența CPU de proces din repaus nu a fost reproductibilă. Datele și rollback-ul sunt în `BENCHMARKS.md` și `CHANGELOG.md`.
- Pentru repaus, reperul M2Dev disponibil este 3,697 ms CPU/frame. Controlul MartySama cu `IMMEDIATE` a măsurat 4,012 ms. Profilul nativ a găsit 0,85 ms/frame în `OnUIUpdate` după excluderea `UpdateGame`, 0,22 ms în `UpdateGame`, 0,07 ms în apelurile de rețea și 2,06 ms cumulat pe alte fire. Următoarele ipoteze de verificat sunt callback-urile UI și atribuirea consumului celorlalte fire. Reperul M2Dev are doar CPU total. Vezi `BENCHMARKS.md`. Acordul pentru următoarea intervenție se cere înainte de modificări.
- Profilul detaliat ulterior a separat automatizarea traseului și a exclus ferestrele de tranziție. `MiniMap.OnUpdate` a costat aproximativ 0,05 ms/frame, dintre care 0,017 ms pentru textul coordonatelor în proba țintită. Traversarea și căutările fără callback au cost mic. Prima optimizare candidată la HUD este actualizarea textului coordonatelor la schimbare. Diferența în CPU total rămâne o pistă separată, în special consumul pe celelalte fire.
- Profilul pe fire a atribuit 1,65 din 1,85 ms CPU/frame auxiliare unui singur fir din driverul NVIDIA `nvd3dum.dll`. DirectSound și Miles au consumat aproximativ 0,10 ms/frame fiecare. Pentru cazul de repaus, următoarea ipoteză este costul comenzilor D3D emise de trecerile de randare. Atribuirea la o trecere anume cere măsurători suplimentare, cu `IMMEDIATE` păstrat.
- În profilul D3D pe A1, B1 și C1, terenul a fost singura trecere care a redus CPU-ul firului NVIDIA în toate scenele când a fost omisă. Proba țintită a redus consumul cu 0,264 ms/frame prin omiterea `DrawIndexedPrimitive` al terenului, cu stările și legările de textură păstrate. Prima candidată pentru optimizare este reducerea draw-urilor indexate per strat de teren, cu verificare vizuală și la același FPS. Dezactivările au fost folosite doar în buildurile de profilare.
- Prototipul de grupare conservatoare a patch-urilor îndepărtate a scăzut de la aproximativ 114 la 112 draw-uri indexate de teren per cadru. Capturile nu au arătat regresii de aspect, dar proba cu un singur client nu a demonstrat economie CPU. Cost de memorie măsurat pentru datele de vârf păstrate, aproximativ 3,81 MiB. Prototipul a rămas în copia de diagnostic. Vezi `BENCHMARKS.md`.

## MartySama 5.9 DX9Ex — Deploy LIVE optimizat (Client + Server FreeBSD, 2026-12-06)

- **Client Windows (`Client_MartySama/S3llMetin2-v24.0.0.0/`):**
  - Compilat `metin2client_opt.exe` (`Release|Win32`, fără Wolfman/Acce, `MSAA_LEVEL 0` configurabil, fix-uri `CFlare` / `AreaTerrain::Clear` / `SpeedTreeWrapper`). Backup: `metin2client.exe.bak_20261206` (`metin2client.exe` a rămas blocat de procesul deschis — de înlocuit după închiderea clientului).
  - Scripturi Python live actualizate: cleanup `RadioButtonGroup`/`uishop`/`uicube` + widget HUD **Drop-uri** (`uidropnotify.py` Python 2.7 + `interfacemodule.py`).
- **Server FreeBSD (VM `MartySama59`, SSH `root@127.0.0.1:10022` cu cheia `marty_key`):**
  - Compilate și **instalate LIVE** în `/home/marty/metin2_svfiles/main/srv1/share/bin/{db,game}` (`db_r41023`, `game_r41023`) fără Wolfman/Acce + security fixes (`log.cpp` SQLi `EscapeString`, `char.cpp` Yang underflow, `ClientManagerPlayer.cpp` & `ItemAwardManager.cpp` `strlcpy` + null check). Backup în `/home/marty/metin2_svfiles/main/srv1/share/bin_bak_20261206/`.
  - Creat index unic `uq_guild_name` pe `srv1_player.guild(name)`.
  - Serverul rulează curat cu toate cele 11 procese active (`srv1-db`, `srv1-auth1`, `srv1-ch1..4-core1..2`, `srv1-ch99-core99`), porturi `30000`, `30001`, `30003`, `30005`, `30007` LISTENING.
- **Next steps:** test comparativ RAM/VRAM/CPU cu `metin2client_opt.exe` (`MSAA_LEVEL 0`), aplicarea `BIND_IP = 127.0.0.1` + curățarea forwardurilor NAT interne (lot `[OpenAI]`).

## Migrare MartySama — separarea porturilor interne

- Lotul local din `gen_settings.py` generează bind DB pe loopback și mută MariaDB `3306` în lista internă IPFW. Generarea offline a trecut pentru cele zece roluri. Fără instalare în VM și fără modificări din acest lot în client.
- În VM-ul MartySama în lucru, regulile NAT aveau ascultare pe toate interfețele pentru DB, MariaDB și P2P. Verifică și corectează forwardurile înainte de validarea pentru VPS. Porturile publice ale clientului din configurația generată sunt `30001–30019` pe porturile impare. Vezi `CHANGELOG.md` pentru dovadă și aplicare.

## White Lion și Dragon Stone Shard — 2026-12-06

- Buildul GAME/AUTH activ include lotul de inventar `a13f03e` și fixurile `292c656`, `a047361` de pe `codex/white-lion-native`. White Lion `71124` montează `20114` direct în C++. Test windowed pe copia izolată pentru echipare, coborâre și relog.
- Questul Dragon Soul din profilul local `f0d9685` permite shardul `30270` la monștri și Metine situați la cel mult 15 niveluri de jucător. Diferența față de MartySama păstrează calificarea și cota M2Dev. Handlerul Lua a trecut probele de limită, inclusiv nivel 120 versus nivel 1. Profilul rămâne la 58 de questuri.
- M2Dev rulează cu cele două schimbări. Rollback coordonat GAME/AUTH și obiecte Dragon Soul în `_backup_white_lion_drops_20261206`. VM-ul MartySama este în stare salvată.

## Client UI & Vizual — Meniu modern `C`, fonturi și gamma (2026-12-06)

- **Instalat live în `m2dev-client/`:**
  - `root.pck`: adăugate widget HUD live **Drop-uri** (`uidropnotify.py`), **Panou Bonusuri Caracter** (`uicharacterdetails.py`, buton `Bonus` pe `C`, 3 tab-uri Atac/Apărare/Special), **Highlight iteme noi** în inventar (`uiinventory.py`), coordonate `(X, Y)` sub minimap (`MINIMAP_POSITIONINFO_ENABLE = 1`) și `Ctrl + Click` teleport GM pe Atlas (`uiminimap.py`).
  - `uiscript.pck` + `ETC.pck`: portat design-ul modern al ferestrei `C` (`characterwindow.py`, 405px, iconițe colorate pentru toate statisticile și tab-urile `char_tab_01..04.sub`), izolat în `ETC/ymir work/ui/game/windows/charnew/` cu `.sub` `version 2.0` + `Windows.dds` (426 KB) + `tabchar.tga` (149 KB).
  - `locale.pck`: calibrat `UI_DEF_FONT = Tahoma:11`, `UI_DEF_FONT_LARGE = Tahoma:13` (EN + RO) pentru paritate FreeType vs GDI.
  - `config/metin2.cfg`: `GAMMA = 5`, `FOG_LEVEL = 0` (paritate vizuală cu MartySama).
- **Backup rollback:** `_backup_qol_lot2_20261206/{ETC.pck, locale.pck, uiscript.pck}`.

## Profilul QoL activ — `d1bfe56`

- Serverul activ folosește profilul de 58 de questuri și tabelele de drop din `m2dev-server/codex/qol-profile` `d1bfe56`, cu binarele de inventar instalate anterior. DB, AUTH, CH1 core1–3 și CH99 au repornit. Backupul verificat al profilului anterior este în `_backup_qol_d1bfe56_20261206`.

## QoL Lot 2 — 4 pagini inventar, Auto-Stack, Multi-Pick și Loot Filter (2026-12-06)

- **Branch-uri & stare LIVE:**
  - Server: `feat/qol-inventory-lot2`, commit `a13f03e` — `game.exe` și `db.exe` (Release x64) **instalate și active live** în `m2dev-server/` (DB `9000`, AUTH `11000`, CH1 core1–3 `11011–11013`, CH99; `syserr.log` curat).
  - Client C++: `feat/qol-inventory-lot2`, commit `648aff4` — `Metin2_Release.exe` (Release x64) **instalat live** în `m2dev-client/`.
  - Client UI Python: `m2dev-client/assets/` (`uiinventory.py`, `uilootfilter.py`, `uigameoption.py`, `inventorywindow.py`, `beltinventorywindow.py`, `gameoptiondialog.py`) — validate cu `py_compile` și **repachetate live** în `m2dev-client/pack/{root.pck, uiscript.pck}`.
- **Modificări cheie:** `INVENTORY_MAX_NUM = 180` (4×45), `WORD wItemGrid` + `WORD wCell`/`INVENTORY_PAGE_SIZE` + `@fixme159` + `exchange.cpp` 4 pagini, `AutoStackItem` + `/autostack` (cooldown 2s), Multi-Pick (`Z` ridică până la 12 iteme în raza `<= 300`), și Loot Filter client-side (8 categorii + Min/Max Lv, salvat în `config/loot_filter.json`, buton în Game Options, fără Wolfman/Acce).
- **Backup rollback:** `_backup_qol_lot2_20261206/` (`db.exe`, `game.exe`, `Metin2_Release.exe`, `root.pck`, `uiscript.pck`). Nu necesită migrare SQL (`player.item.pos` este `smallint(5) unsigned`).

## Profil QoL M2Dev — 58 de questuri și dropuri

- `m2dev-server/codex/qol-profile` la `d1bfe56` este profilul propus pentru gameplay. Lista are 58 de questuri compilate, fără cal, poveste, terenuri, Wolfman sau Acce/Sash. Cartea de Misiuni activată prin folosirea itemului rămâne funcțională.
- A fost verificat în copia izolată, cu clientul windowed. Negustorul `9001` de probă a deschis magazinul dintr-un click. Metinele deja folosesc aceleași înregistrări de spawn ca în MartySama. Au fost adăugate numai diferențele de loot compatibile, cu păstrarea grupurilor proprii pentru Nemere. Profilul nu a fost instalat pe serverul activ.

## Client QoL Lot 1 — Loading HD & Save Account (2026-12-06)

- **Instalat live în `m2dev-client/pack/`:**
  - `uiloading.pck`: adăugate cele 4 imagini HD de loading din MartySama (`d:/ymir work/uiloading/marty/loading0..3.sub` + `.jpg`), activate în `assets/root/introloading.py`.
  - `root.pck`: portat panoul **Save Account** (5 sloturi salvate în `config/saved_accounts.json`, Python 3.14, curățare completă la `Close()`) în `assets/root/constinfo.py` și `intrologin.py`.
- **Backup rollback:** `_backup_qol_20261206/{root.pck, uiloading.pck}`.
- **Notă pentru Lot 2 (4 pagini de inventar):** trecerea la 4 pagini (`INVENTORY_MAX_NUM = 180`) urcă `c_Inventory_Count` de la `168` la `258` (> `255` / `uint8_t`), deci necesită audit complet `uint8_t → uint16_t` pe `cell`/`pos` în server + client C++ + UI și deploy coordonat.

## DirectQuery în runtime — ramura `codex/directquery-runtime`

- `594bea8` a eliminat trei apeluri din runtime, contorul de imperiu (citire și incrementare) și interogarea terenului. Testul windowed izolat a confirmat `2 → 3` și ambele rezultate pentru teren. `4fbd10f` mută crearea breslei pe worker. Buildul și verificarea SQL au trecut, iar lansarea clientului pentru testul de breaslă a fost întreruptă de Windows.
- Dintre cele șapte apeluri urmărite anterior rămân trei, tranzacția de schimbare a imperiului și cele două interogări pentru redenumirea din quest. Lotul este pe ramura de lucru și serverul activ folosește `dab988c`.

## Fix-uri punctuale v5.8–v5.9 în GAME (`fix/v59-combat-quest-fixes`, 2026-12-06)

- **Commit și worktree:** `6094661` pe `fix/v59-combat-quest-fixes` (`mt2dev-server-src-worktrees/v59-combat-quest-fixes`, pornit din `main` `dab988c`).
- **Remediate:** `battle.cpp` (`victim_lv = pkVictim->GetLevel()` + blocare atac pe `IsObserverMode()`), `char_battle.cpp`/`char.h` (`ENABLE_KILL_EVENT_FIX` cu `GetMostAttacked()` + `pkKiller` fallback în `Reward`), `questnpc.cpp`/`questpc.h` (`@fixme317` — selectare quest curent înainte de `IsScriptTrue` pentru `with`), `questmanager.cpp` (null check `GetCurrentCharacterPtr()`/`GetDesc()`), `char_item.cpp` (eliminare efect/sunet dublu la poțiuni verzi/mov).
- **Build & Stare:** `game.exe` Windows x64 Release a compilat fără erori. Nu afectează `db.exe`, protocolul client sau schema SQL; `main` și binarele live rămân neatinse până la integrare/deploy. Detalii cu `[Gemini]` în `CHANGELOG.md`.

## Deployul activ M2Dev — `dab988c` și `b300f96`

- GAME, AUTH și DB din `mt2dev-server-src/main` `dab988c` sunt instalate și active pentru CH1 core1–3 și CH99. Clientul instalat folosește `b300f96`, packul din `6d9231ca` și configurarea locală în windowed. MSAA este disponibil, cu valoarea implicită 0.
- Backupul de rollback și manifestele instalării sunt în `_backup_main_dab988c_20261206`. Restaurează GAME, AUTH și DB împreună, deoarece portarea modifică mesajul intern `GD::LOGOUT`.

## Main M2Dev după integrarea MartySama și MSAA — 2026-12-06

- Serverul sursă `main` este la `dab988c` și include `512db0c`. Clientul sursă `main` este la `b300f96` și include `f9c9f26`. Buildurile combinate au trecut loginul și warp-urile între core-uri în copia izolată, cu clientul în windowed și `MSAA_LEVEL 8` cerut.
- Versiunea instalată este consemnată în secțiunea de deploy activ de mai jos. La instalarea portării, GAME, AUTH și DB trebuie înlocuite împreună din cauza formatului nou `GD::LOGOUT`.

## Deployul activ M2Dev — 2026-12-06

- Serverul activ `m2dev-server` folosește GAME/AUTH și DB Windows x64 Release din `mt2dev-server-src/main` `ec9f616`. Include validarea pachetelor (`05f232e`), hardening SQL/buffere/Yang, fixul de teleportare în Joan și crearea breslei cu index unic. DB, AUTH, CH1 core1–3 și CH99 sunt active. Porturile DB și P2P ascultă pe loopback.
- Clientul instalat folosește `m2dev-client-src/main` `b15139f` pentru `Metin2_Release.exe` și `m2dev-client/main` `6d9231ca` pentru scripturile packului, cu `CFlare` și lifecycle-ul ferestrelor de inventar, Dragon Soul, shop și cub.
- `player.guild` are indexul `uq_guild_name` pe `name`. Backupul verificat prin restaurare și manifestele instalării sunt în `_backup_main_next_20261206`. Testele windowed din copia izolată au confirmat autentificarea, teleportările Joan/A1 și crearea/refuzul duplicatului de breaslă. Commiturile și rollback-ul sunt consemnate în `CHANGELOG.md`.

## Portare fix-uri MartySama în M2Dev + MSAA configurabil (2026-12-06)

- **Server (`fix/martysama-ports`, commit `512db0c`, worktree `mt2dev-server-src-worktrees/martysama-ports`):** portate din MartySama 5.9: `@fixme353` (`LoginKey` exploit — `bCanUseLoginByKey` în `TLogoutPacket`, `CLoginData`, `ClientManagerLogin.cpp`, `char.h/.cpp`, `desc.cpp`), `ENABLE_GOTO_LAG_FIX` (`ViewCleanup(IsPC())` cu copie sigură în `entity_view.cpp`), `ENABLE_CHANNEL_STATUS_CACHE` (cache 1 s în `input.cpp`/`input_db.cpp`) și comenzile GM `/rewarp` (`LOW_WIZARD`) + `/force_logout` (`IMPLEMENTOR`). Compilat `game.exe` + `db.exe` x64 Release fără erori; necesită deploy coordonat `game` + `db`.
- **Client (`feat/configurable-msaa`, commit `f9c9f26`, worktree `m2dev-client-src-worktrees/configurable-msaa`):** adăugat `MSAA_LEVEL` (`0`, `2`, `4`, `8`, implicit `0`) în `config/metin2.cfg` (`PythonSystem.h/.cpp`, `PythonApplication.h/.cpp`, `GrpDevice.h/.cpp`), cu validare `CheckDeviceMultiSampleType` pe `BackBufferFormat` și `AutoDepthStencilFormat` + fallback automat `8 → 4 → 2 → 0` atât în Windowed, cât și în Fullscreen. Compilat `Metin2_Release.exe` x64 Release fără erori.
- **Benchmark comparativ client (`1280×720`, `WINDOWED 1`, A1↔B1↔C1):** M2Dev x64 folosește mai puțin VRAM (`120,53 MB` vs `246,89 MB` MartySama), amprentă totală RAM+VRAM mai mică (`580,30 MB` vs `617,81 MB`) și CPU practic egal (`27,39 s` vs `28,48 s`). Date complete în `BENCHMARKS.md`.
- **Stare deploy:** `main` și binarele instalate în `m2dev-server/` / `m2dev-client/` au rămas neatinse (gata pentru review și deploy coordonat).

## Mediu de test & referință — MartySama 5.9 DX9Ex (2026-12-06)

- **Stare curentă:** Instanță funcțională completă în VirtualBox (`MartySama59`, FreeBSD 15.0 64-bit, binare server `clang++ -m32`), complet izolată de M2Dev (`127.0.0.1:10022` SSH, `127.0.0.1:13306` MariaDB via SSH tunnel, `127.0.0.1:30001–30019` AUTH/CH1–CH4/CH99, `PROXY_IP: 127.0.0.1`). Client DX9Ex compilat local (`Release|Win32`, VS 2026 / `v145`) în `#MartySama 5.9 DX9Ex/Client_MartySama/S3llMetin2-v24.0.0.0/metin2client.exe` (`WINDOWED 1`). `TEST_SERVER: 0` pe toate canalele; conturi test `admin` (`[CoMa]TKF` = `IMPLEMENTOR`, `AndriiPopa` = `HIGH_WIZARD`) și `test` (jucător normal). Jurnal detaliat în `CHANGELOG_MARTYSAMA.md`.
- **Fix-uri și optimizări notabile din MartySama 5.9 DX9Ex (referință / sursă de inspirație pentru M2Dev):**
  - *Rețea, lag și event loop:* `ENABLE_GOTO_LAG_FIX` (evită spike-urile de lag la `Goto`/teleport pe aceeași hartă prin gestionare optimizată a view-ului în `char.cpp`/`entity_view.cpp`/`entity.h`), `ENABLE_CHANNEL_STATUS_CACHE` (previne flood-ul de query-uri la cererile de status channel), `ENABLE_REDUCED_ENTITY_VIEW` (reduce traficul de entități), `ENABLE_REGEN_RENEWAL` (implementat în `regen.cpp`/`char.cpp`, dezactivat implicit în `CommonDefines.h` — reprogramează regen-ul după distrugerea mobilor în loc de polling la fiecare secundă).
  - *Securitate & integritate sesiune:* `@fixme353` (`CanUseLoginByKey` / `LoginKey` exploit — blochează relogarea prin `LoginKey` după ban/disconnect), `ENABLE_PORT_SECURITY` (restricție P2P/admin), `ENABLE_CHECK_SELL_PRICE` (protecție preț vânzare vs cumpărare), `ENABLE_GUILD_TOKEN_AUTH`, `ENABLE_MOVE_CHANNEL` blocat în dungeon-uri, `ENABLE_ITEM_SAFE_FLUSH`, `ENABLE_DB_SQL_LOG`, fix `Empire` account IDs, fix `DO_YOU_SELL_ITEM` double Yang, fix `Safebox` (parolă lipsă și curea echipată).
  - *Stabilitate & gameplay server:* `ENABLE_KILL_EVENT_FIX` (fix 0 exp / evenimente multiple `when kill`), `ENABLE_MESSENGER_REMOVE_SYNC` (ștergere prieten sincronizată la ambele părți), `ENABLE_ITEM_AUTOSTACK_EX` (auto-stack la cumpărare/crafting/creare), `ENABLE_ITEM_DS_INVENTORY_PROCESS`, `ENABLE_DS_GRADE_MYTH`, `ENABLE_CHEQUE_SYSTEM` + `ENABLE_WON_EXCHANGE_WINDOW`, `ENABLE_ITEM_GROUND_EX`, fix `event_cancel` dangling, fix `polymorph` P grade, fix `DoSetTypes::ALIGNMENT`, fix `guild land object cleanup`, fix atacuri ratate de pe mount la viteză mare.
  - *Client DX9Ex & performanță:* reducerea RAM-ului client prin mutarea resurselor direct în GPU (D3D9Ex), `ENABLE_AREA_OPTIMIZATION` (optimizare zone), optimizare `TextLine`, suport MSAA 8×, eliminare `SpeedGrass`, `ENABLE_MODEL_LOD_LOAD` (toggle LOD), `ENABLE_MULTI_ITEM_PICK` (ridicare multiplă cu `Z`), `__BL_OFFICIAL_LOOT_FILTER__`, fix-uri `SpeedTree` (textură lipsă), DDS header și `nullptr` checks pe pack/modele/resurse.
- **Diferențe comenzi GM (MartySama 5.9 vs M2Dev):** 127 comenzi comune identice (cu aceleași niveluri GM); MartySama are 16 comenzi suplimentare (`/add_rare_attr`, `/change_rare_attr`, `/autostack`, `/rewarp`, `/click_safebox`, `/force_logout`, `/poison`, `/bleeding`, `/big_notice_map`, `/notice_test`, `/big_notice_test`, comenzi Monarh, plus `/set ... cheque|won`) și 3 aliasuri scurte (`/ma`, `/mc`, `/mm`); M2Dev are în plus `/frog`, `/siege`, `/weeklyevent`. Notat în `ROADMAP.md` pentru revizuire și personalizare.

## Phase 4 Security (Lot 1) + Protecții Yang 64-bit (2026-12-06)

- **Commit și branch:** `de461e5` pe `fix/security-hardening` (`mt2dev-server-src-worktrees/security-hardening`, pornit din `main` `906b15b`).
- **Remediate:** SQL Injection prin `GetClientVersion()` și alte câmpuri ne-escaped în `src/game/log.cpp`; stack buffer overflow (`strcpy`) + null deref în `CClientManager::GetCommand` (`db/ClientManagerPlayer.cpp`, `db/ItemAwardManager.cpp`); `sprintf` → `snprintf` (`char_item.cpp`, `DragonSoul.cpp`, `cube.cpp`, `db/ClientManager.cpp`); verificări Yang 64-bit contra overflow/underflow în `char.cpp`, `exchange.cpp` (previne dispariția Yang-ului la trade > 2kkk) și `shop.cpp` (`dwPrice *= 3` + `m_pkPC` overflow).
- **Build & Stare:** `game.exe` și `db.exe` Windows x64 Release au compilat fără erori. `main` și binarele instalate în `m2dev-server/` nu au fost încă înlocuite. Detalii complete cu `[Gemini]` în `CHANGELOG.md`.

## Fix RAM/GPU (`CSpeedTreeWrapper`) și UI (`ShopDialog`/`CubeWindow`) în client (2026-12-06)

- **RAM/GPU C++ (`1f3958f`, branch `fix/client-stability`):** Rupt ciclul `std::shared_ptr` din `SpeedTreeWrapper.h`/`.cpp` (`m_pInstanceOf` trecut la `std::weak_ptr<CSpeedTreeWrapper>` + eliberare sigură `m_pLeafVertexBuffer` în destructor) care împiedica apelarea `~CSpeedTreeWrapper()` la fiecare warp și scurgea permanent Vertex/Index Bufferele GPU + `CSpeedTreeRT`. Adăugat și `RAW_DeallocateSplats()` în `CTerrain::Clear()` (`AreaTerrain.cpp`). Compilat `Metin2_Release.exe` x64 Release fără erori.
- **UI Python (`m2dev-client/assets/root/`):** Rupt ciclul `RadioButtonGroup ↔ Button` în `ui.py` (`__mem_func__` + `Destroy()`), curățate `smallRadioButtonGroup`/`middleRadioButtonGroup` în `uishop.py` (`ShopDialog.Destroy`) și curățate event-urile/referințele `materialSlots`, `resultSlots`, `contentScrollbar` în `uicube.py` (`CubeWindow.Destroy`). Verificat `py_compile` și reconstruit `pack/root.pck` cu `PackMaker.exe`.
- **Deploy & Rollback:** Noul `Metin2_Release.exe` și `pack/root.pck` au fost instalate în `m2dev-client/`, cu backup anterior în `_backup_client_mem_20261206/`. Detalii cu `[Gemini]` în `CHANGELOG.md`. Rămâne de re-măsurat retenția RAM/GPU la 12 teleportări.

## Punct de continuare — memoria UI și SQL în joc (2026-12-06)

- **Acord și limită.** Utilizatorul a aprobat punctele 3 și 4, memoria clientului și SQL-ul rămas în runtime. A cerut să nu repetăm benchmarkul de memorie pe buildul GAME cu fixul Joan (`5a915ce`). Folosim copia izolată, clientul în windowed și documentăm schimbările în changelog cu `[OpenAI]`.
- **Memorie, diagnostic confirmat.** Pe GAME `906b15b` și clientul de diagnostic cu `CFlare` corectat (`c9d45c8`), 12 warp-uri A1–B1 pe același core au crescut ferestrele vechi de rafinare Dragon Soul de la 2 la 12 și referințele la imagini de la 3.314 la 4.103. Colectarea Python explicită a redus ferestrele la 1 și referințele la 3.234. RAM privată a rămas la aproximativ 448,5 MiB, iar GPU dedicat la 116,24 MiB. Date în `.network-sql-playtest/warp-ui-gc-20261206/same`.
- **Memorie, remediere testată.** Worktree `C:/Users/djseb/.codex/worktrees/client-ui-cleanup/m2dev-client`, ramura `fix/ui-warp-cleanup`, commit `ce96e35d`. Patchul rupe legăturile dintre inventar și rafinarea Dragon Soul în `assets/root/uiinventory.py` și `assets/root/uidragonsoul.py`. Sintaxa și 12 teleportări windowed au trecut pe același GAME de referință. După patch, inventarul, Dragon Soul și rafinarea au rămas la câte o instanță înainte de colectarea forțată. Creșterea referințelor la imagini a scăzut de la +789 la +240. RAM privată a continuat să crească cu +33,69 MiB, iar GPU dedicat cu +24,60 MiB. `ShopDialog` și `CubeWindow` au crescut fiecare de la 2 la 12 instanțe și sunt o pistă separată. Rezultatul comparativ este `.network-sql-playtest/warp-ui-cleanup-20261206/ui-comparison.json`. Fișierele clientului izolat au fost restaurate și verificate prin hash.
- **SQL, primul lot gata de revizuire.** Worktree `C:/Users/djseb/.codex/worktrees/sql-guild-create/mt2dev-server-src`, ramura `fix/guild-create-sql`, commit `14ff275`. Crearea breslei are un singur `INSERT` sincron în loc de `SELECT` și `INSERT`. Migrarea `deploy/mariadb/guild-name-unique.sql` este necesară înainte de deploy. Buildul GAME și testele native din `.network-sql-playtest/sql-flows-20261206-retry` au trecut pentru creare (200.000 Yang și itemul 70101 consumate o singură dată, 15 grade și lider în SQL) și refuzul unui duplicat cu altă capitalizare, cu soldul și itemul intacte. Rămân 7 apeluri blocante din inventarul anterior, dintre care unul la crearea breslei. Migrarea a fost aplicată doar pe clona izolată.
- **Verificare rămasă în joc.** Plata din questul original al schimbării imperiului rămâne de confirmat. Prima încercare a ajuns la alegerea regatului înainte de terminarea încărcării questurilor, a doua a expirat la selectarea personajului, iar ultima s-a oprit în verificarea bootului GAME. Harnessul `.network-sql-playtest/sql-flows-playtest.ps1` folosește `-OnlyEmpire`, așteaptă `GLOBAL_TIME` din procesul curent până la 90 s și lasă încă 4 s după intrare înainte de a folosi itemul. Varianta cu termenul extins este de rulat. Toate serviciile izolate au fost oprite după teste. Cele două apeluri pentru redenumirea din quest și apelurile de imperiu rămân sincrone. Apelul pentru terenuri rămâne legat de eliminarea sistemului.

## Poziția clientului după teleportarea în Joan (2026-12-06)

- Serverul rezolvă poziția accesibilă în `CInputDB::PlayerLoad`, înainte de pachetul inițial. `CInputLogin::Entergame` folosește aceeași poziție. Patchul este în `5a915ce`, pe ramura `fix/warp-spawn-position`. Buildul a rulat numai în copia izolată.
- Clientul actual, în windowed, a verificat warpul din Joan și warpul valid către A1 fără input de mișcare. În Joan, packetul a indicat direct `(90800, 111400)` și personajul a stat la Z `20097,582`, cât terenul. La A1, destinația `(470100, 951900)` s-a păstrat și Z a fost `19858,750`. Logurile comparației sunt în directoarele `.network-sql-playtest/warp-spawn-20261206-baseline` și `.network-sql-playtest/warp-spawn-20261206-verified`.

## Retest CFlare și înălțimea din Joan (2026-12-06)

- Commitul `c9d45c8` pe `diag/client-warp-memory` eliberează obiectele și referințele `CFlare` la reinițializare și distrugere. Două benchmarkuri windowed în copia izolată au confirmat 8 referințe stabile, față de 48 → 208 înainte. RAM privată și GPU dedicat au continuat să crească. Buildul a rămas în ramura de diagnostic. Rezultate și date brute în `BENCHMARKS.md`.
- În Joan, după corecția destinației, personajul rămâne la Z `0` în repaus, cu înălțimea hărții `20097,582`. Un pas setează Z la înălțimea hărții. Ipoteza despre înălțime este confirmată prin măsurare pentru warpul din captură. Logul este `cross/joan-height.log` din retest.

## Memoria clientului și teleportarea în Joan (2026-12-06)

- Diagnostic client în worktree-ul `C:/Users/djseb/.codex/worktrees/client-warp-memory/m2dev-client-src`, ramura `diag/client-warp-memory`, commit `def3ddd`. Buildul a rulat doar pe copia izolată și a fost retras după test. La 70 s pe A1, retenția după cinci ture suplimentare a fost +30,58 MiB RAM privată și +24,26 MiB GPU dedicat pe același core, respectiv +31,95 MiB și +24,34 MiB între core-uri. Inventarul confirmă o scurgere în `CFlare::Init` și arată acumulare de referințe UI. Legătura cu întreaga creștere de memorie rămâne de măsurat. Vezi `BENCHMARKS.md`.
- Pentru ecranul gri la sosirea în Joan, serverul corectează `(8000, 162500)` la `(90800, 111400)` după ce trimite coordonatele inițiale clientului. Încărcarea în jurul punctului vechi poate lăsa actorul cu înălțimea `0` până la mișcare. Redirecționarea este confirmată în log, iar înălțimea și poziția camerei în frame-ul afectat rămân de măsurat.

## Conectarea clientului local după deploy (2026-12-06)

- Intrarea „Metin2” din `m2dev-client/assets/root/serverinfo.py` și packul instalat folosesc `192.168.1.62`, adresa LAN pe care ascultă AUTH și CH1. Clientul actual în windowed a finalizat handshake-ul live și a primit `NOID` pentru un cont fictiv. Backupul configului și packului anterior este în `_backup_client_endpoint_20261206_004310`.

## Deploy activ din main și migrare InnoDB (2026-12-06)

- Serverul instalat în `m2dev-server` folosește buildurile GAME/AUTH și DB Windows x64 Release din `main` (`906b15b`). Acest build include atât ramura SQL, cât și fixurile de stabilitate și networking din `0828d6a`. DB, AUTH, CH1 core1–3 și CH99 au pornit. DB și P2P ascultă local. Clientul curent în windowed a intrat în Map1 pe copia izolată.
- Tabelele active `player`, `player_index`, `player_deleted`, `item_award` și `guild_member` au fost convertite la InnoDB. Backupul restaurat și verificat este `_backup_main_deploy_20261206_002925/mariadb-before-deploy.sql`. În același director se găsesc executabilele/configurațiile anterioare, checksum-urile și dovada listenerelor. Detalii și rollback în `CHANGELOG.md`.

## Regula de documentare a intervențiilor

- Consemnează în `CHANGELOG.md` intervențiile tehnice, inclusiv commiturile, integrările, buildurile, instalările și migrările. Marchează cu `[OpenAI]` doar intrările din changelog pentru schimbările făcute în proiect.

## 2026-12-06 — Integrare locală în main

- Ramura serverului `fix/network-sql-hardening` (`ffeea7c`) a fost integrată în `main` prin commitul de merge `8712ba3`. Conținutul rezultat este identic cu ramura testată. Verificarea Git a confirmat un worktree curat. Fără push, deploy sau migrare SQL în această intervenție.

## SQL pentru schimbarea imperiului și invitațiile de breaslă (2026-12-06)

- Branch local `fix/network-sql-hardening`, worktree separat `C:/Users/djseb/.codex/worktrees/sql-runtime/mt2dev-server-src`, vârf `ffeea7c`. Inventarul are 21 de apeluri `DirectQuery`, dintre care 13 la pornire și opt în timpul jocului. Rămân trei pentru imperiu, două pentru crearea breslelor, două pentru redenumirea din quest și unul pentru terenuri. Terenurile sunt amânate pentru intervenția separată de eliminare.
- `65182a2`, `src/game/char_change_empire.cpp`, `src/db/ClientManager.cpp`. Schimbarea imperiului verifică sloturile contului și apartenența la breaslă ori logodnă într-o singură tranzacție. Imperiul și contorul sunt confirmate împreună. Questul continuă să primească sincron rezultatul înainte să retragă Yang-ul sau itemul. DB verifică InnoDB pentru `change_empire`. Testul SQL a verificat al patrulea slot, refuzurile, rollbackul cu eroare injectată în contor și reîncercarea. Clientul curent în windowed a confirmat refuzul pentru membrul de breaslă; succesul este verificat la nivel SQL, iar plata din quest rămâne de verificat în joc. Dovezi în `empire-sql-results.txt` și `empire-windowed-results.txt`. Rollback binar la `a124c33`.
- `aee4614`, `src/libsql/AsyncSQL.cpp` și `AsyncSQL.h`. Conectarea workerului și setarea charsetului de pe firul principal puteau folosi simultan aceeași sesiune MariaDB. Un lock per sesiune protejează inițializarea, schimbarea charsetului și query-ul. Startupul DB/AUTH/GAME a trecut cu configurațiile English și Brazil, după două încercări eșuate pe versiunea anterioară. Rollback binar la `65182a2`.
- `ffeea7c`, `src/game/guild.cpp` și `guild.h`. Cooldownul pentru localizarea Brazil este citit pe worker atât la invitare, cât și la acceptare. Revenirea verifică sesiunea, permisiunile și invitația încă activă. O eroare SQL refuză operația. Testul cu doi clienți actuali, amândoi în windowed, a verificat refuzul cu cooldown activ și acceptarea după scoaterea acestuia, urmată de confirmarea membrului în SQL. Dovadă în `guild-invite-results.txt`. Rollback binar la `aee4614`.
- DB și GAME Windows x64 Release au compilat. Testele au rulat exclusiv pe copia izolată, care a fost oprită. Setările English, packurile și fixture-urile au fost restaurate. Implementarea testată cere build și restart coordonat pentru DB/AUTH/GAME. Deployul original `fix/stability-fixes` din changelog aparține unei linii separate.

## Deploy local binare compilate x64 — GAME și Client (2026-12-06)

- **Binare instalate live.** `game.exe` din `fix/stability-fixes` (`0828d6a`) a fost copiat în `m2dev-server/share/bin/game.exe`, `channels/auth/game_auth.exe`, `channels/channel1/core1–3` și `channels/channel99/core1`. `Metin2_Release.exe` din `fix/client-stability` (`899ec0a`) a fost copiat în `m2dev-client/Metin2_Release.exe` (cu `WINDOWED 1` verificat în `config/metin2.cfg`).
- **Stare DB.** `db.exe` original a fost păstrat intenționat, deoarece tabelele `player`, `player_index`, `player_deleted`, `item_award` și `guild_member` din baza instalată sunt încă pe `Aria` (noul `db.exe` din `fix/stability-fixes` necesită `InnoDB`).
- **Arhitectură & Renderer.** Toate binarele (`game.exe`, `db.exe`, `Metin2_Release.exe`) sunt Windows **x64 (64-bit)**; clientul folosește **Direct3D 9Ex**.
- **Server pornit & Backup.** Serverul rulează cu noile binare `game.exe` (porturile `3306`, `9000`, `11000`, `11011–11013`, `11991`, `12000` verificate `LISTEN`). Backup-ul originalelor este în `_backup_bin_20261206/`. Jurnalul complet al modificărilor este în `CHANGELOG.md`.

## SQL pentru hot backup, locale și ID-ul de cont (2026-12-06)

- Commit local `a124c33` pe `fix/network-sql-hardening`. Au rămas 24 de apeluri `DirectQuery`, față de 73 în inventarul inițial. Cele 13 apeluri de la pornire încarcă schema, datele și cache-urile înainte de event loop. Cele 11 în runtime sunt cinci pentru schimbarea imperiului, trei pentru creare și invitații în breaslă, unul pentru terenuri și două pentru redenumirea din quest.
- `src/db/HB.cpp`, `HB.h` și `Main.cpp`. Crearea tabelei orare și scrierea copiei folosesc workerul hot backup în aceeași ordine. Schema este copiată cu `CREATE TABLE LIKE`, iar o eroare permite reîncercarea după 60 de secunde. Testul SQL a verificat schema, copia și repetarea scrierii. Codul curent păstrează hot backup-ul dezactivat, deci nu s-a verificat declanșarea dintr-un save de caracter. Dovadă în `hotbackup-sql-results.txt`.
- `src/game/config.cpp`. O singură citire de locale înlocuiește interogările suplimentare de skill power la pornirea AUTH/GAME. Copia izolată a pornit cu override-uri și cu fallback implicit. O valoare invalidă a fost respinsă la inițializare. Dovadă în `locale-snapshot-results.txt`.
- `src/game/char_change_empire.cpp`, `CHARACTER::GetAID`. Reutilizează ID-ul contului deja autentificat. DB și GAME Release au compilat și au pornit. Windows a anulat lansarea clientului pentru testul acestui accessor, deci verificarea lui în joc rămâne deschisă.
- Instalarea cere build și restart pentru DB și GAME/AUTH. Rollbackul binar revine la `ae345fb`. Copia izolată a fost oprită, trigger-ele de test verificate ca absente și pack-ul original restaurat în ambele copii de client. Serverul original nu a primit deploy sau migrare.

## Optimizări Networking (Phase 3) în `libthecore` și GAME (2026-12-06)

- **Commit și branch.** Commit local `0828d6a` pe `fix/stability-fixes` (worktree `mt2dev-server-src-worktrees/stability-fixes`, după `0300e1d`).
- **Modificări aplicate:**
  - `src/libthecore/fdwatch.cpp` (backend `__USE_SELECT__` / Windows): implementat suport real pentru `oneshot` pe `FDW_WRITE` prin bit intern `FDW_WRITE_ONESHOT (0x10)` în `fd_rw[idx]`. La livrarea `FDW_WRITE`, socket-urile oneshot (`DESC` și `CPeerBase`) sunt scoase din `wfd_set` (păstrând neschimbate socket-urile persistente precum `desc_client.cpp:102`), eliminând trezirea inutilă a lui `select()` și apelurile `ProcessOutput()`/`Send()` în gol la 60 Hz.
  - `src/game/main.cpp` (`idle()`): intercalat `io_loop(main_fdw)` la fiecare 5 pulse-uri în timpul recuperării `while (passed_pulses--)`, prevenind starvația de rețea sub lag.
- **Build și impact.** Buildurile `game.exe` și `db.exe` Windows x64 Release au trecut fără erori. Protocolul și schema SQL rămân neschimbate; necesită înlocuirea/restartul binarelor GAME/AUTH și DB și verificare în joc (login, chat, teleportare între core-uri) + comparație față de `BENCHMARKS.md`.
- **Rollback.** Revino asupra commitului `0828d6a` pe `fix/stability-fixes` sau păstrează binarele din `0300e1d`.

## Optimizări CPU și RAM (Phase 3 — lot 2) în `sectree.h` și `char_state.cpp` (2026-12-06)

- **Commit și branch.** Commit local `0300e1d` pe `fix/stability-fixes` (worktree `mt2dev-server-src-worktrees/stability-fixes`, după `5145f9f`).
- **Modificări aplicate:**
  - `src/game/char_state.cpp` (`CHARACTER::StateMove`): eșalonat apelul `UpdateSectree()` pe cele 16 pulse-uri prin `((thecore_pulse() + static_cast<DWORD>(GetVID())) & 15) == 0`, păstrând aceeași frecvență per jucător dar eliminând spike-ul sincron de CPU în zone aglomerate.
  - `src/game/sectree.h` (`SECTREE::ForEachAround`): pre-calculată dimensiunea totală a entităților din `m_neighbor_list` și apelat `collector.result.reserve(total)` (reentrant-safe), eliminând realocările multiple ale vectorului snapshot.
- **Build și impact.** Buildul `game.exe` Windows x64 Release a trecut fără erori. Protocolul și schema SQL rămân neschimbate; necesită înlocuirea/restartul binarului GAME/AUTH și verificare comparativă în joc față de `BENCHMARKS.md`.
- **Rollback.** Revino asupra commitului `0300e1d` pe `fix/stability-fixes` sau păstrează binarul din `5145f9f`.

## SQL asincron pentru războaie, conducerea breslei și căsătorii (2026-12-06)

- Branch local `fix/network-sql-hardening`, worktree separat `C:/Users/djseb/.codex/worktrees/sql-runtime/mt2dev-server-src`. Situația la commitul `ae345fb` este 29 de apeluri directe, 13 în DB și 16 în GAME/AUTH, față de 41 înainte de cele trei intervenții. Numărul include apeluri de la pornire. Testele au folosit MariaDB și serviciile din `.network-sql-playtest`, cu executabilul instalat al clientului în mod fereastră.
- `3edcd25`, `src/db/GuildManager.cpp` și rutarea din `ClientManager.cpp` / `ClientManagerGuild.cpp`. Rezervările și pariurile așteptau SQL pe firul DB. Workerul confirmă atomic rezervarea și taxa ambelor bresle, respectiv pariul și totalul. Citirea de recuperare la boot este agregată. Dacă legătura SQL cade înainte de răspuns, DB verifică rezultatul salvat. O verificare care eșuează lasă operația în așteptare și scrie în log. Tabelele de război erau deja InnoDB. Testul nativ a verificat declarația, acceptarea, pornirea programată, un pariu, rollbackul cu rambursare și refuzul unui pariu duplicat. Testul SQL cu taxă de 25.000 a confirmat debitarea o singură dată și rollbackul ambelor solduri. Copia de test nu avea core-ul de hartă 99, deci lupta și plata câștigurilor rămân de verificat. Rezultate în `guild-war-results.txt` și `guild-paid-results.txt`. Rollback binar la `2bfebe8`.
- `9fc9e1a`, `CGuildManager::ChangeMaster`. Cele trei scrieri sincrone puteau lăsa liderul și gradele în stări diferite. Tranzacția pornește pe worker după validarea liderului actual și a celor doi membri. Core-urile sunt notificate după commit. `deploy/mariadb/guild-leadership-innodb.sql` schimbă motorul `guild_member` în InnoDB și a fost aplicată exclusiv pe copia izolată, cu DB oprit. Testul nativ a confirmat rollbackul după eroare la scrierea gradelor și apoi actualizarea tuturor celor trei valori. Rezultate în `guild-leadership-results.txt`. Rollback binar la `3edcd25`, cu restaurarea motorului din backup ca operație separată dacă este necesară.
- `ae345fb`, `src/db/Marriage.cpp` și `Marriage.h`. Workerul SQL ordonează scrierile, iar notificările către GAME urmează confirmării DB. Rezervarea celor doi parteneri previne cereri concurente în cadrul aceluiași proces DB. Au fost verificate o eroare INSERT, reîncercarea, înregistrarea căsătoriei și eliminarea ei. Rezultate în `marriage-results.txt`. Inițializarea rămâne sincronă înainte de event loop. Pentru rollback se folosește DB din `9fc9e1a`.
- Instalarea acestor trei commituri cere build și restart al procesului DB. Copia originală nu a primit deploy sau migrare. Capacitatea pentru 1.000–2.000 de jucători rămâne de măsurat.

## Optimizări CPU și RAM (Phase 3 — lot 1) în `libthecore` și GAME (2026-12-05)

- **Commit și branch.** Commit local `5145f9f` pe `fix/stability-fixes` (worktree `mt2dev-server-src-worktrees/stability-fixes`, după `7a97839`).
- **Modificări aplicate:**
  - `src/libthecore/fdwatch.cpp` (backend `__USE_SELECT__` / Windows): introdus `fdwatch_check_fd_by_idx(fdw, idx)` și apelat direct în `fdwatch()` și `fdwatch_check_event()`, eliminând căutarea liniară `fdwatch_get_fdidx` din bucla de polling (`O(N²) → O(N)` per tick).
  - `src/game/char_manager.cpp` (`CHARACTER_MANAGER::Update`): reutilizarea capacității a doi vectori `static CHARACTER_VECTOR` (`s_vecPC`, `s_vecState`) și bucle `for` directe în locul alocărilor `std::vector` + `std::bind` la fiecare tick (`60 Hz`).
- **Build și impact.** Buildurile `game.exe` și `db.exe` Windows x64 Release au trecut fără erori. Protocolul și schema SQL rămân neschimbate; necesită înlocuirea/restartul binarelor GAME/AUTH și DB și măsurare comparativă față de `BENCHMARKS.md`.
- **Rollback.** Revino asupra commitului `5145f9f` pe `fix/stability-fixes` sau păstrează binarele din `7a97839`.

## Fixuri stabilitate și D3D9Ex în client (2026-12-05)

- **Commit și branch.** Commit local `899ec0a` pe `fix/client-stability` în `m2dev-client-src` (worktree separat `m2dev-client-src-worktrees/client-stability`, pornit de la `main` `a755511`).
- **Modificări confirmate și aplicate:**
  - `src/SpeedTreeLib/SpeedTreeWrapper.cpp`: verificări `!IsEmpty()` pe `m_BranchImageInstance`, `m_CompositeImageInstance` și `m_ShadowImageInstance` înainte de `GetTextureReference().GetD3DTexture()`, plus `if (!pResource) return false;` în `LoadTexture` (elimină crash-uri când lipsește o textură de arbore).
  - `src/SpeedTreeLib/SpeedGrassWrapper.cpp`: verificări null pe `pImage` și `GetTexturePointer()` înainte de `GetD3DTexture()`.
  - `src/EterLib/GrpImageTexture.cpp` (`CreateFromSTB` și `CreateFromDecodedData`): înlocuit `D3DPOOL_MANAGED` (care eșuează cu `D3DERR_INVALIDCALL` pe `Direct3DCreate9Ex`) cu staging `D3DPOOL_SYSTEMMEM` → `UpdateTexture` în `D3DPOOL_DEFAULT`, cu copiere per rând respectând `rect.Pitch` (elimină coruperea texturilor non-DDS și eșecul încărcării PNG/JPG/TGA).
- **Build și impact.** Buildul `UserInterface` (`build/bin/Release/Metin2_Release.exe`) a trecut fără erori. Nu afectează protocolul sau serverul; pentru instalare necesită copierea `Metin2_Release.exe` în directorul clientului (`m2dev-client/`) și test în mod fereastră (`WINDOWED 1`). Clientul instalat și `main` rămân neatinse.
- **Rollback.** Revino asupra commitului `899ec0a` pe `fix/client-stability` sau păstrează executabilul `Metin2_Release.exe` anterior.

## Al doilea lot fixuri stabilitate, securitate și combat în GAME (2026-12-05)

- **Commit și branch.** Commit local `7a97839` pe `fix/stability-fixes` (worktree `mt2dev-server-src-worktrees/stability-fixes`, după `1671029`).
- **Modificări confirmate și aplicate:**
  - `src/game/constants.cpp` (`aiPolymorphPowerByLevel`): adăugat elementul pentru nivelul 0 (`10`), astfel încât tabelul să aibă toate cele 41 de valori (`0..40`) și Polymorph P (nivel 40) să returneze `100` în loc de `0`.
  - `src/game/char_item.cpp`: înlocuit bitwise OR (`|`) cu logical OR (`||`) la verificarea vnum-urilor `50200`/`71049`.
  - `src/game/questmanager.cpp` (`CQuestManager::Kill`): adăugate verificări null pentru `ch = GetCurrentCharacterPtr()`, `pPC` după re-obținere și `GetPC(leader->GetPlayerID())` înainte de dereferențierea `*pLeaderPC` (elimină crash-uri `game.core`).
  - `src/game/shop_manager.cpp` (`CShopManager::Sell`): calculul prețului mutat în `int64_t` (`llPrice`, `llTax`) cu verificare `llPrice < 0 || GOLD_MAX <= nTotalMoney` înainte de conversia la `DWORD`, prevenind overflow pe 32-bit la `dwPrice *= bCount`.
  - `src/game/cmd_gm.cpp` (`do_disconnect`): trimite `GD::DC` către DB cu `d->GetAccountTable().login` înainte de `DestroyDesc(d)`, invalidând `LoginKey`-ul din `m_map_pkLoginData` la `/dc`.
- **Build și impact.** Buildurile `game.exe` și `db.exe` Windows x64 Release au trecut fără erori. Protocolul clientului și schema SQL rămân neschimbate; instalarea necesită înlocuirea/restartul binarelor GAME/AUTH și DB (și test funcțional în joc). Serverul instalat rulează în continuare cu binarele anterioare.
- **Rollback.** Revino asupra commitului `7a97839` pe `fix/stability-fixes` sau păstrează binarele anterioare.

## Lot fixuri stabilitate și integritate în GAME și DB (2026-12-05)

- **Commit și branch.** Commit local `1671029` pe `fix/stability-fixes` (worktree `mt2dev-server-src-worktrees/stability-fixes`, după `b7e1fb1`).
- **Modificări confirmate și aplicate:**
  - `src/game/building.cpp` (`CLand::DeleteObject`): salvează `dwVID = pkObj->GetVID()` înainte de `M2_DESTROY_CHARACTER` și apelează `m_map_pkObjectByVID.erase(dwVID)` în loc de `dwID`, eliminând pointerul dangling după `M2_DELETE(pkObj)`.
  - `src/game/input_login.cpp` (`CInputLogin::Empire`): respinge pachetul dacă `p->bEmpire < 1` sau `r.id == 0` (închide conexiunea cu `PHASE_CLOSE`).
  - `src/game/cmd_gm.cpp` (`do_set`, alignment): corectează calculul de la `amount - ch->GetRealAlignment()` la `amount - tch->GetRealAlignment()`.
  - `src/db/ClientManager.cpp` (`RESULT_SAFEBOX_CHANGE_PASSWORD`): când `uiNumRows == 0` și parola veche este `"000000"`, inserează rândul în `safebox` (`INSERT INTO safebox (account_id, size, password) VALUES(..., 1, ...)`).
- **Verificate ca deja rezolvate în M2Dev:** `MessengerManager` remove sync (`MR-3`), `AsyncSQL` `uiSQLErrno` (rescris în `fix/network-sql-hardening`), `SafeboxCheckin` curea echipată (`ITEM_BELT && IsEquipped()`).
- **Build și impact.** Buildurile `game.exe` și `db.exe` Windows x64 Release au trecut fără erori. Protocolul clientului și schema SQL rămân neschimbate; instalarea necesită înlocuirea/restartul binarelor GAME/AUTH și DB. Serverul instalat rulează în continuare cu binarele anterioare.
- **Rollback.** Revino asupra commitului `1671029` pe `fix/stability-fixes` sau păstrează binarele din `b7e1fb1` / `9fc9e1a`.

## Fix `event_cancel` dangling pointer în GAME (2026-12-05)

- **Problemă și root cause.** În `src/game/event.cpp`, `event_process` elibera `pElem` prin `cxx_q.Delete(pElem)` înainte de a apela callback-ul `the_event->func(...)`, lăsând `the_event->q_el` să pointeze către memoria eliberată. Dacă `event_cancel`, `event_processing_time` sau `event_time` era apelat în timpul execuției callback-ului (sau printr-o referință duplicată după anulare/distrugere), `event->q_el` genera use-after-free.
- **Soluție.** Commit local `b7e1fb1`, branch `fix/stability-fixes` (worktree separat `mt2dev-server-src-worktrees/stability-fixes`, pornit de la `fix/network-sql-hardening` `9fc9e1a`). `src/game/event.cpp` resetează `q_el = NULL` imediat după `cxx_q.Delete(pElem)` în `event_process` (după calculul `event_processing_time`), la anulare în `event_cancel` și înainte de `cxx_q.Delete(pElem)` pe ramura `pElem->bCancel` și în `event_destroy`. Toate referințele `q_el` au fost verificate ca fiind locale în `event.cpp`/`event.h`.
- **Verificare și impact.** Buildul `game` Windows x64 Release (`build/bin/Release/game.exe`) a trecut fără erori. Nu afectează protocolul clientului sau schema SQL; necesită recompilare și restart doar pentru binarele GAME/AUTH la instalare. Serverul instalat rulează în continuare cu binarele existente; smoke testul în joc rămâne de executat la instalarea lotului.
- **Rollback.** Revino asupra commitului `b7e1fb1` în branchul `fix/stability-fixes` sau păstrează binarul anterior din `9fc9e1a`.

## Ștergere de personaje, premii, membri de breaslă și intervale de iteme (2026-12-05)

- Commit local `2bfebe8`, branch `fix/network-sql-hardening`. Migrarea `deploy/mariadb/player-award-delete-innodb.sql` a fost aplicată numai bazei izolate. `player_deleted` și `item_award` folosesc InnoDB în test. La pornire, DB verifică și `player`, `player_index` și `item`. Pentru o instalare se aplică migrările cu DB oprit și backup verificat. Rollbackul binarului folosește buildul anterior, iar restaurarea motoarelor și a datelor este o operație separată.
- `ClientManagerPlayer.cpp` mută arhivarea, eliberarea slotului, ștergerea personajului și ștergerea itemelor sale în aceeași tranzacție. Verifică apartenența la cont și blochează încărcarea personajului cât timp ștergerea este în curs. Salvările din cache sunt puse înaintea tranzacției în același worker. Curățarea questurilor, afectelor, listei de prieteni și a altor referințe auxiliare rămâne asincronă după commit.
- `ClientManager.cpp` și `ItemAwardManager.cpp` pun marcarea premiilor ca livrate și inserarea itemelor alocate în aceeași tranzacție. Încărcările depozitului sunt serializate pe cont, iar răspunsul clientului folosește numai premiile confirmate. Testul funcțional a exercitat Mall și aceeași cale SQL este folosită de safebox. Deschiderea safebox-ului prin questul negustorului nu a fost verificată în acest lot.
- `ItemIDRangeManager.cpp`, `Peer.cpp` și `ClientManager.cpp` verifică asincron intervalele active și de rezervă returnate când se deconectează un core. Reatribuirea ține cont de ultimul ID observat, de SQL și de cache; se verifică suprapunerea cu intervalele celorlalte core-uri. `ClientManagerGuild.cpp` și `GuildManager.cpp` mută încărcarea unei bresle noi și adăugarea membrilor pe worker. Înscrierea, retragerea și desființarea folosesc aceeași coadă pentru ordinea publicării.
- Buildul DB Windows x64 Release și verificările pe copia izolată, cu clientul actual în fereastră, au trecut. Eroarea injectată la ștergere a păstrat personajul, slotul și itemul și a lăsat arhiva goală; reîncercarea a arhivat și șters datele vizate. Eroarea la inserarea itemului de Mall nu a marcat premiul și nu a creat un item; reîncercarea și redeschiderea au confirmat un singur item. Crearea și desființarea breslei au fost confirmate în SQL. DB a recuperat ambele intervale de la core2, iar clientul a intrat pe core2 după restart. Dovezi în `.network-sql-playtest/delete-award-sql-results.txt` și `.network-sql-playtest/range-guild-results.txt`.
- Inventarul curent are 41 de locuri `DirectQuery`, 25 în DB și 16 în GAME/AUTH. Rămân operații de breaslă și război, căsătorii, câteva quest-uri și citiri de inițializare. Serviciile de test au fost oprite, trigger-ele pentru erori au fost scoase și pack-ul original a fost restaurat în copiile clientului. Serverul original rulează cu schema și binarele existente. Capacitatea pentru 1.000–2.000 de jucători rămâne de măsurat.

## Reload asincron și operații de construcții (2026-12-05)

- Commit local `377e024`, branch `fix/network-sql-hardening`. `src/db/ClientManagerBoot.cpp` grupează cele nouă citiri active de prototipuri SQL. La pornirea DB, o singură citire grupată verifică datele necesare. În joc, `QUERY_RELOAD_PROTO` face citirile pe worker și aplică rezultatele pe bucla DB. Inițializarea din fișiere și aplicarea rezultatelor rulează în continuare în bucla DB. Funcția neapelată `InitializeQuestItemTable` rămâne în sursă. Am corectat eliberarea memoriei la reloadul magazinelor și obiectelor.
- `src/db/ClientManager.cpp` citește lista GM și gazdele la pornire și folosește datele deja încărcate pentru bootul core-urilor. Reloadul citește cele două tabele pe worker și filtrează răspunsul după IP-ul public al fiecărui core. Verifică dimensiunea cererii și acceptă comanda GAME existentă fără payload. Editările directe în `gmlist` sau `gmhost` ajung în cache după `/reload a` sau repornirea procesului DB.
- Crearea și ștergerea construcțiilor folosesc coada care citește prototipurile pentru a păstra ordinea dintre mutații și snapshotul de reload. Schimbarea proprietarului terenului folosește aceeași coadă și transmite actualizarea după confirmarea SQL. Testarea în joc a acoperit construcția și ștergerea. Nu am exercitat separat cumpărarea terenului prin quest.
- Buildul DB Windows x64 Release a trecut. În copia izolată, clientul actual în fereastră a intrat în Map1, a executat `/reload p` și `/reload a`, a construit un obiect și l-a șters. Reloadul GM s-a încheiat în timpul blocării controlate a tabelei `shop`; prototipurile au fost primite după eliberarea lockului. Obiectul creat a fost confirmat în SQL și în logul GAME, iar după ștergere SQL a confirmat zero rânduri pentru ID. Dovezi în `.network-sql-playtest/reload-sql-verified.txt`.
- Inventarul curent are 50 de locuri `DirectQuery`, 34 în DB și 16 în GAME/AUTH. Cele două citiri sincrone agregate de la pornire și verificarea motoarelor de stocare înlocuiesc sau completează căile precedente. Lotul nu cere migrare nouă. Întreținerea live a datelor GM cere reload explicit. Pentru rollback se folosește binarul DB din `b2dd108`. Instanța originală rulează cu binarele și configurația existente. Copia izolată a fost oprită și pack-ul clientului a fost restaurat.

## Crearea asincronă a personajelor și operații DB conexe (2026-12-05)

- Commit local `b2dd108`, branch `fix/network-sql-hardening`. `deploy/mariadb/player-create-innodb.sql` convertește `player` și `player_index`. Scriptul a rulat numai în copia izolată, cu procesul Metin2 DB oprit. Numărul de rânduri din cele două tabele a rămas 3 și 9 imediat după conversie. `player_deleted` a rămas Aria. DB verifică la pornire dacă ambele tabele ale fluxului de creare folosesc InnoDB.
- `src/db/ClientManagerPlayer.cpp` mută crearea pe worker, într-o singură tranzacție. Citește și blochează slotul, verifică numele, inserează personajul și actualizează slotul înainte de confirmare. Păstrează pauza de 30 s după succes, limitează la o cerere în curs pe cont și la 64 de cereri în curs în total. `src/db/ClientManagerLogin.cpp`, `src/db/ClientManager.cpp` și `src/db/ClientManagerHorseName.cpp` mută și redenumirea la login, alegerea regatului, căutarea pentru moderare și citirea/scrierea numelui calului. Callbackurile sunt deținute de mesajul SQL și se execută pe bucla DB. În inventar au fost înlocuite 13 apeluri sincrone din 73 și s-a adăugat o verificare sincronă de schemă la pornire.
- Buildurile DB și GAME Windows x64 Release au trecut. Cu clientul actual în fereastră, au trecut crearea, alegerea regatului, o eroare injectată în actualizarea slotului cu rollback și reîncercare, două cereri pentru același slot, două conturi care aleg același nume pe core-uri diferite, redenumirea și intrarea în Map1, blocarea chatului unui personaj offline și citirea/actualizarea numelui calului la expirare. Dovezi în `.network-sql-playtest/bulk-sql-smoke-results.txt`, `bulk-sql-full-results.txt` și `bulk-sql-extras-results.txt` din același director.
- Primele rulări au afișat dialoguri `AttributeError` la închiderea clientului deoarece scriptul de test închidea aplicația din callbackul unei tranziții de UI. Scenariul a fost corectat și testele au fost reluate. La final, pack-ul testelor a fost înlocuit cu pack-ul original, trigger-ele de test au fost scoase și toate serviciile de test au fost oprite. Comparația la pornire a găsit aceleași erori SQL preexistente `1265` și `1406` pe binarul anterior și pe cel modificat. Dovezi în `.network-sql-playtest/bulk-sql-startup-results.txt`.
- Instalarea ar cere backup, procesul DB oprit la schimbarea motoarelor și binarul DB actualizat. Binarele originale funcționează în continuare cu configurația existentă. Pentru rollback de cod se poate reporni binarul anterior, verificat la pornire și cu tabelele convertite. O revenire a schemei se face separat, din backup verificat. Ținta de 1.000–2.000 de jucători necesită un benchmark mixt pe infrastructura țintă, cu latența SQL și de joc, backlog, lock waits, CPU/RAM și I/O. Acest lot a verificat corectitudinea funcțională și concurența punctuală.

## Inițializarea `player_index` la login (2026-12-05)

- În copia Git `fix/network-sql-hardening`, modificarea locală din `src/db/ClientManagerLogin.cpp`, `src/db/ClientManager.h` și `src/db/ClientManager.cpp` elimină repetarea sincronă a citirii `player_index`. Un cont fără rând trece printr-o inserare idempotentă și o singură recitire pe workerul SQL. Rezultatele SQL invalide întorc refuzul de login existent. Contextul este eliberat dacă se pierde legătura cu procesul GAME.
- Buildul DB Windows x64 Release a trecut. Pe copia izolată, buildul anterior și cel modificat au ajuns în Map1 cu personajul existent. Contul nou a ajuns la selecția goală. Cu întârzierea SQL injectată de 3,2 s, loginul de pe core2 a așteptat aproximativ 3,76 s în ambele variante. Testul măsoară așteptarea pe coada SQL partajată. Dovezi în `.network-sql-playtest/player-index-baseline-results.txt` și `.network-sql-playtest/player-index-patched-results.txt`.
- Testele rămase au trecut cu clientul actual în mod fereastră. Ambele încercări concurente au ajuns în DB pe core-uri diferite. O sesiune a ajuns la selecție, cealaltă a primit `ALREADY`, iar SQL a păstrat un singur rând. Deconectarea în timpul inserării a fost urmată de un login reușit. Eroarea injectată `1644` a produs un singur refuz `NOID`, cu zero rânduri înainte de recuperare. După eliminarea condiției de eroare, același cont a ajuns la selecție și avea un singur rând. Dovezi în `.network-sql-playtest/player-index-remaining-results.txt`.
- Clientul de test închidea intenționat fereastra la sfârșitul fiecărui caz, inclusiv imediat după detectarea selecției. Utilizatorul a confirmat că nu a văzut o eroare și a aprobat reluarea. La final, am oprit instanța izolată și am restaurat pack-ul clientului fără automatizare.
- Commit local `471231c`, branch `fix/network-sql-hardening`. Instalarea ar necesita înlocuirea și restartarea procesului DB. Pentru rollback se folosește buildul anterior din `6d305ea`. Instanța originală rulează cu binarele existente.

## Izolare rețea, protecții P0 și primul lot SQL P1 (2026-12-05)

- **Problemă.** Listenerele interne puteau ajunge pe interfețe publice, autentificarea comenzilor administrative și admiterea conexiunilor aveau protecții insuficiente, iar unele operații SQL sincrone puteau bloca procesele jocului.
- **P0.** În `src/libthecore/socket.cpp` și configurația GAME/DB, DB și P2P ascultă implicit pe loopback. `P2P_BIND_IP`, `GAME_BIND_IP` și `PUBLIC_IP` permit configurarea separată a adreselor de ascultare și a adresei publicate către client. `deploy/NETWORK.md` și `deploy/mariadb/99-m2dev-network.cnf` documentează și configurează topologia locală sau privată. `src/game/input.cpp` cere parolă configurată și IP permis pentru comenzile administrative și elimină logarea comenzilor brute. Admiterea în GAME și AUTH limitează conexiunile și cererile de login, iar `src/libthecore/fdwatch.cpp` rezervă capacitate pentru comunicații interne.
- **P1.** `src/libsql/AsyncSQL.cpp` limitează timpii de conectare, citire și scriere, precum și reîncercările de conectare. După o eroare nu retrimite automat query-ul deja trimis. `src/game/db.cpp` trimite actualizarea `last_play` prin worker, iar `src/game/guild.cpp` mută citirea, adăugarea și ștergerea comentariilor de breaslă pe același model asincron. Mai există apeluri sincrone în alte fluxuri, inclusiv crearea personajului.
- **Verificare.** După modificările SQL, buildurile GAME și DB Windows x64 Release au trecut. În copia izolată, MariaDB, DB și P2P au ascultat pe loopback. Clientul cu executabil identic după SHA-256, în fereastră la 800×600, a trecut loginul, chatul cu SHOUT confirmat în SQL, cumpărarea din shop, citirea, adăugarea și ștergerea unui comentariu de breaslă și teleportarea pe core2. Rezerva de socketuri interne a funcționat. În testul SQL, query-ul lent a eșuat după aproximativ 5 secunde, iar următorul a returnat rezultatul așteptat. Dovezi în `.network-sql-playtest/results.txt`.
- **Limite.** Testarea a folosit o copie Windows și un script de scenariu împachetat doar în copia clientului. Rămân de verificat comenzile administrative prin socket, comportamentul la flood susținut, firewallul din exterior și rularea pe VPS. Instalarea cere binare DB/GAME/AUTH coordonate, aplicarea configurației MariaDB și, pentru mai multe gazde, verificarea rutelor și a regulilor de firewall pe rețeaua privată. Protocolul clientului și schema SQL sunt compatibile cu buildul testat. Serverul instalat și serviciul său MariaDB folosesc configurația și binarele lor existente.
- **Rollback.** Branch local `fix/network-sql-hardening`, commit `6d305ea`. Pentru rollback în branch, se poate reveni asupra commitului. După o eventuală instalare, se restaurează împreună binarele și configurațiile compatibile ale serviciilor.

## Acord înainte de intervenții

- Înainte de a începe orice intervenție tehnică nouă, explică problema, beneficiile așteptate și de ce merită abordată acum. Menționează riscul principal și cum vei verifica rezultatul. Întreabă utilizatorul dacă este de acord și așteaptă răspunsul înainte de a începe. Acordul deja exprimat pentru aceeași intervenție este suficient.

## Mediul curent și migrarea pe VPS

- Serverul rulează momentan pe calculatorul personal, pe Windows. Ținta este migrarea pe un VPS FreeBSD sau Linux; alegerea dintre aceste două sisteme rămâne de stabilit.
- Proiectează măsurile de securitate, stabilitate și operare astfel încât să poată fi aplicate și după migrare. Ține adresele, porturile și căile de fișiere în configurație. Dacă testarea locală cere o adaptare specifică Windows, limiteaz-o la mediul de dezvoltare și consemnează ce trebuie verificat pe VPS.

## Teste cu clientul Windows

- Lansează orice client în mod fereastră. Pentru M2Dev setează `WINDOWED 1` în `config/metin2.cfg` din copia care va rula și verifică setarea înainte de pornire.

## Validarea lungimii pachetelor în GAME și AUTH

- **Cauză.** Dispatcherul verifica lungimea declarată și existența headerului. Dimensiunea din registru era ignorată, iar handler-ele variabile primeau numărul de octeți rămași în bufferul de recepție. Căutarea delimitatorului pentru comenzile text putea trece dincolo de cadrul curent.
- **Modificare.** `src/game/packet_info.h` și `src/game/packet_info.cpp` diferențiază pachetele fixe și variabile. `src/game/input.cpp` validează dimensiunea înainte de dispatch, păstrează cadrele parțiale pentru următoarea citire și limitează accesul handlerului la cadrul curent. `src/game/input_main.cpp` copiază chatul și mesajele private în limitele payload-ului. `src/game/input_login.cpp` loghează metadatele încărcării unui simbol de breaslă.
- **Impact.** Patchul este pe branchul local `fix/packet-validation`, commit `05f232e`. Commitul anterior `596d486` reproduce cele două modificări CMake existente pentru buildul Windows. Instalarea binarului necesită recompilare și restart pentru GAME și AUTH. Formatul pachetelor clientului și schema DB sunt aceleași.
- **Verificare statică și build.** Buildul Windows x64 Release pentru ținta `game` a reușit. Au trecut 13 verificări locale ale parserului cu descriptori simulați, cu cazuri de cadre parțiale, concatenate și dimensiuni fixe sau variabile. Inspecția sursei client a acoperit 66 dintre cele 68 de headere înregistrate.
- **Test în joc (2026-12-05).** Pe o copie loopback, cu MariaDB separat și executabilul client identic după SHA-256, au trecut autentificarea, intrarea în Map1, chatul SHOUT confirmat în logul SQL, deschiderea magazinului, cumpărarea unui Long Sword+0 pentru 400 Yang și teleportarea din harta 1 pe core1 în harta 21 pe core2. Clientul a rulat la 800×600 în mod fereastră la verificarea finală. AUTH și cele două core-uri nu au înregistrat erori de framing în acest scenariu.
- **Condiții de test.** Buildul de test a folosit o copie a implementării socketului care respectă adresa loopback pe Windows. Binarele instalate și patchul Git nu includ această adaptare. Pentru shop a fost scos din calea de încărcare, doar în copia de test, directorul de questuri al negustorului 9001, astfel încât clickul să ajungă direct la handlerul de magazin. Scripturile de redare a scenariului au fost împachetate numai în copia clientului.
- **Risc de integrare.** Un expeditor care folosește dimensiuni diferite față de registrul serverului va fi respins. Fluxurile de guild și alte subtipuri de pachete din afara scenariului rămân de verificat.
- **Rollback.** În branchul separat, revino asupra commitului `05f232e` pentru a păstra configurația CMake. Serverul instalat folosește încă binarele anterioare.


## Arhivare și GitHub (2026-12-08)

- Clientul MartySama x32 are un snapshot local `#MartySama 5.9 DX9Ex/MartySama_x32-client-20261208.zip` (fișiere de executabil/config/locale/UI; resursele comune `pack`, `data` și celelalte junction-uri au rămas în locația folosită de clientul x64).
- Scriptul de sync MartySama a fost adaptat pentru sursa x64 și arhiva x32. Push-ul repo-ului MartySama și sync-ul documentației către repo-ul M2Dev sunt încă în așteptare; nu șterge arhiva x32 până la confirmarea upload-ului.

## GitHub sync (2026-12-08)

- MartySama x64 și arhiva clientului x32 au fost publicate în `ocnaitsabes/metin2-strajerii`, commit `9ee4bde`. Copia ZIP locală a fost eliminată după push; resursele partajate x32/x64 au rămas la locul lor. Arhiva x32 din GitHub include executabilul și fișierele clientului/config/UI, nu și packurile/datele partajate.
- Documentația M2Dev a fost publicată în `ocnaitsabes/metin2dev-2.0`, commit `dd0688e`; sursele erau deja sincronizate la commiturile locale.
- `python314_static.lib` (99,7 MB) și binarele de build nu au fost publicate. Arhiva originală `.rar` de 1,74 GB rămâne locală până la o decizie privind GitHub Releases sau Git LFS.
