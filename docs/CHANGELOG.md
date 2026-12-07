## [OpenAI] 2026-12-08 — Deploy MartySama x64 cu ownership fix

- Backup creat înainte de instalare: `.network-sql-playtest/terrain-ownership-20261208/deploy-backup/metin2client.pre-texture-ownership-deploy.exe`, SHA-256 `6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`.
- Instalat buildul standard Release x64 din `#MartySama 5.9 DX9Ex/SRC_extracted/metin2_client_x64/Srcs/Client/bin/x64/Release/metin2client.exe` în `#MartySama 5.9 DX9Ex/Client_MartySama_x64/metin2client.exe`. Hashul instalat și al sursei coincid: `938262194D823839F21CC10A45DEE75883D5144CF9EA98DE126B69DCB437C344`. Buildul este cel standard cu fixul ownership texturi și modificările precedente din snapshot-ul local MartySama; copia `Client_memory_profile` nu a fost instalată. Workspace-ul Git nu are commituri disponibile, deci deploy-ul este urmărit prin hash, nu SHA/branch.
- Procesul țintă nu a putut fi inspectat din cauza accesului refuzat la CIM/tasklist; copierea a reușit și hashul țintă a fost verificat. Nu s-au rulat teste suplimentare și nu s-a făcut restart. Rollback: cu clientul închis, copia de backup de mai sus peste `Client_MartySama_x64/metin2client.exe`.
# Changelog — ServerMT2 (M2Dev)

## [OpenAI] 2026-12-08 — Ownership texturi de teren pe x64

- Corectat local în M2Dev (`m2dev-client-src/main`) și în MartySama `Client` și `Client_memory_profile`, fără commit sau worktree. Fișiere per arbore `GameLib/AreaTerrain.cpp`, `PRTerrainLib/Terrain.cpp` și `UserInterface/PythonMiniMap.{cpp,h}`. Domeniul este exclusiv client x64.
- Terenul eliberează exact referința COM deținută pentru fiecare splat și mască marcată. Aliasul de randare este golit înainte de eliberare. Cleanup-ul parcurge toate cele 256 de sloturi, inclusiv 0, independent de texture set. Regenerarea publică textura numai după upload-ul tuturor mip-urilor. Dacă un nivel eșuează, eliberează textura incompletă și păstrează masca precedentă când există. Crearea și upload-ul texturii de zonă marcată au o singură încercare per apel.
- `CTerrain::Clear()` eliberează referințele instanțelor de imagine pentru minimap și shadow, după resetarea aliasurilor D3D. Minimap citește textura din tile-ul actual la randare, fără cache între cadre al pointerilor D3D. Resource manager și device continuă să gestioneze referințele proprii.
- Build Release x64 reușit în toate cele trei arbori. Probe COM cu funcțiile reale și device simulat au confirmat sloturile 0 și 255, cleanup repetat, păstrarea unei referințe externe, eșecuri de creare, lock și unlock și o mască marcată invalidă. MartySama x64 standard și copia de diagnostic au trecut fiecare patru transferuri între core-uri, fără crash dump. Copia de diagnostic a rulat cu flagul A8 activ. Verificarea M2Dev a fost build plus probe COM. Dovezi în `.network-sql-playtest/terrain-ownership-20261208/`.
- Build-uri și playtest izolat, fără instalare. Pentru rollback al sursei se restaurează fișierele din `.network-sql-playtest/terrain-ownership-20261208/originals/`. Subdirectoarele `0`, `1` și `2` corespund M2Dev, MartySama x64 standard și diagnosticului. Regenerarea poate ține temporar vechea mască și textura nouă în timpul upload-ului. Retenția driverului și consumul GPU nu au fost benchmarkuite în acest lot.

## [OpenAI] 2026-12-07 — Referințe D3D la eliberarea terenului

- [OpenAI] Instrumentate exclusiv în copia `Client_memory_profile/GameLib/AreaTerrain.cpp`, fără commit, valorile returnate de `Release()` în cele trei bucle pentru măștile de teren. Compilat build de diagnostic SHA-256 `9D48D905BC9E70A1DBB6B54190683DC84B1E9234D50C894E3527BCE7220642D1` și rulat două ture în fixture. Toate cele 675 apeluri observate, din `RAW_DeallocateSplats`, au returnat 0 la primul apel. Nu s-au observat apeluri din celelalte două ramuri. Nu s-a stabilit asocierea cu fiecare alocare WPR. Detalii și limite în `BENCHMARKS.md`.
- [OpenAI] Codul existent repetă `Release()` până la zero, ceea ce poate consuma referințe aparținând altor deținători dacă acestea există. Proba nu a exercitat condiția. Nu a fost instalat un binar sau modificat codul de producție. Rollback prin eliminarea instrumentării și artefactelor de diagnostic și a intrărilor documentare.

## [OpenAI] 2026-12-07 — Capturi A8 și inventar după teleportări

- [OpenAI] Două curse izolate au capturat terenul A1 și inventare grafice. Camerele au diferit; utilizatorul a confirmat aspectul acceptabil și a cerut să trecem peste fixarea camerei. Măștile de teren au rămas 83 în ambele checkpointuri, iar pool-ul Granny liber a crescut în control 110 → 159 buffere, prin politica explicită de reutilizare. Referințele managerului au crescut 7.511 → 11.987. Date și limitări în `BENCHMARKS.md` și directoarele `visual-rgba` / `visual-a8`. Nu s-a identificat proprietarul tuturor alocărilor WPR.
- [OpenAI] Instrumentarea temporară Python a fost restaurată după teste. Fără modificări de producție, compilare nouă sau deploy. Pentru rollback se elimină scriptul de test și intrările documentare.

## [OpenAI] 2026-12-07 — Experiment A/B pentru măștile terenului

- [OpenAI] În copia `Client_memory_profile`, fără commit, a fost adăugată activarea experimentală A8 în `GameLib/AreaTerrain.cpp`. Revenirea la formatul original se face prin absența flagului sau când driverul refuză crearea texturii. Buildul Release x64 a fost folosit în fixture. Ambele probe au încheiat traseul. Măștile au scăzut de la 27,64 la 6,91 MiB logic. A8 a avut −14,67 MiB Private Bytes și −14,58 MiB GPU dedicat la checkpointul final. Creșterea după teleportări persistă. Verificarea vizuală și testarea pe alte adaptoare rămân deschise.
- [OpenAI] Stack-urile ETW pentru alocările eșantionate de 256×256 și 1024×1024 ajung în D3D9 și NVIDIA, fără cadru din executabilul clientului. Captura brută și PDB-ul potrivit au fost păstrate pentru corelări ulterioare. Detalii în `BENCHMARKS.md`. Experimentul a rulat numai în copia de diagnostic. Eliminarea flagului dezactivează varianta A8.

## [OpenAI] 2026-12-07 — Traseu cu WPR GPU activ

- [OpenAI] Utilizatorul a pornit și salvat WPR GPU în terminal administrativ; rulat traseul în clientul de diagnostic existent, fără commit și fără deploy. Două ture complete, Private Bytes +49,100 MiB, heap busy +15,819 MiB, regiuni private write-combined +22,047 MiB. ETL salvat local, fără evenimente/buffere pierdute conform tracestats. Corelarea evenimentelor DxgKrnl cu device-ul procesului arată net +97 alocări / 21,895 MiB declarate; 901 de alocări create în interval și fără stop până la final au adrese în regiuni private write-combined. Aceasta nu stabilește VRAM fizic sau ownership de nivel înalt. Metodă, sincronizare aproximativă și limite în `BENCHMARKS.md`; date în `.network-sql-playtest/marty-x64-20261207/wpr-gpu-route/`. Fără modificări de producție sau restart; rollback documentar prin eliminarea acestei intrări și a secțiunii de benchmark.

## [OpenAI] 2026-12-07 — Inventar heap nativ și GPU

