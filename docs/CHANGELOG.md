# Changelog — ServerMT2 (M2Dev)

## [OpenAI] 2026-12-06 — Profil detaliat GU.BG după warp în MartySama

- Am instrumentat și compilat două builduri Release Win32 în copia de diagnostic `.network-sql-playtest/d3d-interval-ab-20261206/src/Client`. Probele au separat apelurile din `PythonApplication.cpp`, `PythonBackground.cpp`, `MapOutdoorUpdate.cpp`, `Area.cpp`, `SpeedTreeForest.cpp`, `SpeedTreeWrapper.cpp` și `Resource.cpp`. Am confirmat la rulare `IMMEDIATE`, 1280×720 windowed, MSAA 0 și un singur client.
- Crearea obiectelor a dominat cadrele lente. Proba detaliată a identificat decodarea SPT la încărcarea unui model de bază de copac ca etapa cu cel mai mare cost. Am consemnat distribuțiile, datele brute și riscurile opțiunilor de optimizare în `BENCHMARKS.md`. Instrumentarea a rămas în copie, fără commit, deploy sau modificarea buildului instalat.

## [OpenAI] 2026-12-06 — Test A/B pentru intervalul D3D în MartySama

- Am compilat o copie locală Release Win32, fără commit, din `.network-sql-playtest/d3d-interval-ab-20261206/src/Client`. Modificarea de diagnostic din `EterLib/GrpDevice.cpp` selectează intervalul înainte de `CreateDeviceEx` și citește valorile aplicate din swap chain. Am exclus perechea inițială, în care selectorul nu a produs intervale distincte.
- Cele două rulări valide au folosit același executabil și config, 1280×720 windowed, MSAA 0 și un singur client. Rezultat CPU per frame în repaus: 4,065 ms cu `IMMEDIATE`, 4,366 ms cu `DEFAULT`, față de 3,697 ms în benchmarkul M2Dev salvat. Clientul de probă s-a închis singur la final. Buildul instalat și configurația lui au rămas la versiunile existente.

## [OpenAI] 2026-12-06 — Benchmark client MartySama optimizat și M2Dev în windowed

- Am verificat executabilele instalate după hash și le-am rulat din copii, la 1280×720, `WINDOWED 1` și MSAA 0. Am refăcut comparația după o fereastră reziduală. Toate eșantioanele din rundele valide au un singur client. M2Dev a folosit serverul și baza izolate.
- La revenirea finală pe A1, MartySama a avut cu 60 MiB mai puțină RAM privată și cu 52,88 MiB mai multă VRAM dedicată. În repaus, costul CPU de 4,17 ms/frame este cu 12,7% peste M2Dev (3,70 ms/frame). Metoda, limitele și datele brute sunt descrise în `BENCHMARKS.md`.
- Instrumentarea Python și setările probei au fost aplicate în copii. Executabilele, packurile şi setările instalate ale ambelor clienți au rămas la versiunile existente.

- În proba separată, profilerul nativ MartySama a identificat `GU.BG` ca etapă dominantă în cele 54 de update-uri lente. Mediana a fost 15,5 ms, maximul 64 ms. WPR a refuzat capturarea stivelor CPU. Clientul și serviciile de test M2Dev au fost închise, iar copia lor a restaurat configurația și fișierele temporar înlocuite.

## [Gemini] 2026-12-06 — Migrare, Optimizare & Deploy LIVE MartySama 5.9 DX9Ex (Client + Server FreeBSD + UI)

- [Gemini] **Client C++ MartySama 5.9 DX9Ex (`#MartySama 5.9 DX9Ex/SRC_extracted/metin2_client/Srcs/Client`):**
  - `UserInterface/PythonSystem.cpp` + `Client_MartySama/S3llMetin2-v24.0.0.0/metin2.cfg`: înlocuit hack-ul `NO_ANTIALIASING 0 → 8× MSAA` cu `MSAA_LEVEL` configurabil (`0/2/4/8`, default `0`, reducere majoră VRAM); păstrat fallback compatibil `NO_ANTIALIASING 1`.
  - `EterLib/LensFlare.h` & `LensFlare.cpp`: eliminat leak-ul `CFlare` la teleportare (`std::vector<SFlarePiece>` cu ownership direct și `m_vFlares.clear()` în `Init()`).
  - `GameLib/AreaTerrain.cpp`: adăugat `RAW_DeallocateSplats()` în `CTerrain::Clear()` pentru eliberarea imediată a texturilor alpha splat GPU.
  - `SpeedTreeLib/SpeedTreeWrapper.cpp`: eliberare directă și sigură a tuturor `m_pLeafVertexBuffer[i]` în `~CSpeedTreeWrapper()`.
  - `UserInterface/Locale_inc.h`: dezactivate permanent `ENABLE_WOLFMAN_CHARACTER` și `ENABLE_ACCE_COSTUME_SYSTEM` (conform `AGENTS.md`).
  - **Build & Instalare:** compilat fără erori `Release|Win32` → `bin/Release/metin2client.exe` (5,14 MB) și instalat direct ca `Client_MartySama/S3llMetin2-v24.0.0.0/metin2client.exe` (backup anterior `metin2client.exe.bak_20261206`; configurat `MSAA_LEVEL 8` / `NO_ANTIALIASING 0` la cererea utilizatorului).
- [Gemini] **Client Python MartySama (`Client_MartySama/S3llMetin2-v24.0.0.0/`):**
  - `ui.py` (`RadioButtonGroup`): înlocuit `lambda` cu `__mem_func__(self.OnClick), i` și adăugat `Destroy()`.
  - `uishop.py` & `uicube.py`: eliberare completă în `Destroy()` pentru `smallRadioButtonGroup`/`middleRadioButtonGroup`, `materialSlots`, `resultSlots` și `contentScrollbar`.
  - `uidropnotify.py` (Python 2.7) + `interfacemodule.py`: portat widget-ul HUD live **Drop-uri** (Yang + Iteme, iconițe, cumulare, auto-hide 10s, grace period 2s); remediat `AttributeError: ClearDictionary` din `DropNotifyWindow.Destroy()` care bloca ecranul negru la Logout/Change Character (remediat și preventiv în copiile M2Dev `uidropnotify.py` și `uicharacterdetails.py`).
- [Gemini] **Server MartySama 5.9 FreeBSD (VM `MartySama59`, SSH `root@127.0.0.1:10022`):**
  - `common/CommonDefines.h`: dezactivate permanent `ENABLE_WOLFMAN_CHARACTER` și `ENABLE_ACCE_COSTUME_SYSTEM` (sincronizat cu clientul).
  - `game/src/log.cpp`: adăugat `EscapeString` în `QuestRewardLog` (`c_pszQuestName`) și `DetailLoginLog` (`GetHostName()`, `GetClientVersion()`) — fix SQL Injection.
  - `game/src/char.cpp`: adăugată verificare `nTotalMoney < 0` în `POINT_GOLD` — fix Yang underflow.
  - `db/src/ClientManagerPlayer.cpp` & `db/src/ItemAwardManager.cpp`: înlocuit `strcpy` cu `strlcpy` pe buffer `ITEM_AWARD_WHY_MAX_LEN + 1` + verificare null/empty în `CClientManager::GetCommand()`.
  - **Build, SQL & Deploy LIVE în VM:** compilate curat (`gmake clean && gmake -j4`, exit 0) `db_r41023` și `game_r41023`; salvat backup în `/home/marty/metin2_svfiles/main/srv1/share/bin_bak_20261206/{db,game}`; instalate binarele noi în `/home/marty/metin2_svfiles/main/srv1/share/bin/{db,game}`; creat indexul unic `uq_guild_name` pe `srv1_player.guild(name)`; repornit serverul (`python3 start.py`). Verificate active toate cele 11 procese (`srv1-db`, `srv1-auth1`, `srv1-ch1..4-core1..2`, `srv1-ch99-core99`) și porturile `30000`, `30001`, `30003`, `30005`, `30007` LISTENING.
- [Gemini] **Pași următori (de coordonat cu `[OpenAI]`/Codex):**
  1. Înlocuirea `metin2client.exe` cu `metin2client_opt.exe` după închiderea clientului activ și rularea testului comparativ **RAM / VRAM / CPU** (`1280×720`, 2 ture A1→B1→C1→A1) pentru a măsura scăderea VRAM-ului (`MSAA_LEVEL 0`) și stabilitatea pe warp-uri.
  2. Aplicarea în VM a setării `BIND_IP = 127.0.0.1` din lotul `[OpenAI]` (`gen_settings.py`) + eliminarea forwardurilor VirtualBox NAT interne (DB `30000`, P2P pare, MariaDB `13306` dacă se folosește tunel SSH) înainte de expunerea externă.

## [OpenAI] 2026-12-06 — Verificare înainte de deploy MartySama

- Am confirmat că VM-ul `MartySama59` rulează și că `metin2client_opt.exe` există local, cu `WINDOWED 1` și `MSAA_LEVEL 0` în configurație.
- SSH către `marty@127.0.0.1:10022` a verificat cheia gazdei, apoi autentificarea a fost refuzată cu `Permission denied (publickey,keyboard-interactive)`. Rezultatul `gmake` și perechea `db`/`game` din FreeBSD rămân neconfirmate. Fără backup, instalare, restart, modificări de schemă sau lansarea clientului în această verificare.
- La reluare am verificat consola VirtualBox. FreeBSD era la promptul de autentificare. Am deschis VirtualBox Manager pentru autentificare manuală, fără restart.

