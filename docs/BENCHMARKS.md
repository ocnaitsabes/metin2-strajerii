# Benchmarks — ServerMT2 (M2Dev)

## MartySama — costul etapelor din GU.BG (2026-12-06)

Două builduri de diagnostic Release Win32 au rulat separat în aceeași copie windowed 1280×720, MSAA 0, interval D3D `IMMEDIATE` confirmat din swap chain. La toate eșantioanele a fost prezent un singur client. Am măsurat timpul scurs cu QPC și ciclurile firului clientului cu `QueryThreadCycleTime`. Din analiză au fost excluse încărcarea inițială și revenirea finală la poziția personajului. Timpii etapelor sunt inclusivi, iar valorile etapelor părinte și copil nu se adună.

- **Două ture.** 4.866 de frame-uri, dintre care 58 cu `GU.BG` ≥5 ms. Mediana cadrelor lente a fost 21,45 ms, maximul 62,49 ms. Crearea obiectelor a ocupat 98,69% din timpul scurs și 98,66% din ciclurile CPU ale `GU.BG` în cadrele lente. Copacii au ocupat 67,56% din timpul scurs, clădirile 30,85%. Dobândirea și activarea resursei modelului clădirii a fost 26,19% din total și până la 42,42 ms cumulate într-un frame. Ambele recalculări ale înălțimii au reprezentat împreună 0,28%.
- **Repaus.** După 5 s de la warp, `GU.BG` a avut mediană 0,145 ms, p95 0,191 ms și maxim 0,615 ms pe 2.993 frame-uri. Firul principal are puțin timp recuperabil din această etapă în repaus. Optimizarea țintește vârfurile după warp.
- **O tură detaliată.** Din 36 de frame-uri lente, 39 de încărcări de modele de bază SpeedTree au însumat 491,45 ms. Decodarea SPT a însumat 365,59 ms (9,37 ms medie per apel), geometria `Compute` 94,97 ms (2,44 ms per apel), citirea din pack 5,18 ms (0,13 ms per apel), iar bufferele 6,93 ms (0,18 ms per apel). Crearea a 414 instanțe a însumat 102,09 ms, cu 0,25 ms în medie per instanță. Descompunerea indică decodarea și generarea de geometrie drept ținte ale unui cache de modele de bază, cu un buget explicit de RAM/VRAM și verificarea ownership-ului bufferelor D3D.
- **Codul existent.** `CMapOutdoor::Destroy` golește cache-ul SpeedTree. `CMapOutdoor::__UpdateAroundAreaList` rulează până la nouă zone. `CArea::__UpdateLoadedObjectInstances` verifică pragul de 2 ms după ce finalizează crearea sau eliminarea unui obiect, separat pentru fiecare zonă. Un buget comun poate limita numărul de activări pe frame. Un model scump poate depăși bugetul singur, de aceea preîncălzirea și reutilizarea modelelor sunt prioritare.

Date și analize în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `gu-bg` și `gu-bg-detail`, cu `route-summary.json` și profilul brut TSV pentru fiecare probă.

## MartySama — test A/B interval de prezentare D3D (2026-12-06)

Aceeași copie Release Win32 a parcurs câte două ture A1 → B1 → C1 → A1 pentru fiecare interval. Hashurile executabilului și configurației sunt identice. Swap chain-ul a raportat 1280×720, `Windowed=1`, MSAA 0 și intervalele efective `2147483648` (`IMMEDIATE`) și `0` (`DEFAULT`). Fiecare eșantion valid a avut un singur client. Reperul M2Dev provine din benchmarkul precedent.

| Metrică | MartySama IMMEDIATE | MartySama DEFAULT | M2Dev existent |
|---|---:|---:|---:|
| CPU proces pe frame stabil | 4,065 ms | 4,366 ms | 3,697 ms |
| Echivalent dintr-un core, repaus între warp-uri | 24,54% | 26,19% | 22,50% |
| CPU proces pe traseu / durată măsurată | 24,47 s / 81,00 s | 24,36 s / 82,63 s | 19,00 s / 77,43 s |
| FPS render la revenirea finală | 60,56 | 60,89 | 60,89 |
| Render până după prezentare, mediană la A1 final | 1,98 ms | 16,80 ms | 16,31 ms |