- [OpenAI] Extinsă exclusiv copia locală `Client_memory_profile`, fără commit, pe `master`, cu snapshot in-process al heap-urilor Windows și al bugetului/consumului DXGI pe adaptorul D3D activ. Build diagnostic x64 SHA-256 `E265DCB4C1841A42C6502EC2A95337815CB69BE2C1EFF99B4254D093F584755D`; folosit în fixture, fără deploy live. Prima probă completă: Private Bytes +52,070 MiB, heap blocks busy +15,482 MiB, inclusiv +9,432 MiB în clasa 8–16 KiB. Snapshotul nu conține stackuri și nu dovedește ownership sau leak.
- [OpenAI] DXGI local a scăzut în timp ce contorul Windows GPU dedicat a crescut; diferența dintre contoare nu a fost explicată, deci nu se atribuie memorie internă driverului. Contul gazdei este administrator, dar procesul Codex are token Medium și grupul administrativ `deny only`; nu există captură WPR GPU. Metodă și rezultate în `BENCHMARKS.md`. Pentru rollback se elimină sursa și artefactele copiei de diagnostic și intrările documentare; fără restart sau modificare de producție.
- [OpenAI] Repetat traseul cu `VirtualQuery` în al doilea build diagnostic SHA-256 `C368EB3A6BA94D7F1ED0538787C8E9992F939EF7C831A7E264A8956E8E0A29EF`. Heap busy +15,279 MiB și aceeași creștere de 821 blocuri / 9,432 MiB în clasa 8–16 KiB; regiunile private committed +49,668 MiB, dintre care protecția `PAGE_READWRITE | PAGE_WRITECOMBINE` +22,582 MiB. Aceasta este o clasificare de protecție, nu dovadă de ownership GPU/driver. Fără instalarea buildului.

## [OpenAI] 2026-12-07 — Măsurare audio și referințe UI la teleportări

- [OpenAI] Extinsă exclusiv copia `Client_memory_profile` pe `master`, fără commit: snapshot al fișierelor audio din cache și al sloturilor BGM, plus contoare Python pentru UI/referrers. Compilat Release x64 de diagnostic SHA-256 `1962E72BF223D369F35C95586BC334DA524167203663BC9047F3F5E0F16C8AAF`, folosit doar în fixture-ul izolat; executabilul instalat verificat neschimbat (`6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`).
- [OpenAI] Proba normală a parcurs două ture: cache audio 4.288.257 → 4.444.013 bytes, BGM în cache chiar cu volum zero; `CharacterWindow` 2 → 8 → 1 după GC. Referințele UI au scăzut după GC, dar Private Bytes a rămas practic identic în intervalul de 40 s. Nu s-a inventariat memoria internă a decodoarelor. Date și metodă în `BENCHMARKS.md`.
- [OpenAI] Proba separată cu detalii deschise a păstrat legătura fereastră detalii → părinte după teleportări, dispărută după GC. Un `RecursionError` cu `lost sys.stderr` a apărut în jurnal după deschidere, fără stack; proba este exploratorie, iar contorul direct al clasei de detalii nu a potrivit capitalizarea numelui modulului. Traseul s-a încheiat și clientul a rămas responsiv. O încercare de închidere a procesului propriu pentru reluarea probei a returnat access denied; proba s-a terminat singură. Serverul VM a rămas pornit. Scriptul fixture-ului a fost restaurat. Pentru rollback se elimină modificările și artefactele copiei de diagnostic și intrările documentare; fără deploy sau restart.

## [OpenAI] 2026-12-07 — Comparare cleanup UI și priorități de profilare

- [OpenAI] Extins `INVENTAR_CLIENT_MARTYSAMA_M2DEV.md` pe `master`, fără commit: comparate cleanup-ul ferestrei de detalii, apelurile BGM la volum zero, limitele de curățare a resurselor și versiunea actuală a fixului lens flare. Documentată prioritatea investigației audio/UI, urmată de heap și WPR GPU pentru memoria neatribuită. Diferența UI este o posibilă retenție condiționată de deschiderea ferestrei, nu o cauză confirmată a benchmarkului.
- [OpenAI] Analiză statică și revizuire benchmark existent, fără modificare de cod, compilare, deploy sau restart. Rollback: eliminarea secțiunii și a acestei intrări.

## [OpenAI] 2026-12-07 — Comparație direcționată M2Dev–MartySama

- [OpenAI] Actualizat `INVENTAR_CLIENT_MARTYSAMA_M2DEV.md` pe `master`, fără commit: comparate pool-ul Granny, durata de ștergere a resurselor, traseul audio/BGM și prezentarea D3D. Ambele surse folosesc același tip de pool Granny și aceeași întârziere de 30 s; MartySama încearcă încărcarea BGM în cache înaintea fallback-ului pe fișier, iar M2Dev folosește decoder pe fișier. Impactul efectiv asupra benchmarkului nu a fost măsurat. Cache-ul audio MartySama are prag de evacuare de 64 MiB, nu limită strictă.
- [OpenAI] Numai documentație și analiză statică: fără schimbări de cod, compilare, deploy sau restart. Rollback: eliminarea secțiunii de comparație și a acestei intrări.

## [OpenAI] 2026-12-07 — Profilare buffere generale și Granny

- [OpenAI] Extinsă exclusiv copia locală de diagnostic `Client_memory_profile`, fără commit, pe `master`: registru pentru bufferele wrapperelor D3D, inventar Granny, bufferele device-ului și pool-ul de buffere deformabile. Compilat Release x64 pentru fixture-ul de test; nu a fost instalat în clientul live. Instrumentarea are overhead și acoperire parțială.
- [OpenAI] Primul build de diagnostic SHA-256 `BEE853F7CA641DE73E9D98E719894E58B62E5B2661C23AA7AFFE638F626A6644` a parcurs două ture A1–B1–C1–A1. La 70 s pe A1 inițial versus final: +45,787 MiB Private Bytes, +2,660 MiB GPU dedicat și +61 buffere vertex înregistrate (1,8616 MiB logic); modelele Granny fixe au descriptori identici. Nu se poate atribui creșterea rămasă driverului sau unui leak din aceste date. Metodă, valori și limite în `BENCHMARKS.md`.
- [OpenAI] Un al doilea build diagnostic, SHA-256 `73566B07D6216FA186B8DD856D2FFC202A5D719EE43AE72C177A4861FB3C6709`, a măsurat pool-ul Granny: 111 → 181 buffere libere și 5,34 → 7,48 MiB logic la A1/70 s. Aceasta este retenție pentru reutilizare, nu dovadă de leak; bufferele se suprapun cu registrul general. A doua probă a trecut întreg traseul; detalii și limitări în `BENCHMARKS.md`.
- [OpenAI] Profilul WPR GPU nu a putut fi pornit: Windows a returnat `0xc5585011` pentru politica de profilare a sistemului; nu există captură ETW a driverului. Pentru rollback se elimină modificările și artefactele copiei de diagnostic și intrările documentare. Fără modificări de producție sau restart de server.

## [OpenAI] 2026-12-07 — Inventar runtime D3D pentru teren și SpeedTree

- [OpenAI] Extinsă instrumentarea în copia `#MartySama 5.9 DX9Ex/SRC_extracted/metin2_client_x64/Srcs/Client_memory_profile`, fără commit. Buildul Release x64 de diagnostic are SHA-256 `442696B04126B1940AB8EA43C9788C80885C15471D3710833EA886C02CD15A4A`. Sursele și executabilul instalat nu au fost modificate; hashul live verificat anterior probei era `6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`.
- [OpenAI] Capturate bufferele active SpeedTree și teren, texturile alfa, bufferele software tiling și suprafețele de umbră la șapte checkpointuri. La 70 s pe A1 inițial și final, descriptorii obiectelor instrumentate au fost identici. RAM privată a crescut cu 49,28 MiB și GPU dedicat cu 7,90 MiB. Aceste diferențe rămân neatribuite; inventarul nu acoperă toate bufferele generale sau driverul. Dimensiunile logice și limitele sunt în `BENCHMARKS.md` și `INVENTAR_CLIENT_MARTYSAMA_M2DEV.md`.
- [OpenAI] Prima compilare a copiei a avut o declarație duplicată, corectată; prima captură a buildului de diagnostic a generat un crash dump la citirea SpeedTree. Un slot de LOD frond fără indici putea fi neinițializat; instrumentarea următoare citește numai sloturile cu indici. Cauza crash-ului nu a fost confirmată cu stack. Buildul corectat a parcurs ruta integral, cu un singur client la fiecare eșantion. Serverul live a rămas activ. Pentru rollback se elimină doar modificările și artefactele copiei de diagnostic și secțiunile documentare; nu este necesar restart sau rollback pe instalarea live.