## [OpenAI] 2026-12-06 — Valori implicite pentru DB intern și MariaDB în generatorul MartySama

- Am verificat local `MartySama59`. VirtualBox ascultă pe `0.0.0.0` pentru `13306 → 3306`, `30000 → 30000` și mai multe porturi P2P. O regulă NAT pe toate interfețele gazdei poate expune portul în rețeaua locală dacă firewall-ul gazdei îl permite. Accesibilitatea din exterior rămâne neverificată.
- În `#MartySama 5.9 DX9Ex/SRC_extracted/metin2_svfiles/main/gen_settings.py`, profilul FreeBSD pe un singur host generează `BIND_IP = 127.0.0.1` în `srv1/db/conf.txt`. Șablonul IPFW tratează MariaDB `3306` ca port intern. DB citește deja `BIND_IP` în `CClientManager::Initialize`. Configurația este editată local, fără commit, compilare sau instalare în VM.
- Am rulat generatorul într-un director temporar, cu crearea symlinkurilor dezactivată pentru probă. Am verificat configurațiile celor zece roluri, adresa DB pentru fiecare rol, portul DB `30000` și listele IPFW fără suprapuneri. Porturi client generate: `30001,30003,30005,30007,30009,30011,30013,30015,30017,30019`. Porturi interne generate: DB `30000` și P2P `30002–30020` pe porturile pare. Testul verifică fișierele generate. Aplicarea IPFW, bind-ul în FreeBSD și loginul rămân de verificat.
- La integrarea cu lotul Gemini, păstrează setările specifice VM-ului din generatorul activ și aplică aceste valori în el. Elimină forwardurile VirtualBox pentru DB și P2P și pentru MariaDB dacă administrarea SQL trece prin tunel SSH. Pentru revenire, restaurează configurațiile anterioare ale DB și firewall-ului. Setarea DB se poate inversa în generator prin scoaterea intrării `BIND_IP`.

## [OpenAI] 2026-12-06 — White Lion fără quest și echilibrarea Dragon Stone Shard

- VM-ul MartySama a fost pus în stare salvată. M2Dev a rămas disponibil până la restartul pentru deploy.
- `mt2dev-server-src/codex/white-lion-native` la `292c656`, bazat pe lotul de inventar `a13f03e`. Eliminarea `ride_mystery_boxes` din profilul activ a lăsat itemul White Lion `71124` fără handler de mount. `char_horse.cpp` aplică mount-ul `20114` cu timpul rămas al itemului. `char_item.cpp`, `char_affect.cpp` și `cmd_general.cpp` folosesc aceeași regulă la echipare, încărcarea caracterului și `/ride`. Declarațiile sunt în `char.h` și `unique_item.h`. Se aplică restricțiile de hartă și stare, fără quest suplimentar.
- `mt2dev-server-src/codex/white-lion-native` la `a047361` și `m2dev-server/codex/qol-profile` la `f0d9685`. `questlua_npc.cpp` expune nivelul monștrilor și Metinelor pentru `dragon_soul.quest`, cu declarația pentru compilator în `quest_functions`. Cele două stări Dragon Soul aruncau `30270` la orice monstru ucis la șansa dată de `ds_drop`, cu 10% implicit. MartySama nu are acest drop automat. M2Dev păstrează calificarea și cota, cu limită inclusivă de ±15 niveluri, înainte de aruncarea aleatoare. Tabelele de loot deja aliniate prin `d1bfe56` și dropurile cu chei de dungeon își păstrează regulile.
- Release x64 compilat. Clientul curent în windowed a confirmat echiparea, coborârea prin `/ride`, reechiparea și reapariția mount-ului la relog pe fixture cu cele 58 de questuri. Am executat ambele scripturi de drop compilate cu Lua din proiect și am verificat cazul nivel 120 contra nivel 1, pragurile ±15/±16, ținta neeligibilă, șansa și cota. Frecvența dropurilor în joc nu a fost măsurată. Dovezi în `.network-sql-playtest/white-lion-drop-run01` și scriptul de probă din `.network-sql-playtest/drop-balance-staging/check.lua`.
- Deploy pe M2Dev cu 15 ținte GAME/AUTH și cele două surse plus cele două obiecte Dragon Soul. Executabilele DB și clientul își păstrează hashurile, iar porturile DB și P2P au fost confirmate pe loopback. Rollback în `_backup_white_lion_drops_20261206`. Pentru revenire, oprește serviciile și restaurează împreună fișierele din `manifest.csv` înainte de restart.

## [Gemini] 2026-12-06 — Client UI & Vizual: Meniu modern pe `C`, fonturi calibrate (`Tahoma:11`) și culori/gamma

- [Gemini] **Meniul modern de caracter (`C`):** extrase din `yw_etc.epk` al clientului MartySama v24 cele 41 de sub-imagini `.sub` (convertite la `version 2.0`) + atlasul modern `Windows.dds` (426 KB) și `tabchar.tga` (149 KB) într-un subdirector izolat `m2dev-client/assets/ETC/ymir work/ui/game/windows/charnew/` (zero conflict cu restul UI-ului M2Dev). Actualizat `m2dev-client/assets/uiscript/uiscript/characterwindow.py` la layout-ul modern (`405px` înălțime, bara nouă `level_exp_info`, iconițe colorate pentru VIT/INT/STR/DEX, HP/SP/ATT/DEF, MSPD/ASPD/CSPD/MATT/MDEF/ER și tab-urile moderne `char_tab_01..04.sub`, fără Wolfman/Acce/SungMa). Validat `py_compile`.
- [Gemini] **Fonturi calibrate (`locale_game.txt` EN + RO):** M2Dev folosește FreeType (`FT_Set_Pixel_Sizes(0, N)` = em-size), cu ~20% mai mare decât GDI `lfHeight = +N` din MartySama; calibrat `UI_DEF_FONT` de la `Tahoma:12` → `Tahoma:11` și `UI_DEF_FONT_LARGE` de la `Tahoma:14` → `Tahoma:13`, eliminând suprapunerile de text.
- [Gemini] **Culori & luminozitate (`m2dev-client/config/metin2.cfg`):** actualizat `GAMMA` de la `1` → `5` (identic cu MartySama) și `FOG_LEVEL` de la `2` → `0`.
- [Gemini] **Widget HUD live „Drop-uri” (`m2dev-client/assets/root/uidropnotify.py` + `interfacemodule.py`):** fereastră compactă, mobilă în stânga ecranului care afișează live ultimele 5 drop-uri primite (iconiță + `+N Yang` auriu / `+Nx Item` verde-alb, cu cumulare automată pentru același drop și auto-hide după 10s, plus grace period de 2s la login/warp).
- [Gemini] **Client QoL Lot 3 (`uicharacterdetails.py`, `uicharacter.py`, `characterwindow.py`, `uiinventory.py`, `uiminimap.py`, `constinfo.py`):**
  - **Panou Bonusuri Caracter (`uicharacterdetails.py`):** buton `Bonus` pe fereastra `C`, panou lateral lipit la dreapta ferestrei `C` cu 3 tab-uri (`Atac`, `Aparare`, `Special`), 41 bonusuri citite live prin `player.GetStatus(POINT_*)` (fără Wolfman/Acce).
  - **Highlight pe iteme noi (`uiinventory.py`):** sloturile pe care apar iteme noi sau stack-uri crescute pe toate cele 4 pagini se aprind prin `ActivateSlot()` până la hover (`OverInItem`), fără a interfera cu auto-poțiunile active.
  - **Minimap & Atlas QoL (`constinfo.py`, `uiminimap.py`):** activat `MINIMAP_POSITIONINFO_ENABLE = 1` (afișare permanentă `(X, Y)` sub minimap) și `Ctrl + Click` pe Atlas (`M`) pentru teleport rapid GM (`/go X Y`).
- [Gemini] **Deploy & Rollback:** validate `py_compile` și repachetate live `m2dev-client/pack/{root.pck, uiscript.pck, ETC.pck, locale.pck}`. Backup-urile anterioare `root.pck`, `ETC.pck`, `locale.pck` și `uiscript.pck` sunt în `_backup_qol_lot2_20261206/`. Nu necesită recompilare C++ sau restart de server.

## [OpenAI] 2026-12-06 — Deploy live al profilului QoL `d1bfe56`

- Am instalat din `m2dev-server/codex/qol-profile` la `d1bfe56` lista de questuri, cele trei scripturi Lua, obiectele compilate pentru 58 de questuri și tabelele `mob_drop_item.txt` și `special_item_group.txt`. Am verificat hashurile celor 1.308 fișiere compilate față de artefactul testat. Spawnurile de Metine folosesc configurația deja instalată.
- Am verificat întâi pornirea profilului în copia izolată cu GAME și DB active din lotul de inventar. După închiderea sesiunii conectate am repornit DB, AUTH, CH1 core1–3 și CH99 fără să înlocuiesc binarele instalate. Toate core-urile au raportat timpul global și au înregistrat grupele Cor Draconis noi. DB și P2P ascultă pe loopback. Deployul nu necesită schimbări de schemă SQL.
- Rollback în `_backup_qol_d1bfe56_20261206`. Directorul `backup` păstrează cele șase fișiere anterioare și cele 238 de questuri compilate. Pentru revenire, restaurează împreună fișierele și `quest/object`, apoi repornește serviciile. Hashurile profilului și listener-ele după pornire sunt în același director.