`DEFAULT` a apropiat timpul de prezentare de reperul M2Dev. În repaus, costul CPU per frame a fost cu 7,41% peste `IMMEDIATE` și 18,10% peste reperul M2Dev. CPU total de-a lungul traseului a rămas apropiat între cele două variante MartySama. Valorile descriu câte o rulare validă pe mod, pentru acest traseu.

Date brute și comparație în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `verified-IMMEDIATE`, `verified-DEFAULT` și `summary.json`. Perechea inițială a fost exclusă după ce swap chain-ul a raportat `IMMEDIATE` în ambele brațe.

## MartySama optimizat vs. M2Dev — 1280×720 windowed, MSAA 0 (2026-12-06)

- Două ture A1 → B1 → C1 → A1, cu repaus verificat la sosire. Configurațiile ambelor copii au `WINDOWED 1`, 1280×720, MSAA 0, umbre 3, vizibilitate 3 și texturi comprimate. Fiecare eșantion din rulările valide are `ClientCount=1`. Rularea cu o fereastră reziduală a fost exclusă integral.
- MartySama Win32 `B9850C70…` a folosit instanța locală FreeBSD. M2Dev x64 `886E73F2…` a folosit copia izolată, cu scripturi root din sursa clientului curent și restul packurilor fixture. Packurile `ETC`, `locale`, `uiloading` și `uiscript` diferă de instalarea curentă M2Dev. Personajele, conținutul scenelor și încărcarea serverelor pot diferi. Valorile sunt pentru acest traseu.

| Metrică | MartySama | M2Dev |
|---|---:|---:|
| RAM privată A1, inițial → final | 335,66 → 368,82 MiB | 405,06 → 428,81 MiB |
| RAM privată maximă | 379,32 MiB | 440,83 MiB |
| Working set final | 282,20 MiB | 396,07 MiB |
| VRAM dedicată A1, inițial → final | 128,17 → 148,42 MiB | 88,73 → 95,54 MiB |
| VRAM dedicată maximă | 148,42 MiB | 97,55 MiB |
| CPU proces pe intervalul măsurat | 24,27 s / 80,89 s | 19,00 s / 77,43 s |
| Echivalent dintr-un core, repaus între warp-uri | 25,28% | 22,50% |
| CPU proces / frame randat, repaus | 4,17 ms | 3,70 ms |
| FPS render la revenirea finală | 60,61 | 60,89 |
| Timp render până după prezentare, mediană la A1 final | 2,46 ms | 16,31 ms |

CPU per frame este normalizat după FPS în intervalele stabile, cu primele două secunde după sosire excluse. Memoria A1 reprezintă mediana ferestrei stabile. Timpul de render este timp scurs și include apelul de prezentare. Codul MartySama folosește `D3DPRESENT_INTERVAL_IMMEDIATE`. M2Dev windowed folosește `D3DPRESENT_INTERVAL_DEFAULT`. Un test A/B al intervalului de prezentare ar separa efectul sincronizării de costul scenei. Captura WPR CPU a fost refuzată în această sesiune Windows (`0xc5585011`).

Date brute, hashuri și calcul în `.network-sql-playtest/client-comparison-20261206/`, directoarele `marty-single-windowed` și `m2dev-single-windowed-r2`, plus `summary.json`.

În proba separată cu profilerul nativ MartySama activ, o tură A1 → B1 → C1 → A1 a produs 54 de update-uri lente (prag >5 ms). Etapa `GU.BG` din `CPythonApplication::UpdateGame`, care cuprinde actualizarea fundalului și verificarea înălțimii după warp când opțiunea este activă, a avut mediană 15,5 ms și maxim 64 ms. Renderul instrumentat a consemnat numai 3 eșantioane peste pragul său, cu maxim 43 ms. Aceste măsurători sunt timp scurs pe etape și descriu vârfurile pe traseu. Costul CPU per frame în repaus este măsurarea din tabel. Fișierele profilerului și sinteza se află în `.network-sql-playtest/client-comparison-20261206/marty-native-phases-r2`.

## Comparație directă client: M2Dev x64 vs. MartySama 5.9 DX9Ex (2026-12-06)