## [OpenAI] 2026-12-07 — Inventar static D3D și comparație M2Dev

- [OpenAI] Adăugat `INVENTAR_CLIENT_MARTYSAMA_M2DEV.md` pe `master`, fără commit. Inventarul identifică punctele de creare a texturilor, bufferelor, suprafețelor, terenului, umbrelor și SpeedTree, precum și comparații concrete cu M2Dev. Sursele ambilor clienți și rezultatele din `BENCHMARKS.md` au fost verificate. Sunt consemnate diferența dintre dimensiunea descrisă și VRAM raportată, apelurile indirecte și limitele de vizibilitate asupra driverului. Inventarul static nu cuantifică încă memoria per categorie sau cauza completă a retenției.
- [OpenAI] Documentație exclusivă, fără compilare sau instalare de binare. Pentru rollback se elimină inventarul și această intrare.

## [OpenAI] 2026-12-07 — Profilare resurse UI și GC MartySama x64

- [OpenAI] Creată copia de diagnostic `Client_memory_profile`, fără commit, pornind de la sursele x64 curente. Instrumentarea expune un inventar al resurselor `CResourceManager`, referințelor și texturilor `CGraphicImage`. Compilat Release x64 într-o copie separată, fără modificarea sau instalarea executabilului de joc. Buildul de diagnostic are SHA-256 `D13EE6738C047EBAA81B5090133986CB386DF6105B2F6B8D48002713C5E2FBBD`. Clientul instalat rămâne `6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`.
- [OpenAI] Pe traseul A1–B1–C1, setul de 1.744 resurse active din manager a fost identic inițial și final după 75 s, dar referințele totale au crescut 7.831 → 12.309. Contoarele Python au arătat 2 → 5 → 8 obiecte `CharacterWindow`. O probă izolată cu GC forțat a colectat 4.334 obiecte și a redus `CharacterWindow` de la 8 la 1; după 40 s referințele managerului au scăzut 12.173 → 9.275. O probă de referințe a identificat closure-urile lambda din `uicharacternew.py` liniile 555, 569 și 570 care păstrează `self` în ferestrele vechi. Nu este demonstrat cât RAM sau VRAM poate fi economisit prin colectare ori care sunt cauzele retenției reziduale. Rezultate și limite în `BENCHMARKS.md`.
- [OpenAI] O încercare de clasificare UI a eșuat din cauza unei erori a scriptului de diagnostic; a fost corectată și repetată. Fișierele de test și sursele instrumentate sunt păstrate local pentru reproducere. Pentru rollback se elimină copia de diagnostic și intrarea de documentație; nu este necesar restart sau rollback al binarelor live. Serverul existent a rămas activ.

## [OpenAI] 2026-12-07 — Deploy live MartySama

- Deploy pe VM-ul `MartySama59` prin SSH. În `srv1/share/bin` sunt instalate `db_r41023` (SHA-256 `c6ed8e4c6d019caa10d995436f84e1024f887eb138270ba5691747274f1bc50f`) și `game_r41023` pentru GAME și AUTH (SHA-256 `45292c7aea19b2301ce4258addffb53a891500945dc1321cca44c116cc5c98f7`). Procesele vechi s-au oprit curat, iar toate cele 11 listener-e au revenit cu PID-uri noi. Cele opt tabele tranzacționale au raportat InnoDB. Fără migrare SQL sau schimbare NAT/config.
- Instalate executabilele client validate în `Client_MartySama/S3llMetin2-v24.0.0.0` și `Client_MartySama_x64`, cu SHA-256 `7713a3061b0ea96104deddf2c68da55b79867ae96da69c8f30e9ae8137dbd24a` și, respectiv, `6808548257658eb2e552b6fb9cf29ff2b1d93e5c1345248fbd90781bfc58716a`. Scripturile UI loose erau deja actualizate în ambele directoare de client. Nu există pack `root` pentru aceste două distribuții locale.
- Verificare LIVE cu executabilul Win32 instalat și contul de probă existent. Autentificarea, selecția personajului și intrarea în `metin2_map_c1` au trecut. CH1 core1 și core2 au sincronizat timpul global. Filtrul de erori critice de pornire nu a găsit potriviri. Warp-ul repetat pe ambele arhitecturi a trecut anterior în instanța izolată. Logurile de deploy și dovada live sunt în `.network-sql-playtest/marty-freebsd-20261207/deploy-live/`.
- Rollback server din `/home/marty/metin2_svfiles/main/srv1/share/bin_bak_codex_20261207_144726/`. Se oprește instanța, se restaurează împreună `db` și `game` și se pornește din nou. Backup client în `.network-sql-playtest/marty-freebsd-20261207/deploy-live/client-backup-20261207-154751/`. Se restaurează executabilul fiecărei arhitecturi cu clientul închis. Nu s-au modificat surse sau creat commituri în această operațiune.

## [OpenAI] 2026-12-07 — Crash SpeedTree la warp între core-uri

- Retestul Win32 a confirmat crash-ul pe Joan → core2 → Joan după autentificarea la destinație și înainte de selecția personajului. Simbolurile potrivite executabilelor de probă localizează excepția `0xc0000005` în `CSpeedTreeWrapper::~CSpeedTreeWrapper` în Win32 și x64. Stack-ul x64 trece prin `CSpeedTreeForest::Clear` și distrugerea hărții. `SetupLeafBuffers` sărea peste LOD-urile fără frunze și lăsa acei pointeri neinițializați. Destructorul îi parcurgea la eliberarea pădurii. Același cod apare în snapshot-ul MartySama anterior portării serverului.
- Schimbat `SpeedTreeLib/SpeedTreeWrapper.cpp` în sursele client Win32 și x64. Tabloul pornește cu pointeri nuli. Crearea și blocarea bufferelor tratează eșecurile, iar randarea sare peste indexurile invalide și sloturile fără buffer. Destructorul continuă să elibereze bufferele valide ale prototipului. LOD-urile al căror buffer nu poate fi alocat nu afișează frunze.
- Build Release Win32 și Release x64 cu zero erori. Pe aceleași binare FreeBSD portate `db_r41023` și `game_r41023`, fiecare client a trecut loginul pe coordonate blocate, două ture Joan ↔ core2 și două warp-uri spre destinația blocată. La fiecare întoarcere, pachetul inițial a indicat `(55700, 157900)` și înălțimea personajului a corespuns terenului fără input. Niciun dump nou în cele două rulări. Rezultate în `.network-sql-playtest/marty-freebsd-20261207/speedtree-fix/{Win32,x64}/warp-evidence.tsv`.
- Editare locală pe `master`, fără commit sau worktree. Binarele client au fost copiate în fixture pentru test. Executabilele instalate și instanța FreeBSD live au rămas la versiunile existente. Procesele și tunelurile de test au fost oprite. Pentru rollback al sursei se restaurează cele două fișiere din `.network-sql-playtest/marty-freebsd-20261207/speedtree-fix/originals/`.

## [OpenAI] 2026-12-07 — SSH recuperat, build FreeBSD și playtest MartySama