## [Gemini] 2026-12-06 — QoL Lot 2: 4 pagini de inventar (180 sloturi), Auto-Stack, Multi-Pick și Loot Filter (`feat/qol-inventory-lot2`)

- [Gemini] **Commit-uri & worktree-uri izolate (pornite din `main`):**
  - Server: branch `feat/qol-inventory-lot2`, commit `a13f03e` (`mt2dev-server-src-worktrees/qol-inventory-lot2`, 7 fișiere, `+171/-64`).
  - Client C++: branch `feat/qol-inventory-lot2`, commit `648aff4` (`m2dev-client-src-worktrees/qol-inventory-lot2`, 5 fișiere, `+168/-3`).
  - Client UI Python (`m2dev-client/assets/`, 100% backward-compatible atât cu 2 cât și cu 4 pagini): `root/uiinventory.py`, `root/uilootfilter.py`, `root/uigameoption.py`, `uiscript/uiscript/inventorywindow.py`, `uiscript/uiscript/beltinventorywindow.py`, `uiscript/uiscript/gameoptiondialog.py` (validate cu `python -m py_compile`, exit 0; nerepachetate încă în `pack/*.pck` live).
- [Gemini] **4 pagini de inventar (`INVENTORY_MAX_NUM = 180`, 4×45 sloturi) + audit overflow `uint8_t → uint16_t`:**
  - Server `src/common/length.h`: adăugate `INVENTORY_PAGE_COLUMN = 5`, `INVENTORY_PAGE_ROW = 9`, `INVENTORY_PAGE_SIZE = 45`, `INVENTORY_PAGE_COUNT = 4`, `INVENTORY_MAX_NUM = 180` (`INVENTORY_AND_EQUIP_SLOT_MAX = 258`). Verificat `player.item.pos` (`smallint(5) unsigned`) și `EQUIPMENT` relativ `0..31` — zero migrare SQL necesară.
  - Server `src/game/char.h` + `src/game/char_item.cpp`: schimbat `BYTE bItemGrid` → `WORD wItemGrid` (previne overflow-ul `wCell + 1` la sloturile belt `255..257`), `BYTE bCell`/`BYTE p` → `WORD` și `INVENTORY_MAX_NUM / 2` → `INVENTORY_PAGE_SIZE` în `IsEmptyItemGrid`, plus fix `@fixme159` (`wDSItemGrid[p]` în ramura Dragon Soul).
  - Server `src/game/exchange.cpp`: înlocuite `s_grid1`/`s_grid2` hardcoded cu `std::array<std::unique_ptr<CGrid>, INVENTORY_PAGE_COUNT>` pentru verificarea spațiului de trade pe toate cele 4 pagini.
  - Client `src/UserInterface/GameType.h`: `c_Inventory_Page_Count = 4`. UI Python citește dinamic `player.EQUIPMENT_SLOT_START` și `player.INVENTORY_PAGE_COUNT` (4 tab-uri `I..IV` cu `tab_button_small_01..03.sub` când `>= 4`, altfel cele 2 tab-uri clasice).
- [Gemini] **Auto-Stack (Server):** `CItem::IsSameSocket` (`item.h`), `CHARACTER::AutoStackItem(LPITEM)` integrat în `AutoGiveItem(LPITEM)` (`char.h`, `char_item.cpp`) și comanda `/autostack` pentru jucători (`cmd_general.cpp`, `cmd.cpp`, cu verificare ferestre active și cooldown 2s).
- [Gemini] **Multi-Pick (Client):** `CPythonItem::vecMultiItemPick` în `PythonItem.h`/`PythonItem.cpp` (colectează până la 12 iteme din raza de pickup `<= 300`, filtrat prin `CanLoot`) + trimitere multiplă în `CPythonPlayer::PickCloseItem()` (`PythonPlayerInput.cpp`).
- [Gemini] **Loot Filter client-side (fără Wolfman/Acce, fără restricție ItemShop):** structură `SLootFilterSettings` + `CPythonItem::CanLoot()` în `PythonItem.h`/`PythonItem.cpp`, expusă în Python via `item.SetLootFilter`/`item.GetLootFilter` (`PythonItemModule.cpp`). Fereastră dedicată `uilootfilter.py` (8 categorii + interval `Min/Max Lv` pentru arme/armuri, salvare în `config/loot_filter.json`), accesibilă din **Game Options** (`Configure`).
- [Gemini] **Build & Deploy LIVE:** compilate fără erori în Release x64 `game.exe`, `db.exe` și `Metin2_Release.exe`, apoi **instalate live** în `m2dev-server/` (toate core-urile, `auth`, `db`, `share/bin`) și `m2dev-client/` + repachetate `pack/root.pck` și `pack/uiscript.pck`. Serverul repornit curat (`start.py 1`), toate porturile (`9000, 11000, 11011–11013`) sunt `LISTENING` cu `syserr.log` curat pe AUTH și CH1 Core1. Backup rollback complet în `_backup_qol_lot2_20261206/` (`db.exe`, `game.exe`, `Metin2_Release.exe`, `root.pck`, `uiscript.pck`).

## [OpenAI] 2026-12-06 — Profil QoL cu 58 de questuri și dropuri compatibile

- `m2dev-server`, branch `codex/qol-profile`, commit `d1bfe56`. `share/locale/english/quest/locale_list` reduce lista de compilare de la 239 la 58. Au rămas questurile de servicii, Biologul, Dragon Soul, breslele, accesul la dungeonuri și Cărțile de Misiuni care apar în drop. Lista exclude questurile de cal, povestea veche, dialogurile decorative și questurile pentru terenuri. Wolfman și Acce/Sash sunt excluse.
- În `warehouse.quest` am scos paginile informative și am păstrat confirmarea la plata depozitului, accesul la depozit și la item storage. În `guild_manage.quest`, acțiunea eligibilă deschide formularul de nume după verificările existente de nivel, Yang și cooldown. În `give_basic_weapon_new.quest` starterul folosește VNUM-ul local înainte de a marca recompensa acordată.
- Toate cele 28 de hărți cu `stone.txt` au aceleași înregistrări în cele două distribuții. Am verificat și aparițiile Metinelor cu VNUM M2Dev din `regen.txt`, `boss.txt` și `npc.txt`; nu există diferențe de amplasare pentru acestea. Configurația existentă este suficientă pentru a reproduce ritmul de spawn din referință.
- `mob_drop_item.txt` preia lista de drop modificată pentru Razador. `special_item_group.txt` aliniază Football și cufărul Azrael și adaugă cele patru grupe Cor Draconis pentru VNUM-uri existente. Grupurile pentru NPC-uri sau iteme absente au fost omise. Grupurile locale necesare pentru Nemere rămân disponibile. Ratele din `common_drop_item.txt` sunt deja identice.
- Am compilat toate cele 58 de questuri cu `qc.exe` în worktree. Jocul izolat a încărcat configurația, iar clientul windowed a confirmat loginul, un singur click care deschide magazinul unui negustor de probă `9001` și teleportările A1–Joan–A1. Prima încercare nu a găsit NPC-ul din hartă prin scriptul client. Retestul a folosit un negustor `9001` plasat lângă personaj doar în fixture. Dovadă în `.network-sql-playtest/qol-profile-20261206/shop-warp-retry/client-events.txt`. Nu am măsurat frecvențele de drop prin ucideri repetate.
- Profilul este separat de instanța activă. Nu cere recompilare C++ sau migrare SQL. Pentru instalare și rollback se schimbă împreună lista de questuri, obiectele compilate și cele două tabele, apoi se repornesc procesele jocului.

## [Gemini] 2026-12-06 — Client QoL Lot 1: Poze HD de loading MartySama și Save Account la Login

- [Gemini] **Poze HD de loading (`m2dev-client/assets/uiloading/` + `root/introloading.py`):** extrase cele 4 ecrane de loading (`loading0..3.jpg` + `.sub`) din `locale.epk` al clientului MartySama v24 în `m2dev-client/assets/uiloading/ymir work/uiloading/marty/` și actualizat `introloading.py` să le folosească. Reconstruit `m2dev-client/pack/uiloading.pck`.
- [Gemini] **Save Account Board pe pagina de login (`m2dev-client/assets/root/constinfo.py`, `intrologin.py`):** portat panoul de salvare conturi din MartySama (5 sloturi `Save Account` / `F1..F5: <user>` / `Delete`, poziționat lângă `LoginBoard`), adaptat la **Python 3.14** cu stocare locală în `config/saved_accounts.json` și curățare completă a event-urilor la `Close()`. Verificat `python -m py_compile` (exit 0) și reconstruit `m2dev-client/pack/root.pck`.
- [Gemini] **Roadmap:** adăugat în `ROADMAP.md` importul viitor de mobi și armuri noi din pack-ul v24 (fără a-i introduce încă).
- [Gemini] **Backup & Rollback:** `root.pck` și `uiloading.pck` anterioare sunt salvate în `_backup_qol_20261206/`. Nu necesită recompilare C++ sau restart de server.

## [OpenAI] 2026-12-06 — Patru apeluri `DirectQuery` scoase din runtime