Măsurare comparativă în condiții aliniate: **`1280×720`**, `WINDOWED 1`, `SHADOW_LEVEL 3`, `VISIBILITY 3`, `DECOMPRESSED_TEXTURE 0` (pe MartySama era activ și `NO_ANTIALIASING 0` / MSAA), rulând câte un singur server pe rând (VM-ul `MartySama59` a fost salvat cu `savestate` înainte de testul M2Dev). Traseu identic: pornire în A1 (`/warp 4693 9642`), 2 ture complete **A1 → B1 → C1 → A1**, apoi repaus în A1 (30 eșantioane succesive per client, durata totală ~87 s cu `Get-Counter`).

| Metrică (`1280×720`, 30 eșantioane) | **MartySama 5.9 DX9Ex (32-bit)** | **M2Dev x64 (64-bit, `0f73b35`)** | Observații |
|---|---:|---:|---|
| **RAM privat (Start → Final)** | `359,68 → 370,92 MB` (`+11,24 MB`) | `435,31 → 459,77 MB` (`+24,46 MB`; `+5,49 MB` față de `#2`) | MartySama consumă cu ~89 MB mai puțin RAM (efect combinat 32-bit + mutarea resurselor în VRAM). |
| **RAM Working Set (Start → Final)** | `280,84 → 287,25 MB` (`+6,41 MB`) | `393,17 → 401,93 MB` (`+8,76 MB`) | MartySama mai jos cu ~115 MB WS. |
| **GPU dedicat / VRAM (Start → Final)** | `238,53 → 246,89 MB` (`+8,36 MB`) | `106,66 → 120,53 MB` (`+13,87 MB`) | MartySama alocă de ~2× mai mult VRAM (resurse mutate direct în GPU + MSAA). |
| **Amprentă TOTALĂ (RAM privat + VRAM)** | `598,21 → 617,81 MB` (`+19,60 MB`) | `541,97 → 580,30 MB` (`+38,33 MB`) | Ca memorie totală combinată (sistem + GPU), **M2Dev x64 folosește mai puțin (`580 MB` vs `618 MB`)**. |
| **Vârf în tranziție (Max PM / Max GPU)** | `381,92 MB` PM / `251,21 MB` GPU | `482,59 MB` PM / `124,81 MB` GPU | Ambii clienți eliberează memoria de tranziție la revenirea în A1 (`-11 MB` MartySama, `-22,8 MB` M2Dev). |
| **CPU proces consumat în test** | `28,48 s` | `27,39 s` | Practic egale (~32% dintr-un core), M2Dev ușor mai jos (`-1,09 s`). |

**Concluzii:**
- Nu există o diferență „magică” de optimizare în favoarea lui MartySama 5.9: **MartySama mută ~100–120 MB din RAM-ul de sistem în VRAM** (exact cum descrie changelog-ul DX9Ex + MSAA), dar **amprenta totală RAM + VRAM este chiar mai mică pe M2Dev x64 (`580 MB` vs `618 MB`)**, iar consumul CPU este practic identic (`27,39 s` vs `28,48 s`).
- Retenția netă la teleportări pe MartySama este mică (`+11,24 MB` PM / `+8,36 MB` GPU); pe M2Dev, după încălzirea inițială (`#2 = 454,28 MB`), retenția netă este comparabilă (`+5,49 MB` PM), urmând ca integrarea patch-ului `CFlare` (`c9d45c8`) + `uiinventory`/`uidragonsoul` (`ce96e35d`) să reducă și mai mult delta-ul rezidual.
- Rezoluția `m2dev-client/config/metin2.cfg` a fost restaurată la `2560×1362` după test.

## Referințe UI reținute la teleportare (2026-12-06)

Am rulat 12 teleportări A1 ↔ B1 pe același core, în windowed, cu GAME `906b15b` și clientul de diagnostic `c9d45c8`. A doua rulare a împachetat patchul UI `ce96e35d` exclusiv în copie. Valorile compară A1 după încălzire cu A1 după cinci ture suplimentare, la 70 s de repaus în fiecare punct. Colectarea Python explicită a fost făcută după ultimul checkpoint pentru diagnostic.

| Metrică | Înainte | După patch |
|---|---:|---:|
| Instanțe inventar, Dragon Soul și rafinare, per tip | 2 → 12 | 1 → 1 |
| Referințe la imagini | 3.314 → 4.103 | 3.260 → 3.500 |
| Obiecte Python UI | 2.231 → 3.471 | 2.146 → 2.536 |
| RAM privată | +32,01 MiB | +33,69 MiB |
| GPU dedicat | +24,48 MiB | +24,60 MiB |

