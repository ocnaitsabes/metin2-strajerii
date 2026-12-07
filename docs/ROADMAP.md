# Roadmap ServerMT2

Baza proiectului se decide între M2Dev și MartySama după inventarul sistemelor funcționale din [analiza de decizie](ANALIZA_M2DEV_MARTYSAMA.md). Ținta de producție este FreeBSD sau Linux. Ideile de mai jos provin din changelog-ul EterCore Dx9Ex și Legacy v5.9 și sunt propuneri de evaluat. Modificările de cod vor porni dintr-o copie de lucru separată, după ce salvăm în Git starea locală.

## Prioritatea curentă

- [x] **Validarea lungimii pachetelor în GAME și AUTH.** Fixul `05f232e` este integrat în `main` și inclus în buildul `dab988c` instalat. Detalii în [changelog](CHANGELOG.md#openai-2026-12-06--deploy-coordonat-game-auth-db-și-client-din-main).
- [ ] Continuă auditul și remediile prioritare din M2Dev înainte de accesul public.

## Client și performanță

- [ ] **Încărcarea texturilor și memoria.** Verifică traseul DDS și eliberarea texturilor și a referințelor D3D9Ex la schimbarea hărții. Comparația A1–B1 din `BENCHMARKS.md` a arătat memorie privată și GPU dedicat rămase alocate după revenirea pe aceeași hartă. Profilează alocările pe teleportări în același core și între core-uri. Măsoară separat RAM-ul procesului, memoria GPU și timpii de încărcare.
- [ ] **Randare, zone și etichete.** Profilează timpii pe cadru în piață aglomerată și pe o hartă cu multe obiecte. Evaluează actualizarea zonelor, TextTail, randarea modelelor și încărcarea LOD pe baza profilului.
- [ ] **`ENABLE_AREA_OPTIMIZATION` (rescris curat pe 64-bit, la nevoie).** Dacă profilarea pe hărți dense arată stutter la încărcarea obiectelor statice, implementează încărcarea progresivă pe distanță inspirată din MartySama `Area.cpp` / `MapOutdoorUpdate.cpp`, rescrisă fără cast-urile 32-bit (`(DWORD)pEffectInstance` → `uintptr_t` / pointer direct).
- [ ] **MSAA 8× opțional.** Verifică suportul pentru backbuffer și depth-stencil, cu revenire automată la o valoare suportată. Compară timpii pe cadru la aceeași rezoluție și în aceeași scenă.
- [ ] **Migrare client MartySama la x64 + Python 3.14 / 3.15+.** Portarea clientului de pe Win32 (32-bit) + Python 2.7 pe arhitectură 64-bit (`x64`) și Python 3 modern (`3.14` / `3.15+`): actualizare dependințe (`Extern` x64: `Granny`, `SpeedTree`, `Crypto++`, `DevIL`, `LZO`, `libjpeg`, `Python3`), audit cast-uri `DWORD`/pointer (`uintptr_t`), migrare C-API Python (`PyString` → `PyUnicode`, `PyInt` → `PyLong`, `PyInit_*`) și migrare scripturi client (`root`/`uiscript`) la Python 3. *(Notă: de evaluat după stabilizarea MVP-ului, deoarece e un refactor mare cu impact pe tot clientul.)*

## Gameplay și administrare

- [ ] **Revizuire și personalizare comenzi GM (notă obligatorie).** Trebuie modificate și reorganizate comenzile GM și gradele lor de permisiune (`LOW_WIZARD`, `WIZARD`, `HIGH_WIZARD`, `GOD`, `IMPLEMENTOR`), inclusiv auditul comenzilor sensibile (ex. `/shutdown` aflat implicit la `HIGH_WIZARD` față de comenzile de item/set/reload aflate la `GOD`/`IMPLEMENTOR`) și evaluarea portării comenzilor utile din MartySama (`/rewarp`, `/autostack`, `/force_logout`, `/click_safebox`, `/add_rare_attr`, `/change_rare_attr`, `/big_notice_map`, `/notice_test`, aliasuri `/ma`, `/mc`, `/mm`).
- [ ] **Teleport GM la gardianul breslei.** Adaugă `/warp gardian 1`, `/warp gardian 2` și `/warp gardian 3` pentru gardienii din Map1 (Shinsoo, Chunjo și Jinno). Fără număr, `/warp gardian` poate folosi regatul personajului. Păstrează permisiunea GM și sintaxa existentă pentru nume și coordonate. Verifică poziția fiecărui gardian și teleportarea între core-uri.
- [ ] **Auto-stack pentru cumpărare, crafting și recompense.** Refolosește regulile de stacking existente și verifică socket-urile, atributele, limita stack-ului și inventarul plin.
- [ ] **Multi-pick, loot filter și minat.** Evaluează ridicarea obiectelor din apropiere, filtrarea loot-ului și automatizările de minat. Păstrează regulile serverului pentru distanță, proprietate, cooldown și capacitatea inventarului.
- [ ] **Dragon Soul și Won.** Evaluează separat gradele și operațiile de inventar Dragon Soul, respectiv moneda Won, schimbul Won–Yang și persistența tranzacțiilor.
- [ ] **Import mobi și armuri noi (pack v24).** Adaugă selectiv din pack-ul `S3llMetin2 v24` (MartySama) monștrii și armurile noi care lipsesc din M2Dev (proto-uri server/client, modele, texturi, `npclist`, `msm` — excluzând permanent Wolfman și Acce/Sash).
- [ ] **Fixuri de stabilitate și integritate.** Verifică individual dacă se aplică pe M2Dev problemele de sesiune după ban (`LoginKey` exploit, `Empire account IDs` abuse), schimbarea channel-ului în dungeon (`ENABLE_MOVE_CHANNEL`), anularea evenimentelor (`Event cancel dangling`), efectele pet (`Pet effect memory corruption`), safebox (`Moving belt to safebox`, `Safebox update password if row missing`), cleanup-ul obiectelor de breaslă și sincronizarea listei de prieteni (`ENABLE_MESSENGER_REMOVE_SYNC`). Confirmă problema în sursa noastră înainte de implementare.
- [ ] **Fixuri critice suplimentare (v5.8–v5.9):**
  - *Securitate & Exploit-uri:* `DO_YOU_SELL_ITEM` double yang, `ResendQuery uiSQLErrno unset` (`libsql`).
  - *Stabilitate & Memory:* `SpeedTree memory corruption` (textură lipsă), `Missing nullptr checks` pentru pack/models/resources, `DDS header loader miscalculations`, `ENABLE_RECURSIVE_UI_DESTROY` instability, `DoSetTypes::ALIGNMENT` target exists, `Some bitwise OR checks replaced with logical OR`.
  - *Gameplay & Combat:* `Attack missing hits` / `Missing hits from mount with high speed`, `ENABLE_KILL_EVENT_FIX`, `polymorph p grade power level`, `Green/purple potions` double sound, `with` scripts not selecting quest.
  - *Curățenie & Build:* `Fix Warnings for server src on Windows`, eliminare cod mort (`billing`, `login_sim`, `castle`, `SpeedGrass`, `__deposit_limit`).
- [ ] **Regen și statusul channel-urilor.** Măsoară costul evenimentelor periodice de spawn și al cererilor de status înainte de a schimba programarea sau caching-ul.
- [ ] **Unelte și mentenabilitate.** Evaluează generarea `serverinfo.py`, diagnosticarea SQL și îmbunătățirile punctuale de build Windows. Prioritizează problemele reproductibile.

## Migrare pe FreeBSD sau Linux (VPS producție)

- [ ] **Alegerea OS-ului de producție și a bazei.** MartySama are deja un server funcțional pe FreeBSD cu `kqueue`. Evaluează portarea pe Linux separat dacă alegem Linux. Pentru M2Dev, evaluează portarea pe OS-ul ales înainte de decizia finală.
- [ ] **Dacă alegem M2Dev și Linux, portare și migrare server M2Dev x64** (distribuția se stabilește ulterior).
  - Adaugă backend nativ `epoll` în `src/libthecore/fdwatch.cpp` pentru `OS_LINUX` (înlocuind fallback-ul `select()` cu limita `FD_SETSIZE = 1024`).
  - Auditează tipurile `long` (`LP64` 8 bytes pe Linux x64 vs `LLP64` 4 bytes pe Windows x64) în `packet.h`, `tables.h` și structurile binare pentru compatibilitate 100% cu clientul Windows x64.
  - Testează build-ul CMake nativ (GCC/Clang C++20), adaptează scripturile de start/stop (`systemd` / Python), configurează firewall (`nftables`/`ufw`) cu izolare MariaDB/DB/P2P și rulează un playtest complet de pe clientul Windows.

## Sisteme QoL, Economie & Gameplay (inspirație Origins2 Global)

*(Excluderi permanente respectate: fără Wolfman/Lycan și fără Acce/Sash.)*

### Quick Wins (Client UI / Quest / Server minor)
- [ ] **Refinement Window Rework:** indicatori verde/roșu pe materialele de upgrade (`ai/necesar`) + afișare șansă exactă de reușită.
- [ ] **Farming Session Tracker:** extindere la widget-ul `Drop-uri` cu cronometru, mobi/metine ucise/oră, Yang total și lista itemelor farmate în sesiune + `Reset`.
- [ ] **Biolog rapid (`F8`):** panou dedicat de Biolog de oriunde, cu progres clar, timp de așteptare redus/eliminat și suport Elixirul Cercetătorului.
- [ ] **Auto-Revive countdown:** afișare secunde rămase pe butonul „Restart Here”.
- [ ] **Atlas / Minimap Rework (`M`):** căutare NPC/boss/warp direct pe hartă + toggle-uri independente.
- [ ] **Starter Pack modern & recompense pe praguri (Lv. 30 / 50 / 75 / 90):** echipament +9 început, Inel Teleportare, Mantie Curaj, cal/mount starter, Cufăr Ucenic și recompense automate pe praguri.
- [ ] **Rank Progression:** bonusuri PvM/PvP progresive pentru gradele pozitive mari (ex. 20k → 40k Rank).

### QoL Core
- [ ] **Special Storage (`U` — 4 categorii):** inventar separat pentru Upgrade, Cărți, Pietre și Cufere.
- [ ] **Equipment Changer (`Ctrl + F`):** 3–5 preset-uri de echipament (PvM / PvP / Boss) cu schimbare dintr-un click.
- [ ] **Auto Skill Reader:** citire automată Cărți / Pietre Spirit până la G/P folosind Exorcizare și Citit Concentrat din inventar.
- [ ] **Metin Queue (`Shift + Click Dreapta`):** coadă de 3–5 Metine apropiate cu trecere automată (`Ctrl + Click` golește coada).
- [ ] **Pity System la Upgrade:** contor de eșecuri pe iteme endgame care garantează reușita după N încercări.
- [ ] **Switchbot integrat:** schimbător de bonusuri în client cu preview și oprire automată la combinația țintă.
- [ ] **Game Options modern:** categorii organizate + profiluri salvate + setări grafice (`MSAA_LEVEL`, `Fog`, `Gamma`, `Hide Effects/Pets/Shops`) și Loot Filter.

### Economie & Anti-Abuse (înainte de lansare publică)
- [ ] **Offline Shop + Search Shop:** magazine offline în Map1 + fereastră de căutare după nume, categorie, nivel, preț și cumpărare directă.
- [ ] **Multifarm Block:** limitare drop activ la max. 2 conturi per PC (cu indicator vizual și toggle rapid; shop/buff rămân permise).

### Conținut, Dungeon-uri & Retenție (Phase 7)
- [ ] **Dungeon Info Panel (Explorer):** listă unificată a dungeon-urilor cu nivel, bilet, cooldown rămas, teleport direct și drop boss.
- [ ] **In-Game Wiki (`H`):** ghid integrat generat din tabelele reale ale serverului (`mob_drop_item`, `refine_proto`, dungeon-uri).
- [ ] **World Bosses pe program + Daily/Weekly Battle Pass + Global Challenges:** șefi pe orar fix (la 3–4 ore) + obiective zilnice/săptămânale cu recompense.
- [ ] **Ranked Arena PvP:** sezoane 1v1 / 2v2 / Guild War cu ligi (Bronze → Challenger) și recompense de sezon.

## Game Design (direcție server & economie — call Uaka, Sebastian, CapitanuBumbu)

### Direcție generală & Progresie
- [ ] **Stil & ritm (tip Merlis / Eldra):** progresie rapidă (`Lv. 90 → 99/105` în ~1–2 ore); de la **Lv. 105+** creșterea se mută la **Metine în Pădurea Fermecată**.
- [ ] **Alchimie & Echipament:** Alchimie până la **Mitică +6** *(suport nativ MartySama)* și evoluții de iteme până la **Zodiac inclusiv**.
- [ ] **Simplificare bonusuri endgame:** la nivel mic (DT, Azrael, Regina Păianjen) rămân bonusurile clasice; de la **Lv. 90+** (Nemere/Razador+), bonusuri unificate pe **Diavol + Orc**.
- [ ] **Minerit util:** drop de cărți de minerit (vandabile pe piață) + crafting finisaje din minereuri.

### Boși, Temnițe & Echilibru Metine ↔ Boși
- [ ] **Ordine temnițe endgame:** **Nemere → Razador → Jotun → Hydra**, plus **World Boss** pe program și **boși de hartă**.
- [ ] **Mecanică dungeon & anti-inflație:**
  - Intrări fără limită zilnică artificială, dar cu **cooldown echilibrat** + **bilete de intrare farmate la Metine** (leagă economia Metine ↔ Boși).
  - Uciderea **Hydra** poate dropa item/efect de reducere a cooldown-ului pentru temnițele anterioare.
  - **Scalare Solo vs. Grup:** solo oferă 2 cufere, în grup 1 cufăr/jucător (de calibrat cu cooldown-ul pentru a evita inflația).
  - **Cerințe de echipare la boși:** afișate ca **recomandare vizuală** (verde/galben/roșu) în Dungeon Info Panel (fără blocaj hard frustrant la intrare).

### Sisteme de suport, Pets, Mounts & Costume
- [ ] **Buff Portabil (Buffi):** obligatoriu (elimină al doilea cont); deblocare și upgrade skill-uri prin iteme din Item Shop **vandabile pe Yang**.
- [ ] **Pets & Mounts pe roluri:** pet-uri dedicate (**EXP, Mob, Boss, Semi-om, Rezistență**) + mount-uri situaționale.
- [ ] **Costume cu bonusuri & Aură:** armură, cască, armă + **Costum de Aură**. *(Decizie deschisă: în call a fost menționată șarfa; conform `AGENTS.md`, Acce/Sash și Wolfman rămân excluse permanent până la o decizie contrară explicită.)*
- [ ] **Battle Pass cu recompense permanente:** recompense permanente orientate pe **cosmetice / QoL / skin-uri / titluri non-stackabile** (fără power creep infinit care blochează jucătorii noi).

### Item Shop, Premium & Economie F2P-friendly
- [ ] **Item Shop 100% vandabil pe Yang** între jucători; durate standard: `3 zile`, `7 zile`, `15 zile`, `Permanent`.
- [ ] **Trial de lansare (prima săptămână):** Pachet Premium + Auto Pick-up gratuit pentru toți jucătorii (7 zile).
- [ ] **Pachete & limite QoL Premium:**
  - **Metin Queue:** `3` Metine gratis / `6` Metine cu Premium.
  - **Auto-Hunt:** disponibil exclusiv pe Premium, combinat obligatoriu cu **Multifarm Block (max. 2 conturi/PC)** și restricții anti-abuz economic.
  - **Mantia Curajului Premium**, **Auto Pick-up Premium**, **Pachet Premium**.
- [ ] **Piață (MVP):** Offline Shop + Search Shop cu cumpărare directă.
- [ ] **Eventuri PvP (1v1 / 2v2 / 5v5 Guildă):** activate progresiv după creșterea comunității (la lansare focus pe PvM + 1v1 / War clasic).

### Ordine recomandată de execuție (MVP → Endgame)
1. **Faza 1 — Piață & Farm (MVP lansabil):** Offline Shop + Search Shop → Buffi portabil → Metin Queue (`3/6`) → Multifarm Block (`2/PC`) → Dungeon Info Panel.
2. **Faza 2 — Progresie & Retenție:** Echilibrare EXP/drop/boși (`Nemere → Razador → Jotun → Hydra` + World Boss) → Pets/Mounts pe roluri → Battle Pass → Item Shop vandabil pe Yang.