- Pe `codex/directquery-runtime`, commitul `594bea8` mută citirea și incrementarea contorului de imperiu pe același worker SQL. Questul Lua așteaptă rezultatul fără să țină ocupat game loop-ul și se reia doar pentru sesiunea aferentă. `building.has_land` folosește cache-ul de terenuri încărcat la pornire și actualizat de DB. Buildul GAME x64 Release și testul windowed pe copia izolată au trecut. Questul a citit `2`, a incrementat o dată, a citit `3` și a verificat cazurile pozitiv și negativ pentru teren.
- Commitul `4fbd10f` mută crearea breslei pe worker. Cererile în așteptare sunt deduplicate pe personaj. Răspunsul revalidează sesiunea, banii și itemul înainte de finalizare, iar inserarea verifică apartenența și existența unei alte bresle conduse. Compilarea și testul SQL pe MariaDB izolată au trecut. Două încercări ale testului de joc au fost oprite la lansarea clientului, cu eroarea Windows «The operation was canceled by the user». Testul de debitare în joc al acestui patch rămâne deschis.
- Dovezi în `.network-sql-playtest/directquery-runtime-20261206/result.log` și `.network-sql-playtest/directquery-guild-retry-20261206/sql-only-result.txt`. Rămân trei apeluri `DirectQuery` din runtime în lotul anterior. `CHARACTER::ChangeEmpire` păstrează tranzacția sincronă, iar `pc_change_name` păstrează citirea numelui și scrierea lui. Pentru portarea lor, plata din quest și actualizarea cache-urilor trebuie coordonate cu finalizarea în SQL, inclusiv la deconectare.
- Schimbările sunt exclusiv pe ramura locală de lucru, fără migrare sau deploy. Hashurile executabilelor instalate au fost reverificate. Pentru rollback al ramurii se pot reveni separat cele două commituri.

## [Gemini] 2026-12-06 — Fix-uri punctuale v5.8–v5.9 în GAME (`fix/v59-combat-quest-fixes`)

- [Gemini] **Commit și worktree:** Commit local `6094661` pe branch-ul `fix/v59-combat-quest-fixes` (`mt2dev-server-src-worktrees/v59-combat-quest-fixes`, pornit din `main` `dab988c`), 7 fișiere modificate (`+55/-13`).
- [Gemini] **Modificări aplicate (doar `game.exe`, fără modificări DB, protocol client sau schemă SQL):**
  - `src/game/battle.cpp`: corectat calculul evasion-ului victimei (`victim_lv = pkVictim->GetLevel()` în loc de `pkAttacker->GetLevel()`, `@fixme320`) și blocat atacul asupra observatorilor (`victim->IsObserverMode()` în `battle_is_attackable`, `@fixme327`).
  - `src/game/char.h` + `src/game/char_battle.cpp`: adăugat `CHARACTER::GetMostAttacked()` și parametru `LPCHARACTER pkKiller = nullptr` în `CHARACTER::Reward()` (`ENABLE_KILL_EVENT_FIX`), prevenind ratarea evenimentelor `when kill` pe mobi cu 0 EXP.
  - `src/game/questpc.h` + `src/game/questnpc.cpp`: salvat, setat și restaurat `CurQuest` + `RunningQuestStateRef` în `FuncMatchChatEvent` înainte de `IsScriptTrue(when_condition)` (`@fixme317`, fix pentru scripturile `with` din quest-uri).
  - `src/game/questmanager.cpp`: adăugat null check pe `GetCurrentCharacterPtr()` și `GetDesc()` înainte de `Packet(...)` (`@fixme174`).
  - `src/game/char_item.cpp`: eliminate apelurile duplicate `EffectPacket(SE_DXUP_PURPLE)` și `EffectPacket(SE_SPEEDUP_GREEN)` la poțiunile de viteză (sunet dublu).
- [Gemini] **Verificate ca neaplicabile în M2Dev:** `DDS header loader` (M2Dev folosește deja `DDSTextureLoader9.cpp` modern) și `ENABLE_MOVE_CHANNEL` (nu există în M2Dev).
- [Gemini] **Build & Stare:** `game.exe` Windows x64 Release compilat fără erori în `mt2dev-server-src-worktrees/v59-combat-quest-fixes/build/bin/Release/game.exe`. `main` și serverul live rămân neatinse; instalarea necesită doar înlocuirea/restartul `game.exe` (GAME/AUTH). Rollback prin revert `6094661`.

## [OpenAI] 2026-12-06 — Curățarea buildurilor vechi și a copiei packet validation

- Am mutat în Coș 122 fișiere și directoare, cu 2.827,4 MiB în total. Workspace-ul a scăzut cu aproximativ 2.820,0 MiB după adăugarea arhivei și a manifestelor. Spațiul de pe disc rămâne ocupat cât timp fișierele sunt în Coș.
- Am reciclat buildul gol de executabile din mt2dev-server-src/build și cache-urile generate din .packet-validation-build, .sql-runtime-build, .main-release-build, .client-warp-memory-build și m2dev-client-src/build. Am păstrat la căile existente binarele de referință, sursele frame-tests, clientul de diagnostic cu PDB și uneltele PackMaker/DumpProto cu Protos.
- Din .packet-validation-playtest am reciclat pachetele și datele serverului identice prin SHA-256 cu resursele păstrate în proiect. Am păstrat root.pck specific testului, configurațiile, logurile și executabilele fixture-ului. Datele MariaDB au fost arhivate în maria-data-fixture.zip, cu hash verificat pentru toate cele 399 de fișiere. Manifestele de restaurare și curățare sunt în .network-sql-playtest/cleanup-builds-20261206.
- Buildurile main curente, executabilele instalate și backupurile de rollback sunt păstrate.

## [Gemini] 2026-12-06 — Infrastructură Git privată (`v0.1.0`), backup-uri `.bundle` și curățare worktree-uri

- [Gemini] **Repo privat GitHub (monorepo M2Dev):** configurat `.gitignore` în root (`ServerMT2`) și creat scriptul `scripts/push_to_github.ps1` care exportă curat prin `git archive main` exclusiv codul și documentația **M2Dev** (`docs/`, `mt2dev-server-src/`, `m2dev-client-src/`, `scripts/`, fără MartySama, `build/`, `_backup_*`, loguri sau binare) într-un staging izolat (`.github-monorepo-sync/`).
- [Gemini] **Publicare `v0.1.0`:** urcat pe `https://github.com/ocnaitsabes/servermt2.git` branch-ul `main` (`4.719` fișiere, snapshot `server@dab988c` + `client@b300f96`) și tag-ul `v0.1.0` (acceptat complet de GitHub; notă non-blocantă pentru `m2dev-client-src/extern/library/Python/python314_static.lib` = `99,72 MB`, candidat Git LFS la eventuale update-uri viitoare).
- [Gemini] **Backup Git & curățare disk:** create backup-uri complete `--all` în `_backup_git_20261206/` (`mt2dev-server-src.bundle` `13,57 MB`, `m2dev-client-src.bundle` `99,92 MB`) și eliminate cele 5 worktree-uri locale vechi (`mt2dev-server-src-worktrees/{martysama-ports, security-hardening, stability-fixes}` și `m2dev-client-src-worktrees/{client-stability, configurable-msaa}`, ~`1,75 GB` eliberați), păstrând toate branch-urile și commit-urile intacte în `.git`.

## [OpenAI] 2026-12-06 — Deploy coordonat GAME, AUTH, DB și client din `main`

- Am instalat buildurile Windows x64 Release din `mt2dev-server-src/main` `dab988c` în `m2dev-server/channels` și `m2dev-server/share/bin`. Am oprit AUTH și core-urile înainte de DB, am înlocuit toate cele 17 executabile în aceeași fereastră și am pornit DB înainte de AUTH și GAME. Această ordine păstrează compatibilitatea mesajului intern `GD::LOGOUT`.
- Am instalat `m2dev-client/Metin2_Release.exe` din `m2dev-client-src/main` `b300f96` prin înlocuire atomică. Packul din `6d9231ca` și `config/metin2.cfg` au fost păstrate. Configurația activă are `WINDOWED 1` și folosește valoarea implicită `MSAA_LEVEL 0`.
- Am verificat SHA-256 pentru cele 18 fișiere față de buildurile validate în `.network-sql-playtest/integrate-remaining-warp-20261206`. Pe instanța locală, DB, AUTH, CH1 core1–3 și CH99 au pornit. DB a înregistrat toate cele patru core-uri, acestea au raportat timpul global, iar listener-ele DB și P2P au rămas pe `127.0.0.1`. Deployul nu a necesitat migrare SQL.
- Rollback-ul folosește `server-files` și `Metin2_Release.before.exe` din `_backup_main_dab988c_20261206`. Restaurează GAME, AUTH și DB împreună în fereastra de mentenanță. Manifestul SHA-256 și listener-ele după pornire sunt în același director.

## [OpenAI] 2026-12-06 — Integrare portări MartySama și MSAA în `main`