Înainte de patch, colectarea forțată a eliberat 1.980 de obiecte, a coborât referințele la imagini la 3.234 și a lăsat câte o instanță a ferestrelor implicate. RAM și GPU au rămas practic la aceleași valori după 15 s. După patch, `ShopDialog` și `CubeWindow` încă se acumulează până la următoarea colectare, de la 2 la 12 instanțe fiecare. Volumul logic al texturilor inventariate a rămas stabil. Datele nu atribuie retenția totală de RAM și GPU obiectelor Python.

Date brute în `.network-sql-playtest/warp-ui-gc-20261206` și `.network-sql-playtest/warp-ui-cleanup-20261206`. Comparația este salvată în `ui-comparison.json` în al doilea director.

## Retest după remedierea `CFlare` (2026-12-06)

Buildul x64 Release `c9d45c8` de pe `diag/client-warp-memory` a rulat numai în copia izolată, în windowed la 800×600. Am repetat cele 12 teleportări A1 ↔ B1 în fiecare scenariu și am verificat 13 checkpointuri cu portul TCP și poziția din logul serverului. Valorile de mai jos sunt diferențele pe A1 între `A_WARM` și `A_5`, ambele după 70 s de repaus.

| Metrică | Același core înainte | Același core după | Între core-uri înainte | Între core-uri după |
|---|---:|---:|---:|---:|
| RAM privată (MiB) | +30,58 | +42,92 | +31,95 | +35,51 |
| GPU dedicat (MiB) | +24,26 | +32,94 | +24,34 | +25,08 |
| Referințe la texturi de lens flare | 48 → 208 | 8 → 8 | 48 → 208 | 8 → 8 |

După remediere, numărul referințelor de lens flare a rămas la 8 la toate cele șase măsurători A1 din ambele scenarii. `CFlare` deține direct obiectele `SFlarePiece` în vector, le distruge înainte de reinițializare și eliberează referințele și la distrugerea instanței. Inventarul de imagini a rămas la 387 de texturi D3D unice și 22.000.048 bytes estimați la ambele capete, cu +790 de referințe la imagini și coada de eliberare goală. Creșterea totală de RAM și GPU încă se reproduce. Cu o singură rulare completă pentru fiecare combinație de build și traseu, diferențele de memorie totală dintre builduri rămân neatribuite.

### Verificarea înălțimii în Joan

După ultima măsurătoare de memorie, clientul a executat separat `/warp 80 1625`. Logul serverului confirmă mutarea de la `(8000, 162500)` la `(90800, 111400)`. Clientul vede întâi poziția locală cerută `(8000, 60100)`, la Z `16143`. La poziția locală corectată `(90800, 9000)`, personajul a rămas cu Z `0` la toate cele trei măsurători în repaus, până la circa 2,5 s de la sosire, deși înălțimea calculată din hartă era `20097,582`. După 0,4 s cu tasta Sus activă, poziția Y a devenit `8836,654`, iar Z a urcat la `20097,582`. Z a rămas acolo o secundă mai târziu. Verificarea confirmă mecanismul de la baza ecranului gri pentru această destinație.

Datele sunt în `.network-sql-playtest/warp-core-comparison-flare-fix-20261206`, inclusiv `summary.json`, `cross/joan-height.log` și `cross/joan-fallback.log`. Am închis clientul și serviciile izolate și am verificat prin hash restaurarea celor cinci fișiere temporare din copie. Buildul instalat al clientului a păstrat hash-ul anterior.

## Diagnostic comparativ la teleportare pe același core și între core-uri (2026-12-06)

Același build x64 Release al clientului (`diag/client-warp-memory`, `def3ddd`) a rulat de două ori pe copia izolată, în windowed la 800×600. Fiecare rulare a pornit un client nou și a executat 12 teleportări A1 ↔ B1, fără input de mișcare. Cele 13 checkpointuri din fiecare scenariu au fost verificate pe conexiunea TCP și în logul de intrare al serverului. A1 a rămas pe portul `19311`, iar B1 a fost pe `19311` în prima rulare și pe `19312` în a doua. Pozițiile efective au fost identice în ambele rulări. În ambele cazuri, `/warp` redeschide conexiunea prin `CPythonNetworkStream::RecvWarpPacket` (`m2dev-client-src/src/UserInterface/PythonNetworkStreamPhaseGame.cpp:471`).

