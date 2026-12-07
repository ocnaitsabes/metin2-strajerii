# Metin2 Server — AGENTS.md

## 1. Project overview

Dezvoltăm un server privat Metin2 modern, stabil, optimizat, securizat și ușor de administrat, pornind de la M2Dev. Obiectivul este îmbunătățirea source code-ului, infrastructurii, gameplay-ului și instrumentelor administrative, nu doar configurarea unui serverfiles existent.

Priorități: stabilitate, CPU/RAM, memory leaks, SQL, securitate, scalabilitate, mentenabilitate și experiența jucătorilor. Stabilizăm baza tehnică înainte de a adăuga sisteme complexe.

## 2. Current environment

- OS: Windows; terminal: PowerShell.
- Serverfiles: M2Dev / M2Dev Advanced Files.
- Server și client source: C++; client scripting și management scripts: Python.
- Database: MariaDB (versiunea 13.1.2 menționată anterior; de verificat), administrată prin Navicat.
- Hosting: calculatorul personal, IP public disponibil; migrare pe VPS/server dedicat după stabilizare.
- FreeBSD în VirtualBox, SSH și WinSCP au fost discutate/configurate anterior; dezvoltarea curentă este pe Windows.

## 3. Project structure

Project root: `C:\Users\djseb\Desktop\ServerMT2\`

Server root: `C:\Users\djseb\Desktop\ServerMT2\m2dev-server\`

Fișiere și directoare cunoscute:

- `channels/auth/`
- `channels/auth/syslog.log`
- `channels/channel1/core1/`
- `channels/channel1/core1/syslog.log`
- `channels/db/`
- `channels/db/conf/db.txt`
- `sql/`
- `start.py`
- `pids.json`

Client build output: `build/bin/Release/Metin2_Release.exe`. Executabilul compilat trebuie copiat în directorul principal al clientului. PackMaker: `assets/PackMaker.exe` (verifică structura reală).

Nu presupune că M2Dev folosește structura clasică Metin2. Identifică locațiile reale ale surselor și configurațiilor înainte de modificări.

## 4. Database

- Host: `127.0.0.1`; MariaDB port: `3306`.
- Metin2 DB process port: `9000`.
- SQL user: `mt2`.
- Databases: `account`, `player`, `common`, `log`, `hotbackup`.
- MariaDB executable: `C:\Program Files\MariaDB 13.1\bin\mariadb.exe`.
- Nu include parole sau alte secrete în documentație ori repository. Schimbă credentialele implicite înainte de accesul public.

## 5. Architecture and ports

| Service | Port | Status / purpose |
|---|---:|---|
| MariaDB | 3306 | SQL, intern |
| DB | 9000 | Metin2 DB, intern |
| AUTH | 11000 | Authentication |
| CH1 Core1 | 11011 | Game |
| CH1 Core2 | 11012 | Game |
| CH1 Core3 | 11013 | Game |
| CH2 | 11021 | Configurat în client |
| CH3 | 11031 | Configurat în client |
| CH4 | 11041 | Configurat în client |

Porturile 9000, 11000, 11011, 11012, 11013 au fost observate LISTENING. CH2–CH4 nu au fost confirmate funcționale.

Client config: `SERVER_IP = "localhost"`, `SERVER_IP_TEST = "127.0.0.1"`, `PORT_AUTH = 11000`, `PORT_MARK = 11011`.

Pentru acces extern: verifică IP-urile anunțate de server, port forwarding, Windows Firewall, porturile publice ale tuturor core-urilor accesibile clientului și conectarea din altă rețea. Nu expune MariaDB, DB sau comunicațiile interne dintre procese. Verifică porturile efective înainte de configurare.

## 6. Known settings

| Setting | Value |
|---|---:|
| PASSES_PER_SEC | 60 |
| CLIENT_HEART_FPS | 60 |
| SAVE_EVENT_SECOND_CYCLE | 180 |
| PING_EVENT_SECOND_CYCLE | 180 |
| MAX_LEVEL | 120 |
| CHECK_MULTIHACK | 0 |
| SPEEDHACK_LIMIT_COUNT | 300 |
| SPEEDHACK_LIMIT_BONUS | 80 |
| PK_PROTECT_LEVEL | 15 |
| HASH_PLAYER_LIFE_SEC | 600 |
| BACKUP_LIMIT_SEC | 3600 |
| PLAYER_DELETE_LEVEL_LIMIT | 70 |

Acestea sunt valori observate, nu recomandări de optimizare. Nu modifica tick rate sau alte setări fără măsurători și înțelegerea impactului asupra gameplay-ului.

## 7. Troubleshooting history

### MariaDB authentication

Eroare: `Access denied for user 'mt2'@'localhost'`. Utilizatorul SQL nu fusese configurat. Au fost configurate utilizatorul și permisiunile. Conexiunile PLAYER, ACCOUNT și COMMON au fost observate funcționând; verifică toate bazele, inclusiv HOTBACKUP.

### Localization

Eroare: `Failed Localization Infomation so exit`. Tabela `common.locale` conține `LOCALE = english` și `DB_NAME_COLUMN = locale_name`. Procesul DB a fost ulterior pornit.

### Missing tables

Au fost discutate probleme cu `log.bootlog` și `common.spam_db`, respectiv fișierele `sql/log.sql` și `sql/common.sql`. Verifică integritatea schemei înainte de reimport; nu suprascrie datele existente fără backup.

### Client executable

A fost identificată necesitatea utilizării executabilului compilat `Metin2_Release.exe`. Clientul și serverul trebuie să aibă protocoale compatibile.

### Shutdown / restart issue

După comanda GM `/shutdown` și repornirea cu `start.py`, clientul afișa `Server is not open yet`. Porturile erau active, iar logurile confirmau handshake, cipher activation și key exchange până la `PHASE_LOGIN`.

A fost discutată variabila `g_bNoMoreClient`. Căutarea nu a confirmat locația sau cauza. Verifică întâi configurațiile și condițiile de autentificare; nu presupune că problema este în source code. Rezolvarea finală nu este confirmată.

### Database caching

Modificările directe din Navicat (nume personaj, nume guild) nu se propagă întotdeauna după logout. Posibil cache în procesele DB/GAME. Identifică mecanisme sigure de refresh/reload fără restart complet; nu presupune cauza exactă fără verificare.

## 8. Useful PowerShell commands

Pornire:

```powershell
cd "C:\Users\djseb\Desktop\ServerMT2\m2dev-server"
python start.py
```

Verificare porturi:

```powershell
Get-NetTCPConnection -State Listen | Where-Object { $_.LocalPort -in @(9000,11000,11011,11012,11013) } | Select-Object LocalPort, OwningProcess
```

Loguri:

```powershell
Get-Content ".\channels\auth\syslog.log" -Tail 30
Get-Content ".\channels\channel1\core1\syslog.log" -Tail 30
```

Pornire manuală DB pentru debugging (doar dacă nu rulează deja):

```powershell
cd ".\channels\db"
.\db.exe
```

Căutare în source code:

```powershell
Get-ChildItem "C:\Users\djseb\Desktop\ServerMT2" -Recurse -File -Include *.cpp,*.h | Select-String -Pattern "g_bNoMoreClient"
```

## 9. Development roadmap

Taskurile de mai jos sunt propuneri, nu implementări confirmate.

### Phase 1 — Stabilization

- [x] Configurare Windows și MariaDB.
- [x] Configurare utilizator SQL și baze de date.
- [x] Pornire DB, AUTH și GAME.
- [x] Compilare și pornire client.
- [x] Testare comenzi GM.
- [x] Verificare integritate DB și loguri.
- [x] Confirmare rezolvare `Server is not open yet`.
- [x] Test shutdown/restart.
- [x] Baseline de performanță.

### Phase 2 — Networking

- [ ] Configurare IP public, port forwarding și Windows Firewall.
- [ ] Identificare porturi publice versus interne.
- [ ] Test conectare din afara LAN.
- [ ] Test teleportare între core-uri și schimbare channel.
- [ ] Izolare servicii interne.

### Phase 3 — Performance optimization

CPU:
- [ ] Profiling CPU per proces și identificare hot paths.
- [ ] Analiză game loop, event loop și operațiuni repetitive.
- [ ] Evaluare distribuție core-uri și tick rate.

RAM:
- [ ] Măsurare RAM per proces.
- [ ] Identificare memory leaks, alocări dinamice și object lifetime.
- [ ] Analiză cache-uri și obiecte neeliberate.
- [ ] Soak tests pe termen lung.

SQL:
- [ ] Slow query log, query frequency, indexuri și execution plans.
- [ ] Analiză query-uri blocante, AsyncSQL și caching.
- [ ] Optimizare salvare personaje, inventory și guild.
- [ ] Evaluare configurație MariaDB.

Networking:
- [ ] Analiză packet handling, buffers, latență și trafic per jucător.
- [ ] Load tests cu jucători simultani.

### Phase 4 — Security

- [ ] Audit autentificare, packet validation, SQL injection și buffer overflow.
- [ ] Audit comenzi administrative, GM permissions și anti-cheat/speedhack protection.
- [ ] Protecție connection flooding; schimbare credentiale implicite.
- [ ] Backup automat și test restaurare.

### Phase 5 — Administration tools

Utilizatorul are experiență cu Counter-Strike 1.6 și FiveM. Dorim o consolă de administrare pentru Metin2, similară conceptual cu txAdmin, nu integrarea directă a txAdmin (specific FiveM).

- [ ] Live server console și executare comenzi administrative din afara jocului.
- [ ] Anunțuri în joc.
- [ ] Monitorizare procese, CPU, RAM și jucători online.
- [ ] Start/stop/restart server și procese individuale.
- [ ] Live logs, crash detection și recovery.
- [ ] Scheduled restarts.
- [ ] Administrare conturi, personaje și evenimente.
- [ ] Reload configurații și backup management.
- [ ] Web administration dashboard.
- [ ] Autentificare, permisiuni, command validation și audit log.

### Phase 6 — Development infrastructure

- [ ] Git, repository structure, `.gitignore`, secret management.
- [ ] Separare development/production.
- [ ] Automated builds, versioning, changelog.
- [ ] Crash dumps și debug symbols.
- [ ] Backup, deployment și rollback scripts.
- [ ] Documentație tehnică.

### Phase 7 — Gameplay development

**Excluderi permanente.** Clasa Wolfman și sistemul Acce/Sash (eșarfe de umăr) sunt excluse din proiect. Nu le propune și nu le introduce în client, server sau baza de date, nici ca parte a unui pachet importat.

Nu este prioritatea imediată. Ulterior: bug fixes, QoL, balancing, PvP/PvM, dungeons, item/inventory/guild systems, events, client UI și custom content.

### Phase 8 — Production deployment

- [ ] Evaluare hosting Windows vs. Linux/FreeBSD.
- [ ] Migrare server și DB după stabilizare.
- [ ] Firewall, DDoS protection, monitoring și remote backups.
- [ ] Load testing și pregătire lansare publică.

## 10. Serverfiles evaluation

Current: M2Dev. Alternativă discutată: MartySama 5.9 D3D9E.

Reference: https://metin2resources.com/threads/serverfiles-martysama-5-9-d3d9e-latest.4418/

Compară CPU, RAM, memory management, networking, SQL, code quality, security, compiler support, Windows compatibility, rendering, extensibility și maintainability. Nu există încă benchmark-uri comparabile sau decizie de migrare. Un renderer mai nou sau mai multe sisteme nu demonstrează optimizare superioară.

## 11. AI agent instructions

### Communication

- Comunică în română, cu terminologie tehnică în engleză unde este natural.
- Fii direct, practic și nu devia de la problema curentă.
- Nu repeta întrebări sau verificări deja efectuate fără motiv.
- Folosește contextul proiectului.

### Troubleshooting

- Lucrează pas cu pas; în debugging interactiv oferă preferabil o comandă PowerShell odată și analizează rezultatul înainte de următorul pas dependent.
- Citește logurile și identifică root cause înainte de modificări.
- Verifică procesele active înainte de a porni duplicate.
- Distinge configurația runtime de source code.
- Verifică fișierele, funcțiile și variabilele reale; nu inventa structuri sau setări.

### Scopul lucrărilor pe client

- Țintele active pentru fixuri, build și testare sunt MartySama x64 și, când este relevantă, copia lui de diagnostic.
- M2Dev se consultă doar ca referință pentru portări. Menționarea unui fișier M2Dev într-un raport de bug nu autorizează modificări, build sau deploy pe M2Dev. Lucrează pe M2Dev doar dacă utilizatorul îl cere explicit.
- Clientul MartySama Win32 se păstrează ca arhivă pentru comparații și rollback. Lucrează pe Win32 doar dacă utilizatorul îl cere explicit.

### Code changes

- Identifică fișierul, funcția și codul relevant.
- Explică modificarea și motivul; arată codul vechi/nou când este util.
- Precizează dacă este necesară recompilare sau restart și dacă afectează clientul, serverul sau DB.
- Evită refactoring fără legătură, hardcoding inutil și eliminarea funcționalităților fără acord.
- Nu executa operațiuni distructive fără confirmare.
- Preferă soluții mentenabile și reversibile.

### Performance rules

- Measure first, optimize second.
- Stabilește baseline, compară înainte/după și documentează benchmark-urile.
- Nu reduce tick rate arbitrar și nu dezactiva securitatea pentru performanță.
- Urmărește CPU, RAM, SQL și latență; prioritizează impactul real.

### Documentation rules

- **Citește `CHANGELOG.md` înainte de a începe modificări**, pentru a vedea ce fix-uri, optimizări și binare compilate/instalate au fost deja aplicate de alți agenți.
- **Notează în `CHANGELOG.md` fiecare fix, optimizare sau deploy** pe care îl faci (commit, branch/worktree, fișiere modificate și dacă binarele au fost compilate/instalate), **prefixând intrările cu tag-ul AI-ului** (ex. `[Gemini]` sau `[OpenAI]`) pentru trasabilitate.
- Pentru fiecare modificare semnificativă documentează problema, root cause, fișierele afectate, soluția, impactul, riscurile, testele, rezultatele și rollback-ul.
- Actualizează `MEMORY.md` după modificări importante. Păstrează `AGENTS.md` pentru regulile generale. Nu marca taskurile finalizate fără testare sau confirmare.

## 12. Current status — 2026-12-05

- M2Dev pe Windows; MariaDB configurat; DB, AUTH, GAME pornite anterior.
- Clientul compilat; accesul în joc și comenzi GM testate anterior.
- Problema după `/shutdown` necesită confirmarea rezolvării.
- Serverul este găzduit local, cu IP public disponibil.
- Următorul obiectiv de infrastructură: acces extern.
- Următoarea direcție majoră de dezvoltare: CPU, RAM, memory leaks și SQL.
- Nu există benchmark-uri confirmate.

## 13. Core development philosophy

Build a solid foundation before adding complexity. Stability first. Security first. Measure before optimizing. Fix the root cause. Keep code maintainable. Document important changes. Avoid unnecessary systems. Test everything before production.

## 14. Suggested documentation structure

- `AGENTS.md` — reguli AI și context inițial.
- `MEMORY.md` — stare tehnică și progres.
- `ROADMAP.md` — taskuri și priorități.
- `CHANGELOG.md` — istoric modificări.
- `ARCHITECTURE.md` — arhitectură și comunicații.
- `BENCHMARKS.md` — rezultate măsurători.
- `KNOWN_ISSUES.md` — probleme și buguri.