- `mt2dev-server-src/main` include `512db0c` prin merge-ul `9687b17` și corecția `dab988c`. Portarea include controlul reutilizării cheii de login, curățarea vizibilității la warp, cache-ul răspunsului de status pentru 1 s și comenzile GM `/rewarp` și `/force_logout`. Corecția inițializează complet mesajul `GD::LOGOUT` inclusiv când loginul nu ajunge în joc, verifică dimensiunea și numele înainte de procesare și actualizează permisiunea de reutilizare doar pentru peer-ul care deține sesiunea. Fișierele corectate sunt `src/game/input_db.cpp`, `src/game/desc.cpp`, `src/db/ClientManager.cpp` și `src/db/ClientManagerLogin.cpp`.
- `m2dev-client-src/main` include `f9c9f26` prin `b300f96`. Implementarea din `GrpDevice.*`, `PythonApplication.*` și `PythonSystem.*` acceptă `MSAA_LEVEL` 0, 2, 4 sau 8, cu 0 implicit și fallback în funcție de formatul backbufferului, depth-stencil și suportul D3D9Ex.
- Am compilat `game.exe`, `db.exe` și `Metin2_Release.exe` Windows x64 Release din `codex/integrate-remaining` în worktree-urile `main-deploy-next`. Am verificat autentificarea și teleportările A1 → Joan → A1 în copia izolată, cu clientul windowed și `MSAA_LEVEL 8` cerut. Nivelul negociat de GPU și comenzile GM nu au fost măsurate în acest scenariu. Rezultate în `.network-sql-playtest/integrate-remaining-warp-20261206`.
- Integrarea este locală. Buildurile și configurația instalată anterior rămân cele documentate în intrarea de deploy. `GD::LOGOUT` are un format intern nou, deci un deploy ulterior trebuie să actualizeze GAME, AUTH și DB împreună. Schema SQL și protocolul clientului sunt compatibile. Rollback-ul Git poate reveni asupra corecției și a merge-urilor, păstrând istoricul.

## [OpenAI] 2026-12-06 — Deploy local din `main` pentru server și client

- `mt2dev-server-src/main` a avansat la `ec9f616` prin `3398039` (hardening SQL, buffere și Yang, din `de461e5`), `002711b` (poziția după warp în Joan, din `5a915ce`) și `ec9f616` (unicitatea numelor de bresle, din `14ff275`). Validarea pachetelor (`05f232e`) rămâne inclusă în build. `m2dev-client-src/main` a avansat la `b15139f`, cu eliberarea resurselor `CFlare` din `c9d45c8`. Buildurile au fost compilate din `deploy/main-next` în worktree-urile `main-deploy-next`, Windows x64 Release.
- În `m2dev-client/main`, `4afcf30c` înregistrează schimbările de lifecycle deja instalate din `assets/root/ui.py`, `uishop.py` și `uicube.py`. `6d9231ca` aduce eliberarea ferestrelor de inventar și Dragon Soul din `ce96e35d` în `uiinventory.py` și `uidragonsoul.py`. Am verificat sintaxa Python și am reconstruit `pack/root.pck` din directorul local de asset-uri pentru a păstra configurarea activă a clientului.
- În copia izolată, GAME, AUTH, DB și clientul compilate au trecut loginul, teleportarea către Joan, revenirea la punctul valid din A1 și crearea/refuzul unei bresle cu nume duplicat. În Joan, înainte de mișcare, Z a fost `20097,582`, egal cu înălțimea terenului. Am confirmat salvarea celor 15 grade și a liderului, cu taxa și itemul consumate o singură dată. Duplicatul cu altă capitalizare a păstrat Yang-ul și itemul. Dovezi în `.network-sql-playtest/main-next-warp-20261206` și `.network-sql-playtest/main-next-guild-20261206`.
- Dumpul consistent `mariadb-locked-before-deploy.sql`, din `_backup_main_next_20261206`, a fost realizat sub blocare la citire și restaurat în MariaDB izolată. Am verificat cele cinci scheme și cele 69 de tabele. Am confirmat lipsa numelor duplicate și am aplicat `deploy/mariadb/guild-name-unique.sql` în `player.guild`. Indexul `uq_guild_name` este unic și acoperă coloana `name`.
- Prima instalare a întâlnit un blocaj de scriere Windows la `Metin2_Release.exe`. Am restaurat binarele serverului și am repornit buildul anterior, apoi am folosit înlocuire atomică pentru client și am reluat instalarea serverului separat. Am verificat prin SHA-256 cele 17 executabile instalate în `m2dev-server/channels` și `m2dev-server/share/bin`, inclusiv `db.exe`, plus `m2dev-client/Metin2_Release.exe` și `m2dev-client/pack/root.pck`. DB, AUTH, CH1 core1–3 și CH99 au pornit. DB și P2P ascultă pe loopback.
- Rollback-ul folosește `server-files` și `client-root` din `_backup_main_next_20261206`, cu serverul și clientul oprite. Indexul adăugat se poate elimina separat după revenirea la GAME anterior. Dumpul integral este pentru restaurarea datelor la momentul backupului. Hashurile, listener-ele și verificarea SQL se află în același director. Ramurile și istoricul Git au fost păstrate local.

## [OpenAI] 2026-12-06 — Curățare după deploy

- Am mutat în Coșul de reciclare șapte artefacte verificate, totalizând 559,1 MiB. Sunt incluse buildurile separate pentru Joan și bresle, două directoare de date temporare folosite la verificări, un dump incomplet și două copii redundante ale clientului. Manifestul se află în `_backup_main_next_20261206/cleanup-recycled.csv`.
- Am păstrat dumpul restaurat și verificat, binarele anterioare pentru rollback, buildurile instalate și rezultatele testelor. Istoricul Git și ramurile de lucru sunt disponibile local.

## [Gemini] 2026-12-06 — Portare fix-uri server MartySama (`fix/martysama-ports`) și MSAA configurabil client (`feat/configurable-msaa`)

- [Gemini] **Server (`fix/martysama-ports`, commit `512db0c`, worktree `mt2dev-server-src-worktrees/martysama-ports`, pornit din `main` `906b15b`):**
  - **Fix `LoginKey` exploit (`@fixme353`):** adăugat `bCanUseLoginByKey` în `TLogoutPacket` (`src/common/tables.h`), `IsAllowLoginByKey()`/`SetAllowLoginByKey()` în `CLoginData` (`src/db/LoginData.h`), validare + consumare flag în `CClientManager::QUERY_LOGIN_BY_KEY` și actualizare în `QUERY_LOGOUT` (`src/db/ClientManagerLogin.cpp`), plus `CanUseLoginByKey()`/`SetUseLoginByKey()` în `CHARACTER` (`src/game/char.h`, setat `true` în `WarpSet` din `src/game/char.cpp`, propagat la `GD::LOGOUT` în `DESC::Destroy` din `src/game/desc.cpp`). Blochează relogarea prin `LoginKey` după ban/disconnect neautorizat. Necesită coordonare binare `game.exe` + `db.exe`.
  - **Fix lag la teleportare (`ENABLE_GOTO_LAG_FIX`):** `CEntity::ViewCleanup(bool recursive = false)` (`src/game/entity.h`, `src/game/entity_view.cpp`) iterează pe o copie sigură a `m_map_view` cu `recursive` propagat, iar `CHARACTER::Show` (`src/game/char.cpp`) apelează `ViewCleanup(IsPC())`.
  - **Cache status channel (`ENABLE_CHANNEL_STATUS_CACHE`):** adăugat cache 1 s (`g_cachedChannelStatus`, `g_dwLastChannelStatusTime`) în `src/game/input.h`, `src/game/input.cpp` (`HandleStateChecker`) și `src/game/input_db.cpp` (`RespondChannelStatus`), prevenind flood-ul de cereri către DB la polling-ul de status channel.
  - **Comenzi GM utile (`src/game/cmd.cpp`, `src/game/cmd_gm.cpp`):** adăugate `/rewarp` (`GM_LOW_WIZARD`) și `/force_logout [nume]` (`GM_IMPLEMENTOR`).
  - **Build & Stare:** `game.exe` și `db.exe` Windows x64 Release compilate fără erori în `mt2dev-server-src-worktrees/martysama-ports/build/bin/Release/`. Protocolul clientului și schema SQL rămân neschimbate; `main` și `m2dev-server/` nu au fost modificate (pregătit pentru review/deploy). Rollback prin revert `512db0c`.
- [Gemini] **Client (`feat/configurable-msaa`, commit `f9c9f26`, worktree `m2dev-client-src-worktrees/configurable-msaa`, pornit din `main` `0f73b35`):**
  - **MSAA configurabil (`MSAA_LEVEL 0|2|4|8`, implicit `0`):** adăugat `iMSAALevel` + citire/scriere `MSAA_LEVEL` în `config/metin2.cfg` (`src/UserInterface/PythonSystem.h`/`.cpp`), propagat prin `CPythonApplication::CreateDevice` (`src/UserInterface/PythonApplication.h`/`.cpp`) către `CGraphicDevice::Create` (`src/EterLib/GrpDevice.h`/`.cpp`).
  - **Validare D3D9Ex + fallback automat:** verifică suportul `CheckDeviceMultiSampleType` atât pe `BackBufferFormat` (folosind `d3dDisplayMode.Format` în Windowed), cât și pe `AutoDepthStencilFormat` (`D3DFMT_D24S8`), coborând automat `8 → 4 → 2 → 0` și activând `D3DRS_MULTISAMPLEANTIALIAS`, cu retry conservativ fără MSAA la eșecul `CreateDeviceEx`.
  - **Build & Stare:** `Metin2_Release.exe` Windows x64 Release compilat fără erori în `m2dev-client-src-worktrees/configurable-msaa/build/bin/Release/Metin2_Release.exe`. `main` și `m2dev-client/` rămân neatinse până la deploy/test în joc. Rollback prin revert `f9c9f26`.

## [OpenAI] 2026-12-06 — Validarea lungimii pachetelor în GAME și AUTH