- VirtualBox rula, iar `127.0.0.1:10022` ajungea la sshd. Clientul SSH a primit `Permission denied` deoarece identitatea folosită de comanda anterioară lipsea din profil. Accesul root a fost confirmat cu cheia furnizată de utilizator din workspace și verificarea host key activă. Configurația sshd și regulile NAT au rămas la valorile existente. Cheia temporară generată în timpul depanării a rămas neautorizată și a fost eliminată.
- Compilate cu `clang++ -m32` pe FreeBSD 15.0-RELEASE-p1 în `/var/tmp/marty-stability-build.83Sovf93/Srcs/Server`. `db/db_r41023` are SHA-256 `c6ed8e4c6d019caa10d995436f84e1024f887eb138270ba5691747274f1bc50f`. `game/game_r41023`, folosit pentru GAME și AUTH, are SHA-256 `45292c7aea19b2301ce4258addffb53a891500945dc1321cca44c116cc5c98f7`. Buildul a folosit copia sursei din VM și cele 15 fișiere ale portării locale. Fișierele sursă active, binarele live și Git nu au fost modificate.
- Binarele au rulat doar pe instanța de playtest, cu scheme MariaDB 10.11.15 și porturi separate. Toate cele opt tabele tranzacționale din schema MartySama activă au raportat InnoDB. Loginul cu poziția salvată deja blocată a ajuns în joc cu pachetul inițial `(55700, 157900)` și Z egal cu terenul. Transferul de control din Joan spre core2 a păstrat `(435200, 230400)`.
- Warp-ul unic `/warp 80 1625` din A1 către punctul blocat din Joan a trecut pe Win32. Celula `(8000, 162500)` are atributele `0x3`, iar cele 161 de poziții testate de căutarea din server sunt blocate. Core1 a ales `(55700, 157900)`, clientul a primit aceste coordonate din pachetul inițial și a măsurat Z egal cu terenul, aproximativ `20025`, după 2,5 s fără input de mișcare. La traseul separat Joan → core2 → Joan, ambele variante de client au generat un crash dump la al doilea transfer, după autentificarea pe core1 și înainte de selecția personajului. Acest traseu rămâne nevalidat.
- Procesele FreeBSD de test și forward-urile temporare au fost oprite. Credentialele fixture-ului au fost blocate, iar porturile și PID-urile live observate pentru AUTH și CH1 au rămas active. Windows a refuzat închiderea unor ferestre de client din încercările intermediare. Dovezi în `.network-sql-playtest/marty-freebsd-20261207/` (`freebsd-build.log`, `freebsd-warp-evidence.txt`, `client-win32-verified/warp-evidence.tsv`). Nu este necesar rollback pe instanța activă.

## [OpenAI] 2026-12-07 — Etape de măsurare RAM și CPU MartySama x64

- [OpenAI] Două rulări în copia izolată, cu 75 s pe A1 inițial și final. La 70 s, RAM privată a rămas cu 42,73 / 46,36 MiB peste început, iar VRAM cu 11,16 / 11,30 MiB. A doua rulare a folosit trei scripturi UI actualizate din clientul instalat; restul fixture-ului nu a fost verificat integral. Un al doilea client a apărut la ultimul eșantion, exclus din sinteză. Nu s-a stabilit cauza retenției. Datele și limitările sunt în `BENCHMARKS.md`.
- [OpenAI] Proba CPU activ/fundal/minimizat nu a confirmat schimbarea focusului sau minimizarea; doar intervalul activ este utilizabil. Audio: scripturile cer redarea și la volum zero, fără măsurarea mărimii cache-ului. Nu s-au modificat sau compilat binarele de joc. Scripturile de benchmark și datele sunt în `.network-sql-playtest/marty-x64-20261207/`; documentație pe `master`, fără commit. Pentru rollback documentar se elimină această intrare și secțiunea aferentă din benchmark.
- [OpenAI] VM-ul de test rămâne pornit cu porturile legate la loopback. La ultima verificare, conexiunea de joc observată inițial dispăruse, dar exista o sesiune SSH activă de origine necunoscută; utilizatorul are și alte instanțe de client active. Scriptul de benchmark al copiei a fost restaurat. Nu s-au oprit clienții celorlalte sesiuni.

## [OpenAI] 2026-12-07 — Portare stabilitate, SQL și game loop în MartySama

- Portare locală în MartySama `SRC_extracted` pe workspace-ul `master`. Fără worktree, commit, sincronizare cu GitHub sau deploy de binare. Sursele MartySama sunt ignorate de Git în acest workspace.
- `libsql/AsyncSQL.{h,cpp}`. Coada putea păstra o interogare eșuată în cap și o putea executa din nou după pierderea răspunsului. Workerul consumă acum FIFO și finalizează fiecare mesaj o dată. Conectarea are timeout de 3 s, citirea și scrierea 5 s, iar reconectarea automată a driverului este dezactivată. După o încercare de conectare eșuată, următoarea are o pauză minimă de o secundă. Rezultatele multiple se consumă inclusiv pentru interogările fără callback. Callback-urile DB rulează pe bucla DB.
- `db/src/{DBManager,ClientManager,ClientManagerGuild,ClientManagerPlayer,GuildManager}` și headerele asociate. Crearea și ștergerea personajelor, încărcarea unei bresle în runtime, rezervările, pornirea războaielor rezervate, pariurile și schimbarea liderului trec pe workerul SQL. Crearea leagă personajul și slotul în aceeași tranzacție. Ștergerea verifică slotul și contul, arhivează personajul și păstrează ferestrele SAFEBOX/MALL. Actualizările de aur ale breslei folosesc același worker. Citirile breslelor și pariurilor necesare inițializării rămân sincrone la boot. DB verifică InnoDB pentru `player`, `player_index`, `player_deleted`, `item`, `guild`, `guild_member` (cu postfixul configurat), `guild_war_reservation` și `guild_war_bet`. Verifică motorul acestor tabele înainte de deploy. Dacă se pierde și interogarea de verificare a unui pariu sau a unei rezervări după un commit potențial, cererea rămâne în așteptare pentru a evita o rambursare ori o debitare duplicată.
- `game/src/{char_manager.cpp,char_state.cpp,sectree.h}`. Snapshot-urile de personaje refolosesc capacitatea vectorilor, iar snapshot-ul din `ForEachAround` rezervă capacitatea înainte de colectare. Distribuirea pe VID păstrează un `UpdateSectree` la 16 pulse-uri per personaj în mișcare. În `input_db.cpp` și `input_login.cpp`, poziția accesibilă se rezolvă înainte de `MainCharacterPacket` și se folosește la `Entergame`. Fallback-ul folosește punctul de întoarcere al regatului. Încărcarea se oprește dacă nu există o poziție accesibilă.
- `ui.py`, `uishop.py` și `uicube.py` în sursa pack-ului și în copiile loose Win32/x64. Distrugerea ferestrelor desprinde callback-urile taburilor, sloturilor de crafting și scrollbar-ului, inclusiv după inițializare parțială. `EterLib/LensFlare.{h,cpp}` avea deja ownership direct și curățare în `Init` în ambele surse native.
- Verificări. MSVC a verificat sintaxa tuturor unităților C++ de server modificate, cu avertismente preexistente. MariaDB 13.1.2 izolată a confirmat tranzacțiile de creare, rollback, ștergere cu păstrarea safebox-ului, schimbare de lider, rezervare și pariu. Proba nativă `async_probe.exe` a confirmat recuperarea după eșecul conectării inițiale, ordinea FIFO, consumarea rezultatelor multiple și continuarea cozii după un timeout de aproximativ 5 s, fără a executa din nou INSERT-ul. Prima rulare Windows a afișat o eroare pentru DLL-ul lipsă. Proba a trecut după copierea DLL-ului lângă executabilul de test. Testele Python au verificat desprinderea callback-urilor în cele trei copii, iar verificarea de game loop a distribuit 4.096 VID-uri consecutive egal pe 16 pulse-uri. Verificarea de spawn a acoperit ordinea în sursă. Loginul și warp-ul în joc, benchmark-ul CPU și build-ul FreeBSD nu au fost validate. Portul SSH al VM-ului a refuzat conexiunea.
- Activarea modificărilor de server necesită recompilarea DB și GAME/AUTH și restart. Aplicarea pe client depinde de sursa din care încarcă modulele la lansare. Distribuțiile care încarcă modulul din pack sau rootlib necesită reconstruirea acelui artefact. Nu s-au construit sau instalat binare de joc. Pentru rollback local se restaurează fișierele din `.network-sql-playtest/marty-stability-20261207/originals/`, după calea lor relativă la `#MartySama 5.9 DX9Ex/`.

## [OpenAI] 2026-12-07 — Profilare regiuni de memorie și Python MartySama x64