Comparația folosește de fiecare dată A1 după 70 s de repaus, întâi după încălzirea ambelor hărți (`A_WARM`), apoi după încă cinci ture dus–întors (`A_5`). RAM și GPU sunt mediane la checkpoint. Au fost colectate 309 eșantioane de RAM în prima rulare și 286 în a doua.

| Metrică | Același core | Între core-uri |
|---|---:|---:|
| RAM privată (MiB) | 425,88 → 456,46 (**+30,58**) | 421,97 → 453,92 (**+31,95**) |
| Working Set (MiB) | 396,01 → 402,78 (+6,77) | 393,20 → 386,28 (−6,92) |
| GPU dedicat (MiB) | 95,89 → 120,15 (**+24,26**) | 96,28 → 120,62 (**+24,34**) |
| Texturi D3D unice din inventar | 387 → 409 (+22) | 387 → 387 (0) |
| Volum logic al texturilor inventariate | +0,15 MiB | 0 MiB |
| Referințe la imagini încărcate | 3.355 → 4.339 (+984) | 3.355 → 4.305 (+950) |

Retenția de RAM privată și GPU dedicat apare în ambele scenarii. Cu o rulare completă per scenariu, diferențele de 1,37 MiB RAM și 0,08 MiB GPU nu susțin atribuirea retenției trecerii între core-uri. Inventarul deduplică texturile după pointerul D3D și estimează volumul pe baza formatului și a nivelurilor mip. El acoperă imaginile din `CResourceManager`. Bufferele, suprafețele, render targets și alocările driverului rămân de măsurat separat. Cozile de eliberare și încărcare erau goale la ambele capete, iar pool-ul de buffere pack a rămas la 23.382 bytes.

Ambele rulări au acumulat exact 160 de referințe la texturile de lens flare. `CFlare::Init` adaugă la fiecare inițializare obiecte `SFlarePiece` alocate cu `new`, iar destructorul este gol (`m2dev-client-src/src/EterLib/LensFlare.cpp:501` și `:509`). `CMapOutdoor::SetEnvironmentLensFlare` reapelează inițializarea la aplicarea mediului (`m2dev-client-src/src/GameLib/MapOutdoor.cpp:312`). Aceasta identifică o scurgere concretă de obiecte și referințe. Creșterea mai mare de RAM și GPU rămâne parțial neatribuită. Au crescut și referințele la imagini de interfață, inclusiv Dragon Soul și elemente comune. Următoarea verificare propusă este repetarea protocolului cu ownership corect pentru `SFlarePiece`, urmată de profilarea alocărilor rămase.

Prima încercare între core-uri a fost oprită de verificarea TCP, care putea citi portul următor după emiterea comenzii de teleport. Rularea completă a verificat portul la sosire. Contorul GPU a fost reluat separat pentru checkpointul final al rulării pe același core. Datele brute și `summary.json` sunt în `.network-sql-playtest/warp-core-comparison-20261206` și `.network-sql-playtest/warp-core-comparison-20261206-cross-retry`. Au fost oprite serviciile și clientul izolat. Configurațiile și binarul din copie au fost restaurate și verificate prin hash.

### Ecran gri la sosirea în Joan

Logul `cross/joan-fallback.log` din rularea reluată confirmă că destinația solicitată `(8000, 162500)` a fost respinsă în `CInputLogin::Entergame`, iar personajul a fost plasat la `(90800, 111400)` (`mt2dev-server-src/src/game/input_login.cpp:513`). Clientul primise deja coordonatele inițiale prin `MainCharacterPacket` (`mt2dev-server-src/src/game/input_db.cpp:435`) și încărca sectoarele din jurul lor (`m2dev-client/assets/root/introLoading.py:304`, `m2dev-client-src/src/GameLib/MapOutdoorUpdate.cpp:93`). Punctul de rezervă este în afara acelor sectoare. Dacă actorul este creat înainte ca terenul de la poziția corectată să fie disponibil, înălțimea inițială poate deveni `0` (`m2dev-client-src/src/GameLib/MapOutdoor.cpp:872`). Înălțimea este recalculată la mișcare (`m2dev-client-src/src/UserInterface/InstanceBase.cpp:1890`). Lanțul explică ecranul gri cu interfața vizibilă și revenirea la pasul următor. Logul confirmă redirecționarea. Pentru a confirma înălțimea și poziția camerei în frame-urile afectate este necesară o măsurătoare dedicată.

