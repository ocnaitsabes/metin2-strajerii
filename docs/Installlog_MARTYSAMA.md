# Changelog — MartySama 5.9 DX9Ex (Mediu VirtualBox & Client)

Jurnal dedicat instalării, compilării și configurării mediului de test/referință **MartySama 5.9 DX9Ex** (`C:\Users\djseb\Desktop\ServerMT2\#MartySama 5.9 DX9Ex\`). Acest mediu este complet izolat de serverul principal **M2Dev** (`m2dev-server/`, porturi `3306`, `9000`, `11000–11013`).

> Notă de securitate: nu sunt incluse parole sau chei private în acest fișier (conform regulilor din `AGENTS.md`).

---

## [Gemini] 2026-12-06 — Setup inițial VM FreeBSD 15.0, compilare server/client DX9Ex și configurare runtime

### 1. Infrastructură VirtualBox (`MartySama59`)
- [Gemini] Importat imaginea `Freebsd 15.0 64bit (clean).ova` ca VM dedicat **`MartySama59`** (4 vCPU, 4096 MB RAM, rulare `headless`), fără a afecta VM-ul preexistent `Metin22`.
- [Gemini] Configurare NAT port forwarding izolată față de M2Dev (verificată activă din Windows):
  - `127.0.0.1:10022` → VM `22` (SSH)
  - `127.0.0.1:13306` → VM `3306` (MariaDB, rămas legat sigur pe `127.0.0.1` în VM)
  - `127.0.0.1:30001–30019` → VM `30001–30019` (`auth1`, `ch1–ch4`, `ch99`)
- [Gemini] Configurat acces SSH cu cheie pentru administrare automată din Windows.

### 2. Server FreeBSD (`clang++ -m32`, 32-bit pe FreeBSD 15.0 64-bit)
- [Gemini] Încărcate `metin2_svfiles` și `metin2_server` în `/home/marty/`.
- [Gemini] Instalat `Extern-v5-server-freebsd-14-clang-mariadb (v2).zip` și suprapus overlay-ul `32bit-on-64bit-v5.8-freebsd14-clang16-mariadb10.zip` în `/home/marty/metin2_server/Srcs/Extern/`.
- [Gemini] Compilat cu `clang++ -m32` pe VM:
  - Biblioteci: `liblua`, `libsql`, `libgame`, `libpoly`, `libthecore`, `Extern/lib/libcryptopp.a`.
  - Executabile: `db_r41023`, `game_r41023` și `qc` (compilat direct `-m32` din `qc.cc` + `crc32.cc` pentru a evita mismatch-ul 32/64-bit).
  - Instalate binarele în `/home/marty/metin2_svfiles/main/srv1/share/bin/{db,game}` și `/home/marty/metin2_svfiles/main/srv1/share/locale/germany/quest/qc`.
- [Gemini] Importat bazele SQL prin `sql/run.sh` (după normalizare CRLF → LF): create `srv1_account`, `srv1_common`, `srv1_hotbackup`, `srv1_log`, `srv1_player` și utilizatorul DB `mt2` în MariaDB 10.11.15.
- [Gemini] **Protos (`item_proto.txt`, `mob_proto.txt`, `item_names.txt`, `mob_names.txt`):**
  - Înlocuite fișierele placeholder de 0 bytes din `srv1/share/conf/` cu fișierele reale din `PackProtosScript (r3-r14).zip` (locale `en`).
  - Corectat typo-ul `ITEM_SOULITEM_PASSIVE` → `ITEM_SOUL` în `srv1/share/conf/item_proto.txt` (cauza eșecului `Set_Proto_Item_Table` la vnum `70500`).
  - Setat `PROTO_FROM_DB = False` și `MIRROR2DB = True` în `/home/marty/metin2_svfiles/main/gen_settings.py` → încărcate și oglindite automat în MariaDB **2864 mobs** și **6112 items**.
- [Gemini] **Rețea NAT & Locale:**
  - Activat `PROXY_IP: 127.0.0.1` (`v_proxyHostname`) în `gen_settings.py`, astfel încât transferurile între core-uri/canale să trimită `127.0.0.1` clientului de pe Windows, nu IP-ul intern NAT `10.0.2.15`.
  - Create symlink-urile lipsă în `srv1/share/locale/germany/`:
    - `translate.lua -> translate_EN.lua`
    - `locale_string.txt -> locale_string_EN.txt`
    - `dragon_soul_table.txt -> dragon_soul_table_MYTH.txt` (conform `#define ENABLE_DS_GRADE_MYTH`).
  - Regenerată structura cu `python3 gen.py` și compilate toate quest-urile cu `python3 admin_panel.py quest`.

### 3. Client Windows DX9Ex (`S3llMetin2-v24.0.0.0`)
- [Gemini] Extras clientul din `S3llMetin2-v24.0.0.0 (r2).rar` în `Client_MartySama/S3llMetin2-v24.0.0.0/` și extrase bibliotecile client (`Extern-v5-client-vs2022 (v22).rar`, `Extern-v5-dx9libs.rar`) în `SRC_extracted/metin2_client/Srcs/Extern/`.
- [Gemini] **Fix compatibilitate MSVC v145 (VS 2026) pentru `cryptlib`:**
  - `SRC_extracted/metin2_client/Srcs/Extern/cryptopp/integer.cpp` (linia 3051): guard `#if (_MSC_VER >= 1500) && (_MSC_VER < 1940)` (evită `stdext::make_checked_array_iterator` eliminat în STL modern).
  - `SRC_extracted/metin2_client/Srcs/Extern/cryptopp/zdeflate.cpp` (linia 415): guard `#if _MSC_VER >= 1600 && _MSC_VER < 1940` (evită `stdext::make_unchecked_array_iterator`).
  - Compilat `cryptlib.vcxproj` → `Extern/lib/cryptlib-Release.lib` (`Release|Win32`).
- [Gemini] Compilat `Metin2Client.sln` (`Release|Win32`, toolset `v145`) → `metin2client.exe` (5,15 MB) și copiat în `Client_MartySama/S3llMetin2-v24.0.0.0/metin2client.exe`. Verificate dependențele DLL (`d3dx9_43.dll` în `SysWOW64`, `granny2.dll` v2.11.8.0).
- [Gemini] Copiate fișierele `root`, `uiscript` (aplatizat folderul imbricat `uiscript/uiscript/` care cauza `KeyError: 'window'` pe `UIScript/PopupDialog.py`), fallback-urile `special_patch_ex` (`locale`, `icon`) și `serverinfo.py` generat din VM (redenumit serverul afișat în `"MartySama 5.9"`, `127.0.0.1`, porturi `30001`/`30003`/`30007`/`30011`/`30015`). Verificat `WINDOWED 1` în `metin2.cfg`.

### 4. Securizare runtime, conturi de test și permisiuni GM
- [Gemini] Dezactivat `TEST_SERVER` pe toate canalele (`("TEST_SERVER: {:d}", False)` în `gen_settings.py` + `python3 gen.py` + restart curat) astfel încât jucătorii obișnuiți să nu mai aibă acces la comenzi GM.
- [Gemini] Create conturile de test `admin` (id `1`) și `test` (id `2`, jucător normal fără GM) în `srv1_account.account`.
- [Gemini] Cu serverul oprit (evitând suprascrierea din cache-ul DB):
  - Redenumit caracterul `TKF` → `[CoMa]TKF` în `srv1_player.player`.
  - Configurat `srv1_common.gmlist`: `admin` / `[CoMa]TKF` (`IMPLEMENTOR`), `admin` / `AndriiPopa` (`LOW_WIZARD`, ulterior actualizat la `HIGH_WIZARD`).
  - Adăugat `10.0.2.2` în `srv1_common.gmhost` pentru compatibilitate NAT.
- [Gemini] **Verificare finală:** 22 socket-uri `LISTEN` pe VM (`mariadbd`, `db:30000`, `auth1:30001`, `ch1–ch4` câte 2 core-uri, `ch99:30019`), `TEST_SERVER: 0` confirmat în `CONFIG`, `InsertGMList` confirmat în `ch1/core1/syslog`, login și gameplay verificate în joc pe clientul DX9Ex.