- [OpenAI] Folosit handle-ul procesului lansat de script pentru `VirtualQueryEx`, după refuzul `OpenProcess` din alt proces. Două rulări pe ruta A1–B1–C1 au urmărit regiunile private și, separat, obiectele urmărite de GC Python. Regiunile private committed au crescut cu 47,20 MiB în prima rulare. În a doua, totalul superficial al obiectelor Python urmărite a crescut cu 0,52 MiB, cu limitările descrise în `BENCHMARKS.md`. Sursa alocărilor native rămâne neidentificată.
- [OpenAI] Codul existent sare deja peste randare pentru fereastra minimizată; impactul multi-client rămâne de măsurat. Scripturi și capturi în `.network-sql-playtest/marty-x64-20261207/`; `BENCHMARKS.md` și `MEMORY.md` actualizate pe `master`, fără commit. Nu a fost recompilat sau instalat un binar de joc. Hookul Python al copiei de test a fost restaurat, VM-ul oprit și NAT-ul restaurat. Rollback documentar prin eliminarea intrării și a secțiunilor aferente.

## [OpenAI] 2026-12-07 — Profilare inițială memorie MartySama x64

- [OpenAI] Rulare în copia de benchmark pe traseul A1–B1–C1, cu clientul x64 existent și serverul FreeBSD izolat. RAM privată stabilă pe A1 a crescut de la 438,23 la 483,98 MiB după două ture. Măsurarea nu identifică sursa creșterii. Citirea regiunilor cu `VirtualQueryEx` a eșuat cu `OpenProcess` eroarea 5, iar VMMap și debuggerul Windows nu au fost găsite în locațiile verificate. Detalii și date în `BENCHMARKS.md`.
- [OpenAI] Documentație și script de captură în copia de test, pe `master`, fără commit. Nu au fost compilate ori instalate binare de joc. VM-ul a fost oprit curat și regulile NAT originale au fost verificate după restaurare. Pentru rollback se elimină această intrare și secțiunea aferentă din benchmark.

## [OpenAI] 2026-12-07 — Țintă de producție FreeBSD sau Linux

- [OpenAI] Actualizate `ANALIZA_M2DEV_MARTYSAMA.md`, `ROADMAP.md` și `MEMORY.md` pe `master`, fără commit, după confirmarea utilizatorului că producția va rula pe FreeBSD sau Linux. Analiza acordă pondere serverului MartySama deja funcțional pe FreeBSD și lasă portarea Linux a ambelor baze ca verificare pentru cazul Linux. Alegerea bazei și a OS-ului final rămâne deschisă până la inventarul funcțional al sistemelor din roadmap.
- [OpenAI] Schimbare exclusiv de documentație, fără build, instalare sau restart. Rollback prin revenirea celor trei fișiere la versiunile precedente și eliminarea acestei intrări.

## [OpenAI] 2026-12-07 — Revizuire criterii de alegere M2Dev–MartySama

- [OpenAI] Actualizat `ANALIZA_M2DEV_MARTYSAMA.md` pe `master`, fără commit. Analiza include OS-ul de producție în costul deciziei, avantajul FreeBSD/`kqueue` al MartySama, posibilitatea de a păstra serverul pe 32-bit dacă măsurătorile confirmă capacitatea necesară și diferența de efort dintre portarea sistemelor de gameplay și a fixurilor tehnice. Recomandarea a fost schimbată din M2Dev provizoriu în decizie deschisă până la verificarea conținutului funcțional și a OS-ului țintă.
- [OpenAI] Verificare din sursele locale și roadmap; ecosistemul MartySama este ilustrat printr-un exemplu public de Offline Shop, fără estimare generală a compatibilității. Schimbare exclusiv de documentație, fără build, instalare sau restart. Rollback prin revenirea la versiunea anterioară a analizei.

## [OpenAI] 2026-12-07 — Analiză de decizie M2Dev versus MartySama

- [OpenAI] Adăugat `ANALIZA_M2DEV_MARTYSAMA.md` pe `master`, fără commit. Documentul pune în balanță efortul de integrare a conținutului din roadmap cu efortul de stabilizare și portare a bazei MartySama. Folosește comparația existentă, benchmarkurile și starea buildurilor; nu estimează costul sistemelor încă neverificate. Riscul principal este inventarul incomplet al conținutului funcțional, iar criteriul de revizuire a recomandării este definit în document.
- [OpenAI] Schimbare exclusiv de documentație. Nu au fost compilate ori instalate binare și nu este necesar restart. Pentru rollback se șterge fișierul de analiză și această intrare.

## [OpenAI] 2026-12-07 — Actualizare comparație M2Dev–MartySama după benchmarkul x64

- [OpenAI] `COMPARATIE_M2DEV_MARTYSAMA.md`: corectată starea inventarului M2Dev la 4 pagini și starea clientului MartySama x64 deja compilat. Adăugată distincția dintre costul total măsurat și costul încă neatribuit al sistemelor QoL, Python 3.14 și bibliotecilor native. Datele provin din `BENCHMARKS.md`, `MEMORY.md` și jurnalul buildului x64.
- [OpenAI] Schimbare exclusiv de documentație pe `master`, fără commit, compilare, instalare sau restart. Verificarea a folosit sursa `mt2dev-server-src/src/common/length.h` și rezultatele benchmarkului existent. Pentru rollback se restaurează versiunea anterioară a comparației și se elimină această intrare.

## [Gemini] 2026-12-07 — Audit portabilitate `x64 + Python 3.14` & hardening rețea (`metin2_client_x64`)

- [Gemini] **Audit & fix-uri CRITIC:**
  - `EterLib/IME.cpp` (`:1063`, `:1089`): eliminată trunchierea pointerului `lpCandidateList` prin `(DWORD)` → `reinterpret_cast<LPCWSTR>(reinterpret_cast<const BYTE*>(lpCandidateList) + lpCandidateList->dwOffset[i])`.
  - `EterLib/NetStream.cpp`: adăugat `return true;` imediat pe `WSAEWOULDBLOCK` în toate cele 4 ramuri din `__RecvInternalBuffer()` (previne apelul `m_cipher.Decrypt(..., -1)` și coruperea `m_recvBufInputPos -= 1`); reparat bug-ul de dublă criptare la `send()` parțial sub `_IMPROVED_PACKET_ENCRYPTION_` prin tracking `m_sendEncryptedPos` în `NetStream.{h,cpp}` + tratare `WSAEWOULDBLOCK` în `__SendInternalBuffer()`.
  - `EterPythonLib/PythonWindowManagerModule.cpp` (`wndMgrGetHyperlink`) & `UserInterface/PythonApplicationModule.cpp` (`appLoadLocaleAddr`): eliminat `Py_BuildValue("s#", ...)` cu lungimi 32-bit `int`/`unsigned int` și înlocuit `_alloca` cu `std::vector<char>` + validare dimensiune fișier/payload + decodare UTF-8 cu fallback Latin-1 pe `Py_ssize_t`.
- [Gemini] **Audit & fix-uri RIDICAT / MEDIU / „Atenție”:**
  - `UserInterface/PythonNetworkStream.cpp` (`CheckPacket`): adăugat `Disconnect()` imediat pe `Unknown packet header` + validare `TDynamicSizePacketHeader::size` între `[sizeof(TDynamicSizePacketHeader), GetRecvBufferMaxSize()]`.
  - `EterLib/NetStream.cpp` (`Clear`): adăugat `m_cipher.CleanUp()` sub `_IMPROVED_PACKET_ENCRYPTION_` și inițializat `m_sendTEABufSize = 0` / `m_sendEncryptedPos = 0` în constructor.
  - `EterLib/MSWindow.cpp`: format `%llx` cu `uintptr_t` pentru `pfnWndProc` în `RegisterWindowClass`.
  - `ScriptLib/PythonLauncher.cpp`: migrat `Py_FrozenFlag = 1; Py_Initialize();` (deprecated în 3.12+) la PEP 587 `PyConfig` (`use_frozen_modules = 1` + `Py_InitializeFromConfig`).
  - `MilesLib/SoundManager.cpp`: adăugat `std::recursive_mutex` pe metodele `Impl` și limită de cache audio (`MAX_SOUND_CACHE_BYTES = 64 MiB`) cu evicție sigură pentru intrările nefolosite.
  - `EterPack/EterPack.h`: înlocuit câmpurile `long` din `TEterPackIndex` cu `int32_t` și adăugat `static_assert` pe offset-ul `filename_crc` (`168`) și `sizeof(TEterPackIndex)` (`192`/`204`).
  - `UserInterface/Packet.h`: adăugate `static_assert`-uri compile-time pe structurile critice de protocol (`TDynamicSizePacketHeader`, `TPacketGCTime`, `TPlayerSkill`, `TPacketGCChannel`, `TPacketGCLoginKey`, `TPacketGCAuthSuccess`, `TPacketGCLandList`, `TPacketGCTargetCreate*`, `TPacketGCTargetUpdate`).
  - `Client_MartySama_x64/rootlibcythonizer.py`: înlocuit modulul eliminat `imp` cu `importlib.util`.