- Commitul `05f232e` (`fix/packet-validation`) validează lungimea declarată înainte de dispatch, impune dimensiunea înregistrată pentru pachetele fixe și verifică dimensiunea minimă pentru cele variabile. Dacă un cadru valid a sosit doar parțial, parserul așteaptă restul înainte să apeleze handlerul. Fișierele afectate sunt `src/game/input.cpp`, `input_login.cpp`, `input_main.cpp`, `packet_info.cpp` și `packet_info.h`.
- Fixul se află în istoricul lui `main` (`906b15b`). Compilarea Release Windows x64 și instalarea GAME/AUTH au avut loc la deployul din `main` documentat mai jos. Verificarea SHA-256 a confirmat că executabilul AUTH și executabilele instalate ale core-urilor coincid cu buildul Release din `.main-release-build`.
- Testele documentate în `MEMORY.md` au acoperit cadre parțiale, concatenate și dimensiuni fixe sau variabile. Pentru rollback-ul deployului se folosesc binarele anterioare documentate la intrarea despre instalarea din `main`. Această actualizare consemnează starea verificată.

## [OpenAI] 2026-12-06 — Curățarea artefactelor vechi de test

- Am mutat în Coșul de reciclare șase directoare din workspace, cu 2,73 GiB de fișiere în total. În `.packet-validation-playtest` au fost mutate `client-retry`, `client-shop` și directorul de compilare `build`. Am verificat prin SHA-256 diferențele dintre copiile clientului și am păstrat fișierele distincte în `retained-client-deltas`. Executabilele Release ale vechiului build și `CMakeCache.txt` sunt în `retained-build-release`.
- Din `.network-sql-playtest` am mutat exclusiv directoarele `maria-data` din încercările `sql-flows-20261206`, `empire-payment-20261206` și `empire-payment-20261206-ready`. Logurile MariaDB sunt păstrate la nivelul fiecărei încercări în `retained-mariadb-instance.err`. Backupurile de rollback, clona cu testul reușit al creării breslei și buildurile folosite de scripturile de test rămân disponibile. Directorul complet al fiecărei copii poate fi recuperat din Coșul de reciclare la calea inițială.

Toate modificările de cod sunt izolate pe branch-uri/worktree-uri separate (`main` rămâne curat). Arhitectura tuturor binarelor (`game.exe`, `db.exe`, `Metin2_Release.exe`) este **Windows x64 (64-bit)**, iar clientul folosește **Direct3D 9Ex**.

## [Gemini] 2026-12-06 — Phase 4 Security (Lot 1): SQL Injection, Buffer Overflows și Yang Overflow/Underflow

- [Gemini] **Commit și worktree:** Commit local `de461e5` pe branch-ul `fix/security-hardening` (`mt2dev-server-src-worktrees/security-hardening`, pornit din `main` `906b15b`).
- [Gemini] **SQL Injection (`src/game/log.cpp`):** Adăugat `EscapeString` în `DetailLoginLog` (pe `GetClientVersion()` venit direct din pachetul clientului și `GetHostName()`), `HackCRCLog`, `GoldBarLog`, `ChangeNameLog`, `GMCommandLog` (`szName`/`szIP`), `LevelLog` și `QuestRewardLog`.
- [Gemini] **Stack Buffer Overflow & Null Deref (`src/db/`, `src/game/`):**
  - `src/db/ClientManagerPlayer.cpp` și `src/db/ItemAwardManager.cpp`: înlocuit `strcpy` necontrolat pe `cmdStr[100]`, `command`, `giftData.login`, `giftData.command` cu `strlcpy` și buffer `cmdStr[ITEM_AWARD_WHY_MAX_LEN + 1]`; adăugate verificări `if (str && str[0] == '[')` și `if (tok && tok[0] != '\0')` în `CClientManager::GetCommand()` (previne crash `db.exe` pe input `[]`).
  - `src/game/char_item.cpp`, `src/game/DragonSoul.cpp`, `src/game/cube.cpp` și `src/db/ClientManager.cpp` (`ChargeCash`): înlocuit `sprintf` cu `snprintf(..., sizeof(...), ...)`.
- [Gemini] **Protecții Yang 32-bit (`GOLD_MAX = 2.000.000.000`):**
  - `src/game/char.cpp` (`PointChange(POINT_GOLD)`): adăugată verificare `nTotalMoney < 0` pe lângă `GOLD_MAX <= nTotalMoney` (previne underflow spre Yang negativ).
  - `src/game/exchange.cpp` (`CExchange::Accept`): verificare 64-bit a soldului final (`0 <= newGold < GOLD_MAX`) pentru ambii parteneri de negociere înainte de `Done()`, prevenind dispariția Yang-ului când destinatarul depășește 2kkk.
  - `src/game/shop.cpp` (`CShop::Buy`): calcul preț în `int64_t` (`llPrice *= 3` la alt regat fără overflow pe 32-bit) și verificare `m_pkPC->GetGold() + llPrice < GOLD_MAX` pentru magazinele private înainte de debitarea cumpărătorului.
- [Gemini] **Build & Stare:** Buildurile `game.exe` și `db.exe` Windows x64 Release au trecut fără erori în worktree (`mt2dev-server-src-worktrees/security-hardening/build/bin/Release/`). Nu afectează protocolul clientului sau schema SQL. Serverul instalat și `main` rămân neatinse până la deploy/merge. Rollback prin revert `de461e5`.

## [Gemini] 2026-12-06 — Merge `1f3958f` în `main` (client) și verificare sampling RAM/GPU

- [Gemini] Am integrat commitul `1f3958f` (`fix/client-stability`: rupere ciclu `std::shared_ptr` în `CSpeedTreeWrapper` + `RAW_DeallocateSplats()` în `CTerrain::Clear`) în `m2dev-client-src` (`main`), prin commitul de merge `0f73b35` (părinți `09ca9f4` și `1f3958f`).
- [Gemini] Verificare în joc (sampling 1 minut, 30 eșantioane la 2 s, cu teleportări `/warp` între A1/B1/C1): după vârful de tranziție (`528,44 MB PM`, `180,77 MB GPU`), memoria a scăzut și s-a stabilizat la `515,09 MB PM` / `418,23 MB WS` / `178,15 MB GPU` (doar `+5,13 MB PM` față de primul warp încălzit, față de `+31,75–33,69 MiB` anterior). Date salvate în `BENCHMARKS.md`.
- [Gemini] Pentru rollback în `m2dev-client-src` (`main`), revino asupra commitului `0f73b35`; backup binare + `root.pck` în `_backup_client_mem_20261206/`.

## [Gemini] 2026-12-06 — Fix scurgere RAM/GPU (`CSpeedTreeWrapper`) și UI (`ShopDialog`/`CubeWindow`) în client

- [Gemini] **C++ client (RAM + GPU dedicat la teleportare) — commit `1f3958f` pe `fix/client-stability` (`m2dev-client-src-worktrees/client-stability`):**
  - `src/SpeedTreeLib/SpeedTreeWrapper.h` și `SpeedTreeWrapper.cpp`: rupt ciclul `std::shared_ptr` dintre `pMainTree->m_vInstances` (`std::vector<SpeedTreeWrapperPtr>`) și `spInstance->m_pInstanceOf` prin trecerea `m_pInstanceOf` la `std::weak_ptr<CSpeedTreeWrapper>` (`InstanceOf()` returnează `m_pInstanceOf.lock()`). Anterior, `~CSpeedTreeWrapper()` nu se apela niciodată la `CSpeedTreeForest::Clear()`, scurgând la fiecare warp toate Vertex/Index Bufferele GPU ale arborilor, `CSpeedTreeRT` și referințele la texturi. Adăugată și eliberare directă/sigură pentru `m_pLeafVertexBuffer` în destructor.
  - `src/GameLib/AreaTerrain.cpp` (`CTerrain::Clear`): adăugat `RAW_DeallocateSplats()` astfel încât texturile splat GPU să fie eliberate și la `CTerrain::Delete()`, nu doar în destructor.
  - Build `UserInterface` (`Metin2_Release.exe`, Windows x64 Release) trecut fără erori și instalat în `m2dev-client/Metin2_Release.exe`.
- [Gemini] **Python UI client (`m2dev-client/assets/root/` + `pack/root.pck`):**
  - `ui.py` (`RadioButtonGroup`): înlocuit `lambda : self.OnClick(i)` cu `__mem_func__(self.OnClick), i` (elimină ciclul `RadioButtonGroup ↔ Button`) și adăugat `Destroy()` care curăță callback-urile și `buttonGroup`.
  - `uishop.py` (`ShopDialog.Destroy`): apelat `Destroy()` și resetat la `None` pentru `smallRadioButtonGroup` și `middleRadioButtonGroup`.
  - `uicube.py` (`CubeWindow.Destroy`): curățate event-urile (`SetOverInItemEvent(None)`, `SetSelectItemSlotEvent(None)`, `SetOverOutItemEvent(None)`) de pe toate `materialSlots` și `resultSlots`, apoi resetate la `None` împreună cu `contentScrollbar`.
  - Verificat `python -m py_compile` (exit 0) și reconstruit `m2dev-client/pack/root.pck` cu `PackMaker.exe`.
- [Gemini] **Backup & Rollback:** `root.pck` și `Metin2_Release.exe` anterioare sunt salvate în `_backup_client_mem_20261206/`. Pentru rollback de cod C++, revino asupra commitului `1f3958f` pe `fix/client-stability`. Rămâne de măsurat reducerea RAM/GPU în testul cu 12 warp-uri.

## [OpenAI] 2026-12-06 — Eliberarea ferestrelor de inventar și Dragon Soul după teleportare