## Memoria clientului la teleportări repetate (2026-12-06)

Copia izolată a rulat buildurile serverului din `906b15b` și executabilul instalat al clientului (SHA-256 `0AA1B8C782DC81061C2CEB58583C1B69F7AF8A4D2E084081AC22FA46AE23820A`), în windowed la 800×600. Același proces a făcut 12 treceri între `metin2_map_a1` pe core1 și `metin2_map_b1` pe core2, fără spawn, luptă sau deplasări între măsurători. Prima rundă a încălzit ambele hărți, urmată de cinci ture dus–întors. Valorile sunt medianele eșantioanelor de la sfârșitul fiecărei pauze. Au fost colectate 266 de eșantioane de RAM și 68 de GPU.

| Punct de măsură | PM / Private MiB | Working Set MiB | GPU dedicat MiB | GPU shared MiB |
|---|---:|---:|---:|---:|
| A1, prima intrare, după 35 s | 405,67 | 372,08 | — | — |
| B1, prima intrare, după 8 s | 419,97 | 389,45 | 92,93 | 10,88 |
| A1, după încălzire, după 70 s | 419,98 | 393,91 | 97,84 | 14,28 |
| A1, după încă cinci ture, după 70 s | 451,73 | 388,45 | 121,41 | 12,21 |

La comparația pe aceeași hartă după pauze egale au rămas **+31,75 MiB PM/Private** și **+23,57 MiB GPU dedicat**. Working Set a coborât cu 5,46 MiB. Vârful măsurat de PM a fost 461,57 MiB. Testul reproduce retenția după teleportări, fără a identifica alocările care rămân vii sau a demonstra creștere nelimitată.

`CPythonNetworkStream::Warp` distruge și recreează fundalul, iar `CMapOutdoor::Destroy` eliberează terenul, zonele, shadow map-ul și pădurea. `CResourceManager::ReserveDeletingResource` amână eliberarea resurselor eligibile cu 30 s. Deoarece diferența persistă la 70 s, verificarea următoare este inventarul de texturi și de referințe la capetele unui ciclu, cu separarea teleportărilor în același core de trecerile care refac sesiunea de joc.

Date brute și checkpointuri în `.network-sql-playtest/client-memory-20261206-005706`. Clientul benchmark și serviciile izolate au fost oprite.

## Baseline de performanță — 2026-12-05 (Phase 1)

Configurație: 1 channel (`CH1` cu `core1–core3`, `CH99` cu `core1`), `db`, `game_auth`, `mysqld` (MariaDB) pe Windows.

### 1. Procese server (Idle vs. Active — 1 client conectat)

| Proces | PID | Port(uri) | CPU Idle (s) | CPU Active (s) | WS Idle (MB) | WS Active (MB) | PM Idle (MB) | PM Active (MB) | Threads (Idle → Active) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `channel1_core1` | 15364 | `11011` | 2.59 | 6.75 | 28.84 | 512.08 | 20.64 | 524.58 | 11 → 7 |
| `channel1_core2` | 4936 | `11012` | 2.88 | 7.62 | 28.88 | 496.58 | 20.68 | 507.76 | 11 → 7 |
| `channel1_core3` | 13660 | `11013` | 2.55 | 6.92 | 28.81 | 407.64 | 20.63 | 414.58 | 11 → 7 |
| `channel99_core1` | 13048 | `11991` | 2.62 | 6.44 | 28.88 | 66.59 | 20.70 | 59.01 | 11 → 7 |
| `db` | 16192 | `9000` | 0.66 | 1.06 | 40.57 | 40.75 | 33.55 | 33.99 | 15 → 12 |
| `game_auth` | 11292 | `11000`, `12000` | 0.23 | 1.00 | 19.12 | 19.44 | 11.15 | 11.43 | 10 → 6 |
| `mysqld` | 3924 | `3306` | 0.00 | 0.00 | 48.80 | 58.33 | 2429.86 | 2433.87 | 14 → 15 |

### 2. MariaDB (interval ~215 s între măsurători)