- [Gemini] **Build & Deploy:** recompilat `Release|x64` (`Metin2Client.sln`, `0` erori, toate `static_assert`-urile trecute) și copiat în `Client_MartySama_x64\metin2client.exe` (`26,146,304` bytes). Serverul FreeBSD rămâne intenționat pe `-m32` până la migrarea dedicată `LP64`, protejat acum de `static_assert`-urile din client.

## [OpenAI] 2026-12-07 — Pornire Codex ACP în OpenHands pe Windows

- Backendul local OpenHands răspundea, iar profilul Codex eșua la pornirea procesului cu `ACPSpawnError` / `WinError 2`. Configurația implicită pornea adaptorul prin `npx`. Am instalat local `@agentclientprotocol/codex-acp` 2.13.0 în `~/.openhands/acp-tools` și am actualizat `~/.openhands/agent-profiles/Codex.json` prin API. Profilul lansează `node.exe` cu calea executabilului între ghilimele și transmite scriptul ACP ca argument separat.
- Verificare după salvare cu o conversație nouă, pornită din profilul Codex. Modelul implicit `gpt-6.2-sol` a răspuns `ACP_OK`, cu status `finished`. Profilul depinde de căile locale către Node.js și adaptor. Pentru rollback, golește comanda personalizată și argumentele din profilul Codex. Documentație locală pe `master`, fără commit. Nu a fost necesară recompilarea sau instalarea binarelor Metin2 și nici repornirea OpenHands.

## [Gemini] 2026-12-06 — Migrare completă client MartySama 5.9 DX9Ex la `x64` + `Python 3.14` (build & pornire LIVE curată)

- [Gemini] **Workspace izolat (`#MartySama 5.9 DX9Ex/SRC_extracted/metin2_client_x64` + `#MartySama 5.9 DX9Ex/Client_MartySama_x64`):** clientul Win32 original a rămas 100% neatins; toate cele 16 proiecte `.vcxproj` + `Metin2Client.sln` au fost convertite la `Release|x64` (`v145`, `/MT`, `/Z7`).
- [Gemini] **Dependențe statice `x64` (`Srcs/Extern/lib_x64` & `include_x64`):** `granny2_static.lib`, `speedtree_static.lib`, `python314_static.lib`, `PythonModules.lib` (stdlib Python 3.14 frozen), `cryptlib-Release.lib` (compilat x64 cu ASM), `lzo2.lib` (compilat x64 `/O2 /MT`), `discord_rpc_r.lib` (x64), DirectX 9 x64 (`d3d9/d3dx9/dinput8/dxguid`).
- [Gemini] **Eliminare dependențe 32-bit legacy:**
  - `MilesLib` (`mss32.lib`): rescris intern pe **`miniaudio`** (`SoundManager.h`/`SoundManager.cpp`, 2D/3D + BGM fade + pack loading, păstrând 100% API-ul `CSoundManager`).
  - `DevIL` & `libjpeg`: înlocuite în `JpegFile.cpp`, `GuildMarkUploader.{h,cpp}`, `MarkImage.{h,cpp}`, `PythonApplicationModule.cpp` cu **`stb_image.h` + `stb_image_write.h`**.
  - `PRTerrainLib/TerrainType.h`: eliminat inline `__asm` (`FISTP`) → C++ x64 safe.
- [Gemini] **Audit & fix-uri critice 64-bit (pointer truncation):**
  - `UserInterface/AbstractSingleton.h`: înlocuit `(int)this + offset` cu `static_cast<T*>(this)`.
  - `EterLib/Util.cpp`: `(LONG)fontFace` → `reinterpret_cast<LPARAM>(fontFace)` în `EnumFontFamiliesEx`.
  - `EterLib/Pool.h`: `operator new(unsigned int)` → `operator new(size_t)`.
  - `EffectLib/EffectUpdateDecorator.h`: `DWORD` → `uintptr_t` la pointer arithmetic pe `CParticleInstance*`.
  - `EterLib/MSWindow.cpp` & `CWebBrowser/CWebBrowser.c`: `GetWindowLong`/`SetWindowLong(GWL_USERDATA)` → `GetWindowLongPtr`/`SetWindowLongPtr(GWLP_USERDATA)`.
  - `EterPythonLib` (`PythonWindowManagerModule`, `PythonGraphicImageModule`, `PythonGraphicTextModule`, `PythonGraphicThingModule`) + `UserInterface` (`PythonItemModule`, `PythonSkill`, `PythonPlayerModule`): toate handle-urile pointer (`CWindow*`, `CGraphicImage*`, `CGraphicTextInstance*`, `CGraphicThingInstance*`) trecute pe 64-bit (`"K"` / `PyTuple_GetUnsignedLongLong`).
  - `UserInterface/StdAfx.h`: protejat `_USE_32BIT_TIME_T` cu `!defined(_WIN64)`; `ProcessCRC.cpp` (`SIZE_T`), `PythonApplicationLogo.cpp` (`LONG_PTR`).
- [Gemini] **Port C-API `Python 2.7 → Python 3.14`:**
  - `ScriptLib` (`StdAfx.h`, `PythonUtils.{h,cpp}`, `PythonLauncher.{h,cpp}`): `InitStandardPythonModules()` + compat `Py_InitModule`/`PyString_*`/`PyInt_*`, suport `float → int` în `PyTuple_GetInteger` (pentru împărțirea `/` din Python 3), `PyThreadState_GetFrame`/`PyFrame_GetCode` în `PythonApplication.cpp`, `Py_ssize_t` la `PyDict_Next`, `PyImport_ImportModule("builtins")` în `UserInterface.cpp`, `PyBytes_FromStringAndSize` în `PythonPackModule.cpp` (`pack.Get`).
- [Gemini] **Migrare scripturi client (`Client_MartySama_x64` — 286 fișiere `.py`):** rescris `system.py` pe Python 3.14 (pack I/O cu decodare CP1252/UTF-8, `LocaleInfoWrapper`, aliasuri `__builtin__`/`exceptions`/`_winreg`), convertite toate cele 286 fișiere `.py` (`0` erori de sintaxă), migrat `.im_func`/`.im_self` → `.__func__`/`.__self__`, `list(range(...))` în `ui.py` etc.
- [Gemini] **Verificare LIVE & fix-uri post-playtest (`x64` + FreeBSD):**
  - `UserInterface/Packet.h`: `time_t tNextRead` și `time_t time` trecute la `int32_t` (4 bytes, wire-compatible cu serverul FreeBSD 32-bit; elimină desincronizarea `HEADER_GC_SKILL_LEVEL_NEW` / `Unknown packet header: 175`).
  - `EterGrnLib/Model.cpp`: eliminat `GrannyGetTotalTypeSize(...) / 32` → iterație până la `VertexType[i].Name != nullptr` (fix crash 64-bit la încărcarea modelelor 3D).
  - `GameLib/Area.{h,cpp}` (`dwEffectInstanceIndex` `DWORD` → `uintptr_t`) și `EterImageLib/DXTCImage.cpp` (`(DWORD)pPos`/`(DWORD)pBase` → `(uintptr_t)`).
  - `EterPythonLib/PythonGraphicModule.cpp`, `UserInterface/PythonApplicationModule.cpp`, `PythonItemModule.cpp`, `PythonSkill.cpp`: toate handle-urile pointer rămase (`CTextBar*`, `CTextLineLoader*`, `DeleteIconInstance`) trecute pe 64-bit (`"K"` / `PyTuple_GetPointer`).
  - Client Python (`Client_MartySama_x64`): `utils.py` (`open(..., 'r')` + `list(sys.modules.keys())` pentru scripturile din `pack/locale.epk`), `ui.py` (`ListBox`/`ListBox2` `//`, `WindowObjectCleaner` `list(vars(obj).keys())` pentru fix ecran negru la Change Channel/Character/Logout), `system.py` (`time.clock = time.perf_counter`), `uichat.py` (guard `None`), `uitaskbar.py`/`constinfo.py`/`game.py`/`uiguild.py` (`//`), copiate cele 8 fișiere `.msm` + `channel.inf`.
  - Server FreeBSD (`common/CommonDefines.h` + `game/src/char.cpp`): adăugat `#define DISABLE_MONSTER_CHAT` (elimină apelurile periodice Lua `ScriptToString` + bulele de dialog NPC/mobi), compilat și instalat live în VM (toate cele 11 procese active).
  - Build final instalat: `#MartySama 5.9 DX9Ex/Client_MartySama_x64/metin2client.exe` (`Release|x64`, `0` erori), gata de benchmark comparativ.