- Commitul `ce96e35d` din `fix/ui-warp-cleanup` întrerupe legăturile dintre inventar și fereastra de rafinare și eliberează controalele deținute la `Destroy` în `assets/root/uiinventory.py` și `assets/root/uidragonsoul.py`. Cauza era un ciclu de referințe și o metodă de teardown preluată de la altă fereastră. Aplicarea în client cere repack pentru `root.pck` și repornirea clientului. Pentru rollback se poate restaura packul anterior.
- Sintaxa și ambele rulări windowed cu 12 teleportări au trecut pe copia izolată, cu GAME `906b15b` și clientul de diagnostic `c9d45c8`. Inventarul și cele două ferestre Dragon Soul au rămas la câte o instanță după patch. Acumularea referințelor la imagini a scăzut de la +789 la +240. Retenția de RAM privată și GPU dedicat a persistat. Date și limite în `BENCHMARKS.md`. Packul și scripturile din copia de test au fost restaurate și verificate prin hash.

## [OpenAI] 2026-12-06 — Un singur apel SQL sincron la crearea breslei

- Commitul `14ff275` din `fix/guild-create-sql` înlocuiește verificarea separată a numelui cu unicitatea aplicată de MariaDB la `INSERT`. `CGuildManager` verifică rezultatul înainte să creeze obiectul `CGuild`. Verificarea fondurilor folosește aceeași taxă ca debitarea pentru ambele localizări, iar comanda GM confirmă doar o creare reușită. Migrarea `deploy/mariadb/guild-name-unique.sql` se aplică înainte de buildul GAME pe toate core-urile. Dacă există nume care colizionează conform collation-ului curent, migrarea se oprește și datele trebuie corectate înainte de deploy.
- Buildul GAME x64 Release și testele în windowed pe clona izolată au trecut pentru creare, plata de 200.000 Yang și un item 70101 în localizarea English, 15 grade și membrul lider în SQL, apoi refuzul duplicatului cu altă capitalizare fără debit. Date în `.network-sql-playtest/sql-flows-20261206-retry`. Rollback de cod prin revert la `14ff275` și rebuild GAME. Indexul poate fi retras separat prin `DROP INDEX uq_guild_name ON guild` dacă este necesar. `INSERT` rămâne sincron până la proiectarea unui flux asincron care să păstreze ordinea confirmării și a plății.

## [OpenAI] 2026-12-06 — Corectarea poziției trimise clientului la teleportare

- În `src/game/input_db.cpp`, `CInputDB::PlayerLoad` stabilește poziția accesibilă înainte de `MainCharacterPacket`. Folosește căutarea existentă în vecinătate și, la nevoie, punctul de rezervă al regatului. În `src/game/input_login.cpp`, `CInputLogin::Entergame` plasează personajul la poziția deja stabilită. Dacă nici punctul de rezervă nu duce la o poziție accesibilă, serverul închide sesiunea de încărcare și consemnează eroarea. Remedierea este în commitul `5a915ce` pe ramura `fix/warp-spawn-position`.
- Buildul GAME x64 Release și testele cu clientul actual în windowed au trecut pe copia izolată. Pentru `/warp 80 1625`, clientul a primit destinația corectată `(90800, 111400)` încă din faza de încărcare. La 2,5 s de repaus, Z era `20097,582`, egal cu înălțimea terenului. În baseline, clientul primea `(8000, 162500)` și rămânea la Z `0` după plasarea efectivă. Pentru `/warp 4701 9519`, clientul a primit `(470100, 951900)` și Z a fost `19858,750`, egal cu terenul. Logurile sunt în `.network-sql-playtest/warp-spawn-20261206-baseline` și `.network-sql-playtest/warp-spawn-20261206-verified`. Am adăugat reîncercarea restaurării copiei după ce Windows a eliberat cu întârziere executabilul la prima rulare cu patch.
- Instalarea necesită rebuild și restart pentru GAME. Pentru rollback, reinstalează buildul GAME anterior sau aplică revert la `5a915ce` și reconstruiește. Clientul folosește același format al pachetului `MAIN_CHARACTER`.

## [OpenAI] 2026-12-06 — Remedierea scurgerii de referințe din `CFlare`

- Am trecut `SFlarePiece` la ownership direct în vectorul `CFlare` și am înlocuit lista la reinițializare. Fișierele afectate sunt `src/EterLib/LensFlare.cpp` și `src/EterLib/LensFlare.h`. Patchul este în commitul `c9d45c8`, pe `diag/client-warp-memory`, și necesită rebuildul clientului pentru instalare. Rebuildul x64 Release a trecut. Rollback-ul patchului se face prin revertul acestui commit sau prin folosirea buildului anterior.
- Am repetat benchmarkul în windowed, exclusiv în copia izolată. Referințele de lens flare au rămas la 8 pe ambele trasee. Retenția globală de RAM și GPU a persistat. Un test separat după ultimul checkpoint a confirmat în Joan Z `0` în repaus la destinația corectată și revenirea la `20097,582` după mișcare. Datele sunt în `BENCHMARKS.md`. Am oprit serviciile de test și am restaurat fișierele temporare și poziția personajului din copie.

## [OpenAI] 2026-12-06 — Diagnostic comparativ al teleportărilor și al memoriei clientului

- Am adăugat inventarul de resurse și texturi D3D în `ResourceManager.cpp`, `ResourceManager.h` și `PythonApplicationModule.cpp` pe ramura izolată `diag/client-warp-memory` (`def3ddd`). Buildul Release a trecut. Două rulări windowed pe copia izolată au verificat 12 teleportări și 13 checkpointuri fiecare. Rezultatele și scurgerea de referințe din `CFlare::Init` sunt documentate în `BENCHMARKS.md`.
- Am corelat ecranul gri din Joan cu redirecționarea de la o destinație nevalidă după trimiterea coordonatelor inițiale. Am închis serviciile izolate și am restaurat poziția personajului, fișierele clientului și configurațiile core-urilor din copie. Buildurile instalate nu au fost modificate.

## [OpenAI] 2026-12-06 — Verificarea memoriei clientului la teleportare

- Am măsurat clientul actual în mod fereastră pe copia izolată, la 12 treceri între A1 și B1. Între cele două măsurători la 70 s pe A1 au rămas +31,75 MiB memorie privată și +23,57 MiB GPU dedicat. Am documentat rezultatele, limitele și dovezile în `BENCHMARKS.md`. Buildurile instalate nu au fost modificate.

## [OpenAI] 2026-12-06 — Propunere de teleport la gardianul breslei

- Am adăugat în `ROADMAP.md` opțiunea GM `/warp gardian [1|2|3]` pentru cei trei gardieni din Map1. Este o propunere, fără modificări de cod sau deploy.

## [Gemini] 2026-12-06 — Merge `fix/client-stability` în `main` (client)

- [Gemini] Am integrat ramura clientului `fix/client-stability` (`899ec0a`: fix-uri null pointer `SpeedTreeWrapper.cpp` / `SpeedGrassWrapper.cpp` și upload texturi compatibil Direct3D 9Ex în `GrpImageTexture.cpp`) în `m2dev-client-src` (`main`), prin commitul de merge `09ca9f4` (părinți `a755511` și `899ec0a`).
- [Gemini] Executabilul `m2dev-client/Metin2_Release.exe` (x64 Release) compilat din `899ec0a` era deja instalat anterior; nu a fost necesară recompilare suplimentară și nu s-au modificat binarele serverului sau baza de date.
- [Gemini] Pentru rollback în `m2dev-client-src` (`main`), revino asupra commitului `09ca9f4`; executabilul anterior este în `_backup_bin_20261206/Metin2_Release.exe`.

## [OpenAI] 2026-12-06 — Adresa de conectare a clientului local

- Intrarea „Metin2” folosea `localhost`, dar AUTH și CH1 ascultau la `192.168.1.62`. Am actualizat `SERVER_IP` în `m2dev-client/assets/root/serverinfo.py` și am reconstruit `m2dev-client/pack/root.pck`. Executabilul clientului, intrarea separată „Test” și procesele serverului nu au fost modificate.
- O copie a clientului actual, în windowed, a citit noua adresă, a finalizat handshake-ul cu AUTH activ pe portul 11000 și a primit răspunsul așteptat `NOID` pentru contul fictiv folosit. Testul verifică legătura cu autentificarea, fără login pe un cont real. Dovadă în `_backup_client_endpoint_20261206_004310/client-auth-probe.txt`. Restaurează `root.pck` și `serverinfo.py` din același director pentru rollback. Schimbarea packului se aplică la următoarea pornire a clientului.

## [OpenAI] 2026-12-06 — Deploy main, backup MariaDB și migrare InnoDB