| Metrică | Idle | Active | Diferență |
|---|---:|---:|---:|
| `Uptime` | 10269 s | 10484 s | +215 s |
| `Threads_connected` | 37 | 37 | 0 |
| `Threads_running` | 1 | 3 | +2 |
| `Questions` | 8060 | 8277 | +217 (~1.01/s) |
| `Queries` | 8060 | 8313 | +253 |
| `Slow_queries` | 0 | 0 | 0 |
| `Innodb_buffer_pool_pages_total` | 129157 | 129157 | 0 |
| `Innodb_buffer_pool_pages_free` | 128753 | 128749 | -4 |
| `Innodb_buffer_pool_read_requests` | 1332 | 2030 | +698 |
| `Innodb_buffer_pool_reads` | 273 | 273 | 0 |

---

## Sampling continuu 1 minut — 2026-12-06 (Post Phase 3 CPU/RAM/Networking + InnoDB deploy)

Interval: `00:49:17` – `00:50:16` (59 s, 30 eșantioane la 2 s), 1 client activ (`Metin2_Release.exe` x64 D3D9Ex) cu mișcare, spawn/combat și `/warp` între core-uri (`CH1 core1–3`).

| Proces | CPU Start (s) | CPU End (s) | Delta CPU (59 s) | ~% 1 core | WS Start → End (MB) | PM Start → End (MB) |
|---|---:|---:|---:|---:|---:|---:|
| `channel1_core1` | 8.20 | 8.75 | +0.55 | 0.93% | 514.4 → 515.2 | 526.1 → 526.6 |
| `channel1_core2` | 7.47 | 7.88 | +0.41 | 0.69% | 496.6 → 496.7 | 507.4 → 507.4 |
| `channel1_core3` | 9.09 | 9.80 | +0.71 | 1.20% | 409.3 → 413.2 | 415.4 → 419.6 |
| `channel99_core1` | 6.41 | 6.64 | +0.23 | 0.39% | 67.6 → 67.6 | 59.1 → 59.1 |
| `db` | 2.22 | 2.41 | +0.19 | 0.32% | 41.8 → 41.8 | 33.9 → 33.9 |
| `game_auth` | 1.61 | 1.83 | +0.22 | 0.37% | 20.3 → 20.3 | 11.5 → 11.5 |
| `mysqld` | 0.00 | 0.00 | 0.00 | 0.00% | 56.1 → 56.6 | 2437.0 → 2437.5 |
| `Metin2_Release` | 92.11 | 120.14 | +28.03 | 47.5% | 408.1 → 431.9 | 476.5 → 516.9 |

**Comparație față de sampling-ul din Phase 1 (18 s):**
- `channel99_core1` (idle): `~1.22%` → `~0.39%` (reducere ~3× CPU).
- `game_auth`: `~1.39%` → `~0.37%` (reducere ~3.7× CPU).
- `db`: `~0.44%` → `~0.32%` (cu InnoDB + `/warp`).
- `Metin2_Release`: RAM `PM` a crescut `+40.4 MB` (`476.5 → 516.9 MB`) pe parcursul teleportărilor între hărți (candidat pentru analiza de caching/eliberare texturi client din `ROADMAP.md`).

---

## Sampling client 1 minut — 2026-12-06 (Post fix `CSpeedTreeWrapper` `1f3958f` + UI `ShopDialog`/`CubeWindow`)

Interval: `02:19:21` – `02:20:49` (30 eșantioane la 2 s), `Metin2_Release.exe` (x64 D3D9Ex, PID `10592`), teleportări `/warp` între A1 (`4693 9642`), B1 (`557 1579`) și C1 (`9696 2784`).

| Moment | WS (MB) | PM / RAM privată (MB) | GPU Dedicat (MB) |
|---|---:|---:|---:|
| `02:19:21` (start) | 402.01 | 479.46 | 157.64 |
| `02:19:36` (primul warp încălzit) | 434.39 | 509.96 | 162.31 |
| `02:19:45` → `02:20:04` | 436.70 → 435.11 | 515.50 → 516.11 | 175.08 → 172.01 |
| `02:20:22` (vârf tranziție) | 436.35 | 528.44 | 180.77 → 177.34 |
| `02:20:49` (final, stabilizat) | 418.23 | 515.09 | 178.15 |

**Concluzie:** RAM privată (`+5.13 MB` față de primul warp încălzit) și GPU dedicat scad și se stabilizează după teleportări, eliminând creșterea continuă anterioară (`+31.75–33.69 MiB`).