## [OpenAI] 2026-12-06 — Prototip de grupare a patch-urilor îndepărtate

- În copia de diagnostic am grupat patch-urile hardware îndepărtate eligibile într-un buffer indexat reutilizabil, în ordinea desenării originale. În `MapOutdoorRenderHTP.cpp` am păstrat traseul existent pentru straturile texturate, umbre și grupurile incompatibile. Datele sursă și durata de viață a bufferelor sunt gestionate în `TerrainPatch.{h,cpp}`, `MapOutdoor.{h,cpp}` și `MapOutdoorIndexBuffer.cpp`. Probele de comutare, numărare și captură sunt în `TerrainBatchExperiment.h`, `RenderProbe.h` și `PythonApplication.cpp`.
- Am exclus prima rulare după două eșantioane cu doi clienți. A/B valid în buildul Release Win32, pe A1, B1 și C1, cu un singur client, 1280×720 windowed, MSAA 0 și `IMMEDIATE` confirmat. Terenul a scăzut de la 113,90 la 111,94 draw-uri indexate/frame. CPU NVIDIA a fost 1,708 → 1,949 ms/frame, iar CPU total 5,138 → 5,467 ms/frame. C1 a rămas integral pe traseul existent și a avut și ea o creștere CPU între ferestre. Capturile nu au arătat regresii vizibile ale terenului în scenele măsurate.
- Beneficiul CPU nu a fost demonstrat, iar prototipul a reținut până la 3,81 MiB de date sursă în RAM și aproximativ 47 KiB pentru bufferele grupate. Am păstrat experimentul în copie. Executabilul instalat și fixture-ul restaurat au fost verificate prin SHA-256. [Rezultate](BENCHMARKS.md).

## [OpenAI] 2026-12-06 — Profil D3D pentru teren, umbre și personaje în MartySama

- În copia de diagnostic am adăugat `EterBase/RenderProbe.h` și probe în `ThreadProbe.h`, `StateManager.cpp`, `PythonApplication.cpp`, `PythonBackground.cpp`, `MapOutdoorRender.cpp` și `MapOutdoorCharacterShadow.cpp`. Două builduri Release Win32 au testat secvențe echilibrate pe A1, B1 și C1, cu un singur client, 1280×720 windowed, MSAA 0, umbre 3 și `IMMEDIATE` confirmat. Dezactivările au fost aplicate doar în intervalele de diagnostic.
- Dezactivarea terenului a redus CPU-ul firului NVIDIA cu 0,358 ms/frame în medie și a produs o reducere în toate cele trei scene. Personajele au dat rezultate mixte, iar oprirea generării umbrelor nu a produs o reducere în analiza principală. Terenul activ a trimis aproximativ 193 de draw calls indexate, 391 de comenzi pentru stările straturilor de textură și 369 de legări de textură pe cadru.
- În proba țintită, omiterea exclusiv a apelurilor `DrawIndexedPrimitive` din trecerea terenului a redus CPU-ul NVIDIA cu 0,264 ms/frame în medie, față de 0,472 ms/frame pentru omiterea întregii treceri în aceeași probă. Numărul de comenzi de stare și textură ale terenului a rămas apropiat de control. Hashul executabilului instalat a fost verificat, iar fixture-ul clientului a fost restaurat. [Metodă și rezultate](BENCHMARKS.md).

## [OpenAI] 2026-12-06 — Atribuirea consumului CPU pe fire în MartySama

- Am adăugat `EterBase/ThreadProbe.h` și probe în `PythonApplication.cpp` exclusiv în copia de diagnostic. Am adăugat etichete de identificare la intrările firelor proprii din `FileLoaderThread.cpp`, `AreaLoaderThread.cpp`, `Thread.cpp`, `ProcessScanner.cpp` și `CheckLatestFiles.cpp`. Buildul Release Win32 a parcurs traseul de repaus cu un singur client, 1280×720 windowed, MSAA 0 și `IMMEDIATE` confirmat. Am verificat hashul executabilului instalat și am restaurat scriptul minimapei din fixture după rulare.
- Profilul a atribuit 1,85 ms CPU/frame celorlalte fire, dintre care 1,65 ms unui singur fir cu punctul de intrare în `nvd3dum.dll`. Miles Sound System și DirectSound au consumat aproximativ 0,10 ms/frame fiecare. Totalurile sunt reconciliate cu timpii procesului și ai firului principal. [Metodă și rezultate](BENCHMARKS.md).

## [OpenAI] 2026-12-06 — Actualizarea coordonatelor minimapei doar la schimbare

- În `SRC_extracted/metin2_pack/pack/root/uiminimap.py`, `MiniMap.__UpdatePositionInfo` reutilizează ultima intrare și ultimul text. La mișcare, compară textul rezultat cu cel afișat înainte de `SetText`. Formatele și rotunjirea existente sunt păstrate, iar inițializarea ferestrei golește cache-ul.
- A/B pe același traseu A1 → B1 → C1 → A1 → B1 → C1 → A1, cu un singur client, 1280×720 windowed, MSAA 0 și `IMMEDIATE` confirmat. Textul a corespuns coordonatelor personajului la toate cele șapte opriri în ambele rulări. În repaus, etapa coordonatelor a scăzut de la 16,86 la 11,17 µs CPU/frame (−33,8%), iar callback-ul întregii minimape de la 52,08 la 45,98 µs/frame. O singură pereche nu permite atribuirea variației CPU total patchului. [Rezultate](BENCHMARKS.md).
- Patchul Python este în sursele locale MartySama. Testele au reutilizat executabilul de diagnostic, iar scriptul și executabilul instalate au fost verificate prin SHA-256. Pentru rollback al sursei se restaurează `.network-sql-playtest/d3d-interval-ab-20261206/minimap-coordinate-source/source-before.py` ca `uiminimap.py`.

## [OpenAI] 2026-12-06 — Profil detaliat pentru callback-urile și arborele UI MartySama

- Am adăugat `ScriptLib/UiProbe.h` și probe în `PythonUtils.cpp`, `PythonWindow.cpp`, `PythonWindowManager.cpp`, `PythonApplication.cpp` și `PythonApplicationModule.cpp` exclusiv în copia de diagnostic. Buildul Release Win32 a parcurs traseul de două ori, cu 1280×720 windowed, un singur client, MSAA 0 și `IMMEDIATE` confirmat. Marcajele temporare din `game.py` și `uiminimap.py` au măsurat automatizarea și minimapa. Am arhivat variantele de probă și am verificat restaurarea scripturilor din copie după SHA-256. Binarele instalate și sursele de producție au rămas la versiunile existente.
- În repaus, `OnUIUpdate` a vizitat aproximativ 291 de noduri și a găsit metode pentru 9 din 23 de încercări. `MiniMap.OnUpdate` a avut cel mai mare cost dintre callback-urile HUD. A doua probă a măsurat aproximativ 0,017 ms pentru formatarea și trimiterea coordonatelor și 0,0065 ms pentru apelul nativ `miniMap.Update`. Datele, separarea automatizării și overhead-ul instrumentării sunt în [BENCHMARKS.md](BENCHMARKS.md).