- Am integrat în `main` și ramura `fix/stability-fixes` (`0828d6a`), la cererea utilizatorului. Commitul de merge `906b15b` are părinții `8712ba3` și `0828d6a`. Buildul Windows x64 Release din `.main-release-build` a produs `db.exe` și `game.exe`. În copia izolată, clientul actual în windowed s-a autentificat și a intrat în Map1.
- Am făcut backup pentru `account`, `player`, `common`, `log` și `hotbackup`, după oprirea proceselor jocului și blocarea la citire a celor 69 de tabele. Dumpul final este `_backup_main_deploy_20261206_002925/mariadb-before-deploy.sql`. SHA-256 `B2D453AD73B2C3EBD459B0589C3A244B3AF536498AD76FAC47E2E5C4D0C5D552`. Restaurarea într-o MariaDB izolată a confirmat cele cinci scheme, șase numărători de rânduri și cinci checksum-uri identice cu sursa. Executabilele anterioare și configurațiile esențiale sunt în `server-files` din același backup.
- Am aplicat `player-create-innodb.sql`, `player-award-delete-innodb.sql` și `guild-leadership-innodb.sql` în schema activă. Tabelele convertite sunt `player`, `player_index`, `player_deleted`, `item_award` și `guild_member`. Numărul de rânduri și checksum-urile au rămas identice. Toate cele zece tabele verificate la pornirea noului DB folosesc InnoDB.
- Am instalat și verificat prin hash 17 executabile în `m2dev-server/share/bin` și `m2dev-server/channels`, inclusiv `channels/db/db.exe`. DB, AUTH, CH1 core1–3 și CH99 au pornit. DB a acceptat legăturile interne și a confirmat înregistrarea core-urilor. DB și P2P ascultă pe loopback. Clientul instalat și configurația serviciului MariaDB au rămas la versiunile existente.
- Dovezile sunt în `postdeploy-engines.txt`, `predeploy-table-counts-checksums.txt`, `installed-binary-hashes.txt` și `postdeploy-listeners.csv` din directorul de backup. Pentru rollback de binare se folosesc fișierele din `server-files` cu jocul oprit. Restaurarea integrală a dumpului readuce datele la momentul backupului și cere o fereastră separată de mentenanță.

## [OpenAI] 2026-12-06 — Verificarea binarelor și a schemei active

- `8712ba3` este commitul de merge din sursa locală a serverului. Verificarea hashurilor confirmă că în `m2dev-client` este clientul compilat din `899ec0a`, iar GAME/AUTH din `m2dev-server` corespund buildului `0828d6a`. Executabilul DB activ din `channels/db` diferă de buildul SQL testat în copia izolată.
- Pe MariaDB activ, portul 3306, au fost confirmate ca Aria `player`, `player_index`, `player_deleted`, `item_award` și `guild_member`. `item`, `guild`, `guild_war_reservation`, `guild_war_bet` și `change_empire` folosesc deja InnoDB. Verificările au fost doar în citire, fără instalare sau migrare.
- Am înregistrat în `MEMORY.md` regula de a documenta fiecare intervenție tehnică în changelog și a prefixa fragmentele noi cu `[OpenAI]`.

## 2026-12-06 — Integrare locală în main

- Ramura serverului `fix/network-sql-hardening` (`ffeea7c`) a fost integrată în `main` prin commitul de merge `8712ba3`. Conținutul rezultat este identic cu ramura testată. Verificarea Git a confirmat un worktree curat. Fără push, deploy sau migrare SQL în această intervenție.

## 2026-12-06 — Lot SQL testat în copia izolată

- **Branch și worktree.** `fix/network-sql-hardening` în `C:/Users/djseb/.codex/worktrees/sql-runtime/mt2dev-server-src`.
- **`65182a2`** — `src/game/char_change_empire.cpp`, `src/db/ClientManager.cpp`. Tranzacție pentru imperiu și contor. Rollbackul a trecut în SQL, iar refuzul unui membru de breaslă a trecut cu clientul actual în windowed.
- **`aee4614`** — `src/libsql/AsyncSQL.cpp`, `src/libsql/AsyncSQL.h`. Sincronizarea inițializării conexiunii cu schimbarea charsetului. Startupul izolat a trecut cu English și Brazil.
- **`ffeea7c`** — `src/game/guild.cpp`, `src/game/guild.h`. Verificarea asincronă a cooldownului de invitații în localizarea Brazil. Refuzul și acceptarea au trecut cu doi clienți actuali în mod fereastră.
- **Binare.** `db.exe` și `game.exe` Windows x64 Release au fost compilate și folosite în `.network-sql-playtest`. Binarele instalate și baza activă nu au primit deploy sau migrare în acest lot.

## 2026-12-06 — Deploy local binare noi (GAME + Client)

- **Binare instalate activ:**
  - `game.exe` compilat din `mt2dev-server-src-worktrees/stability-fixes` (commit `0828d6a`, branch `fix/stability-fixes`) → copiat în:
    - `m2dev-server/share/bin/game.exe`
    - `m2dev-server/channels/auth/game_auth.exe`
    - `m2dev-server/channels/channel1/core1/channel1_core1.exe`
    - `m2dev-server/channels/channel1/core2/channel1_core2.exe`
    - `m2dev-server/channels/channel1/core3/channel1_core3.exe`
    - `m2dev-server/channels/channel99/core1/channel99_core1.exe`
  - `Metin2_Release.exe` compilat din `m2dev-client-src-worktrees/client-stability` (commit `899ec0a`, branch `fix/client-stability`) → copiat în `m2dev-client/Metin2_Release.exe`.
- **Neinstalat intenționat:** `db.exe` original (`m2dev-server/share/bin/db.exe` și `channels/db/db.exe`) a fost păstrat, deoarece tabelele din baza `player` instalată (`player`, `player_index`, `player_deleted`, `item_award`, `guild_member`) sunt încă pe motorul `Aria`, iar `db.exe` din `fix/stability-fixes` necesită `InnoDB`.
- **Backup & Rollback:** Binarele originale (`game.exe`, `Metin2_Release.exe`) sunt salvate în `C:\Users\djseb\Desktop\ServerMT2\_backup_bin_20261206\`.

---

## Modificări incluse în binarele compilate

### Server — branch `fix/stability-fixes` (pornit din `fix/network-sql-hardening` `9fc9e1a`)
1. **`b7e1fb1`** — `src/game/event.cpp`: resetare `q_el = NULL` la dequeue, `event_cancel`, `pElem->bCancel` și `event_destroy` (elimină use-after-free în callback-uri).
2. **`1671029`** — Lot stabilitate și integritate:
   - `src/game/building.cpp` (`CLand::DeleteObject`): `m_map_pkObjectByVID.erase(dwVID)` în loc de `dwID` (elimină dangling pointer).
   - `src/game/input_login.cpp` (`CInputLogin::Empire`): validare `p->bEmpire < 1` și `r.id == 0`.
   - `src/game/cmd_gm.cpp` (`do_set` alignment): `tch->GetRealAlignment()` în loc de `ch->GetRealAlignment()`.
   - `src/db/ClientManager.cpp` (`RESULT_SAFEBOX_CHANGE_PASSWORD`): `INSERT INTO safebox` când rândul lipsește și parola veche este `"000000"`.
3. **`7a97839`** — Al doilea lot stabilitate, securitate și combat:
   - `src/game/constants.cpp` (`aiPolymorphPowerByLevel`): adăugat elementul pentru nivelul 0 (`10`), astfel încât Polymorph P (nivel 40) să returneze `100` în loc de `0`.
   - `src/game/char_item.cpp`: bitwise OR (`|`) → logical OR (`||`) pentru vnum `50200`/`71049`.
   - `src/game/questmanager.cpp` (`CQuestManager::Kill`): verificări null pentru `ch`, `pPC` și `GetPC(leader->GetPlayerID())`.
   - `src/game/shop_manager.cpp` (`CShopManager::Sell`): calcul preț vânzare în `int64_t` (prevenire overflow 32-bit).
   - `src/game/cmd_gm.cpp` (`do_disconnect`): trimitere `GD::DC` către DB înainte de `DestroyDesc(d)` (invalidare `LoginKey` la `/dc`).
4. **`5145f9f`** — Phase 3 CPU & RAM (lot 1):
   - `src/libthecore/fdwatch.cpp`: `fdwatch_check_fd_by_idx` pe Windows (`__USE_SELECT__`), reducând polling-ul de la `O(N²)` la `O(N)`.
   - `src/game/char_manager.cpp`: reutilizare vectori snapshot (`s_vecPC`, `s_vecState`) în `CHARACTER_MANAGER::Update`.
5. **`0300e1d`** — Phase 3 CPU & RAM (lot 2):
   - `src/game/char_state.cpp`: eșalonare `UpdateSectree()` pe 16 pulse-uri după `GetVID()`.
   - `src/game/sectree.h`: `collector.result.reserve(total)` în `SECTREE::ForEachAround`.
6. **`0828d6a`** — Phase 3 Networking:
   - `src/libthecore/fdwatch.cpp`: suport real `oneshot` pentru `FDW_WRITE` pe Windows (`FDW_WRITE_ONESHOT`), păstrând socket-urile persistente (`desc_client.cpp:102`).
   - `src/game/main.cpp`: intercalare `io_loop(main_fdw)` la fiecare 5 pulse-uri în timpul catch-up-ului `while (passed_pulses--)`.

### Client — branch `fix/client-stability` (pornit din `main` `a755511`)
1. **`899ec0a`** — Stabilitate și D3D9Ex:
   - `src/SpeedTreeLib/SpeedTreeWrapper.cpp` & `SpeedGrassWrapper.cpp`: verificări `!IsEmpty()` și `nullptr` pentru texturi lipsă.
   - `src/EterLib/GrpImageTexture.cpp` (`CreateFromSTB` și `CreateFromDecodedData`): înlocuire `D3DPOOL_MANAGED` (eșua pe `Direct3DCreate9Ex`) cu staging `D3DPOOL_SYSTEMMEM` → `UpdateTexture` în `D3DPOOL_DEFAULT`, respectând `rect.Pitch`.