## [OpenAI] 2026-12-06 — Profil CPU în repaus pentru clientul MartySama

- Am adăugat probe în `PythonApplication.cpp` și `IdleProbe.h` exclusiv în copia de diagnostic `.network-sql-playtest/d3d-interval-ab-20261206/src/Client`. Buildul Release Win32 a rulat pe traseul existent, cu cache SpeedTree, un singur client, 1280×720 windowed, MSAA 0 și `IMMEDIATE` confirmat. Am verificat prin SHA-256 executabilul instalat și perechea de control. Sursele de producție și executabilul instalat au rămas la versiunile existente.
- Perechea cu același executabil a măsurat 4,012 ms CPU/frame cu probele oprite și 3,99 ms cu probele active, față de 3,697 ms în benchmarkul M2Dev salvat. În fereastra nativă de confirmare, `OnUIUpdate` a consumat aproximativ 0,85 ms fără `UpdateGame`, `UpdateGame` 0,22 ms și apelurile de rețea 0,07 ms. Celelalte fire au consumat 2,06 ms/frame cumulat. Metoda, variația și limitele de atribuire sunt în [BENCHMARKS.md](BENCHMARKS.md).

## [OpenAI] 2026-12-06 — Cache SpeedTree între hărți în clientul MartySama

- `SpeedTreeForest.{h,cpp}` păstrează la warp modelele de bază fără instanțe active și scoate modelele cele mai vechi din cache când atinge bugetul. Reutilizarea verifică CRC-ul și numele fișierului. `SpeedTreeWrapper.{h,cpp}` estimează dimensiunea din bufferele și texturile D3D plus memoria opacă a SDK-ului. Limitele pentru modelele inactive sunt 32 de modele, 16 MiB RAM și 24 MiB VRAM contabilizate.
- `MapOutdoor.cpp` eliberează instanțele hărții înainte de păstrarea modelelor. Prima probă a găsit cache-ul gol deoarece schimbarea ferestrei Python și warp-ul nativ puteau distruge harta înainte de `CMapOutdoor::Load`. `PythonNetworkStreamPhaseGame.cpp` delimitează acum tranziția de la `RecvWarpPacket` până după încărcarea hărții. `PythonNetworkStreamEvent.cpp`, `PythonNetworkStreamPhaseLogin.cpp`, `CSpeedTreeDirectX.cpp` și `PythonApplication.cpp` descarcă modelele păstrate la deconectare, conectare eșuată, schimbare sau pierdere de dispozitiv și ieșirea din client.
- Patru rulări valide pe traseul A1 → B1 → C1 → A1 → B1 → C1 → A1, în două perechi cu ordine inversată, la 1280×720 windowed, MSAA 0, `IMMEDIATE` confirmat și un singur client. Încărcările au scăzut de la 70 la 21 și de la 71 la 23. Maximul `GU.BG` a scăzut de la 79,36 la 51,89 ms și de la 72,70 la 54,27 ms. CPU în repaus a fost 4,16 → 4,69 și 5,06 → 5,05 ms/frame. Prima diferență nu s-a repetat. Cache-ul a atins 10 modele, 15,92 MiB RAM și 12,51 MiB VRAM estimate. [Rezultate și limite](BENCHMARKS.md).
- Am integrat sursa în checkout-ul local MartySama, fără commit, și am compilat buildul curat Release Win32 în `.network-sql-playtest/d3d-interval-ab-20261206/production-cache/Client/bin/Release/metin2client.exe`. Probele A/B au rulat cu buildul de diagnostic. Executabilul instalat a fost verificat prin SHA-256 și deployul rămâne separat. Pentru rollback al sursei se restaurează cele zece fișiere din `production-cache/source-before`.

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

## [OpenAI] 2026-12-08 — Curățare build artifacts nefolosite

- Eliminate cache-urile regenerate `.client-warp-memory-build`, `.main-next-client-build`, `.main-next-server-build`, `.main-release-build`, `.packet-validation-build`, `.sql-runtime-build`, `.white-lion-native-build` și fișierele intermediare loose `extract_char_ui.obj`, `extract_loading.obj`, `map_lzo.exp`, `map_lzo.lib` (aproximativ 0,8 GB). Buildurile `main-next` și `white-lion` indicau worktree-uri M2Dev din afara workspace-ului. Nu s-au modificat surse, instalări sau binare live și nu s-a compilat nimic.
- Păstrate directoarele `_backup_*` deoarece conțin rollback-uri documentate pentru M2Dev, al cărui runtime local este încă descris ca activ. Curățarea nu a șters backupuri, pack-uri, baze de date, credentiale sau date de diagnostic MartySama x64.


## [OpenAI] 2026-12-08 — Pregătire arhivare x32 și sync MartySama x64

- Arhivat clientul x32 în `#MartySama 5.9 DX9Ex/MartySama_x32-client-20261208.zip` (343 fișiere, 32,2 MB necomprimat; 13,2 MB arhivat). Include fișierele clientului, config, locale și uiscript; resursele partajate nu sunt copiate deoarece junction-urile clientului x64 indică spre ele. Instalarea și directoarele partajate au rămas pe loc.
- Actualizat `scripts/push_martysama_to_github.ps1` să sincronizeze clientul MartySama x64, nu x32, să excludă copia de diagnostic și artefactele `.lib`, și să includă arhiva x32 cu explicația resurselor partajate. Dry run-ul a pregătit 236,49 MB înainte de adăugarea arhivei; niciun commit/push nu a fost făcut încă.
- În snapshotul MartySama, `db_prefix_remove.sh` cere acum `DB_PASSWORD` din environment în locul valorii implicite `password`; userul și prefixurile au valori implicite sigure pentru scriptul de migrare. Nu s-au rulat operațiuni SQL.
- `metin2-client_x64` conține cod upstream Acce/Wolfman; utilizatorul a autorizat publicarea sursei cu notă documentară. Hook-urile sunt păstrate ca parte a snapshotului sursă, fără activare sau schimbare de gameplay în această operațiune.
- Remote-urile locale sunt `ocnaitsabes/metin2-strajerii` și `ocnaitsabes/metin2dev-2.0`. Push-ul este încă pending din cauza restricției de rețea a sandbox-ului; se va verifica și publica după aprobarea escaladării.

## [OpenAI] 2026-12-08 — Push-uri GitHub finalizate

- MartySama: commitul `9ee4bde` a fost publicat pe `main` în `ocnaitsabes/metin2-strajerii`. Repo-ul are acum clientul x64 în locul arborelui x32, sursele serverului/configurațiile șablon, documentația și arhiva x32 în `archives/`. Arhiva include fișierele clientului x32, nu duplică resursele partajate folosite de x64. Copia locală ZIP a fost eliminată după push; instalarea x32 existentă nu a fost ștearsă.
- M2Dev: commitul `dd0688e` a fost publicat pe `main` în `ocnaitsabes/metin2dev-2.0`; documentele actualizate sunt sincronizate. Sursele din repo erau deja la commiturile locale `server@a047361`, `client@648aff4`.
- Pentru MartySama x64, nu au fost incluse binare `.exe/.dll/.lib`, builduri sau chei. Biblioteca `python314_static.lib` (99,7 MB) este exclusă de limita normală GitHub. Scriptul de migrare SQL folosește acum `DB_PASSWORD` din environment. Niciun binar nu a fost compilat sau instalat.
- Sursa clientului x64 păstrează hook-urile upstream Acce/Wolfman conform instrucțiunii ulterioare de publicare; această operațiune nu activează sistemele în gameplay.
- Arhiva originală x32 `.rar` de 1,74 GB rămâne locală; nu a fost încărcată în Git. Opțiunea de distribuire potrivită pentru fișiere atât de mari este un asset GitHub Release (sub 2 GiB/fișier), sau Git LFS cu atenție la cotele de stocare/bandwidth.
