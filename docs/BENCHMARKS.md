# Benchmarks — ServerMT2 (M2Dev)

## MartySama x64 — inventar D3D pentru teren și SpeedTree în runtime (2026-12-07)

Buildul instrumentat `442696B04126B1940AB8EA43C9788C80885C15471D3710833EA886C02CD15A4A` provine din copia `Client_memory_profile`, fără deploy. Clientul instalat a rămas la SHA-256 `6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`. Traseul A1 → B1 → C1 → A1 → B1 → C1 → A1 a folosit 1280×720 windowed, MSAA 0, cu 75 s pe A1 inițial și final. Cele 129 de eșantioane au înregistrat un singur client și procesul responsiv.

Instrumentarea a citit descriptorii D3D ai bufferelor SpeedTree, ai patch-urilor de teren și apă, ai bufferelor de software tiling și ai texturilor alfa din teren, plus shadow target și depth surface. Unicitatea a fost verificată după pointer pentru buffere și după pointer și nivel pentru texturi. Dimensiunile bufferelor provin din `GetDesc`; dimensiunile logice ale texturilor și depth surface sunt calculate pe format și mip levels, fără overhead de driver sau aliniere. `D3DPOOL_DEFAULT` nu demonstrează rezidența în VRAM dedicată, iar `D3DPOOL_SYSTEMMEM` este raportat separat.

| Obiecte active măsurate pe A1 | A1 inițial la 70 s | A1 final la 70 s |
|---|---:|---:|
| Teren alpha, 83 texturi, 415 niveluri, DEFAULT | 27,64 MiB logic | 27,64 MiB logic |
| Teren, 576 vertex buffers, DEFAULT | 3,81 MiB | 3,81 MiB |
| Apă, 132 vertex buffers, DEFAULT | 1,64 MiB | 1,64 MiB |
| Teren software, 16 vertex buffers, SYSTEMMEM | 0,12 MiB | 0,12 MiB |
| SpeedTree, branch și frond index/vertex buffers, DEFAULT | 0,23 MiB | 0,23 MiB |
| SpeedTree, frond și leaf vertex buffers, SYSTEMMEM | 0,50 MiB | 0,50 MiB |
| Shadow target și depth surface, DEFAULT | 1,00 MiB logic | 1,00 MiB logic |
| Teren, 9 obiecte `CTerrain`, `sizeof` cumulat | 4,44 MiB RAM | 4,44 MiB RAM |
| SpeedTree | 14 modele, 182 instanțe | 14 modele, 182 instanțe |

Descriptorii inventariați au avut același multiset inițial și final, 1.310 rânduri fiecare, fără a compara adresele pointerilor. Aceasta privește obiectele accesibile prin proprietarii instrumentați; nu dovedește eliberarea fiecărei alocări dintr-o hartă anterioară și nu acoperă toate bufferele generale, modelele Granny, copiile driverului sau memoria internă SpeedTree. Nu se însumează mecanic aceste dimensiuni cu RAM privată sau VRAM raportată de Windows.

În aceeași rulare, la 70 s pe A1, RAM privată a fost 414,52 → 463,80 MiB, working set 286,20 → 328,94 MiB, iar GPU dedicat 119,62 → 127,52 MiB. Diferențele rămase sunt +49,28 MiB RAM privată și +7,90 MiB GPU dedicat. Obiectele active inventariate au dimensiuni identice, deci această captură nu le atribuie creșterea. Un inventar separat al imaginilor `CResourceManager` a găsit 425 texturi cu pointer și format recunoscut în ambele opriri la 70 s, cu aproximativ 28,30 MiB estimat din dimensiunile imaginilor și mip levels; dimensiunile imaginilor pot diferi de suprafața fizică a texturii.

Prima versiune de diagnostic a generat un crash dump la prima captură; după observarea unor sloturi de index frond neinițializate pentru LOD-uri fără indici, instrumentarea a fost restrânsă la sloturile cu indici. Nu avem un stack care să confirme că acesta a fost motivul crash-ului. Buildul corectat a parcurs integral traseul și a produs șapte capturi. Datele sunt în `.network-sql-playtest/marty-x64-20261207/d3d-runtime-inventory-safe/`, iar codul instrumentat rămâne în copia de diagnostic. Serverul live a rămas activ.

## MartySama x64 — resurse UI și garbage collection după warp (2026-12-07)

Clientul instalat s-a schimbat după benchmarkurile precedente. Am folosit sursa x64 curentă și un build separat instrumentat, SHA-256 `D13EE6738C047EBAA81B5090133986CB386DF6105B2F6B8D48002713C5E2FBBD`. Clientul instalat are SHA-256 `6808548257658EB2E552B6FB9CF29FF2B1D93E5C1345248FBD90781BFC58716A`. Copia de diagnostic a folosit conținutul clientului instalat și hookuri Python pentru traseu. Configurația a fost 1280×720 windowed, MSAA 0. Dump-ul listează resursele din `CResourceManager`, referințele și caracteristicile texturilor accesibile prin `CGraphicImage`. Nu inventariază toate bufferele D3D, terenul, SpeedTree, heap-ul nativ sau alocările driverului.

În rularea cu 75 s pe A1 inițial și final, numărul de resurse active a fost 1.744 → 2.037 la oprirea intermediară → 1.744 la final. Setul de nume active inițial și final a fost identic, inclusiv 423 de imagini cu dimensiuni identice. În schimb, referințele tuturor resurselor din manager au crescut 7.831 → 10.135 → 12.309. Diferența include resurse goale și este dominată de UI. De exemplu, fiecare dintre `btn_plus_up.sub`, `btn_plus_over.sub` și `btn_plus_down.sub` a trecut de la 148 la 592 de referințe. Aceste contoare nu reprezintă numărul de copii ale texturii sau octeți alocați.

Într-o rulare separată, obiectele urmărite de GC au crescut 27.307 → 30.184 → 33.092. `uicharacternew.CharacterWindow` a crescut 2 → 5 → 8, `ui.ImageBox` 394 → 634 → 874, iar `ui.TextLine` 576 → 741 → 906. Mărimea superficială a tuturor obiectelor urmărite a crescut de la 4,676 la 5,199 MiB; aceasta omite obiecte netracked, resursele native și memoria indirectă.

Într-o a treia rulare am apelat explicit `gc.collect()` după două ture, exclusiv în copia de diagnostic. GC a raportat 4.334 obiecte colectate; `CharacterWindow` a scăzut de la 8 la 1. Imediat după GC referințele native erau încă neschimbate. După alte 40 s de procesare au coborât de la 12.173 la 9.275, dintre care referințele resurselor UI au scăzut de la 7.485 la 5.091. Lista de ștergere a ferestrelor este procesată ulterior de managerul UI. Rezultatul confirmă existența unor cicluri Python recuperabile și a unei părți din referințele native asociate. Cauza reținerii celorlalte referințe rămâne de stabilit.

O probă suplimentară de referințe Python după traseul A1 → B1 → C1 → A1 a găsit cinci obiecte `uicharacternew.CharacterWindow`. Doar unul avea și o referință directă `wndCharacter`. Toate cinci erau referite prin celule de closure ale funcțiilor lambda din `uicharacternew.py` liniile 555, 569 și 570. Codul le atașează butoanelor și capturează `self`. Acesta este un mecanism concret de păstrare a ferestrelor vechi până la colectarea ciclurilor. Proba identifică aceste referințe, dar nu stabilește contribuția lor în MiB la întreaga retenție RAM sau GPU. [Date brute](.network-sql-playtest/marty-x64-20261207/resource-ui-closures/character-referrers.txt)

În proba cu GC, RAM privată a fost 475,20 MiB înainte de GC și 461,70 MiB după circa 30 s; GPU dedicat a scăzut de la 140,27 la 127,06 MiB. Rularea fără GC a arătat la rândul ei scădere în aceeași perioadă, de la 488,02 la 474,48 MiB RAM și de la 146,18 la 133,10 MiB GPU, în ferestre aproximativ echivalente după sosire. O singură pereche cu valori inițiale diferite nu demonstrează o economie RAM sau VRAM produsă de GC. RAM-ul și VRAM-ul reziduale nu sunt încă atribuite.

Inventarele, contoarele, hashurile, analiza și datele brute sunt în `.network-sql-playtest/marty-x64-20261207/resource-profile-current/`, `resource-ui-counters-final/` și `resource-gc-delayed/`. Sursa instrumentată și buildul sunt în copia `#MartySama 5.9 DX9Ex/SRC_extracted/metin2_client_x64/Srcs/Client_memory_profile/`. Prima încercare de clasificare UI a avut o eroare în script, corectată înaintea rulării finale. Serverul live a rămas activ.

## MartySama x64 — etape RAM după teleportări și probă CPU pe fereastră (2026-12-07)

Două rulări pe traseul A1 → B1 → C1 → A1 → B1 → C1 → A1, cu 75 s pe A1 inițial și final, 1280×720 windowed și MSAA 0. Tabelul arată medianele în ferestre de ±3 s în jurul momentelor indicate, cu un singur client observat. În a doua rulare am copiat în fixture versiunile instalate ale `ui.py`, `uishop.py` și `uicube.py`. Acestea diferă de fixture-ul primei rulări. Executabilul este identic cu cel instalat; restul fixture-ului nu a fost verificat integral față de instalare.

| A1 | Secunde după sosire | RAM privată MiB, UI anterior / actual | Working set MiB, anterior / actual | VRAM dedicată MiB, anterior / actual |
|---|---:|---:|---:|---:|
| Inițial | 10 | 443,00 / 439,35 | 316,51 / 316,77 | 130,42 / 130,41 |
| Inițial | 30 | 438,99 / 435,18 | 313,20 / 298,16 | 127,76 / 127,75 |
| Inițial | 70 | 427,69 / 423,52 | 301,89 / 295,23 | 121,88 / 121,50 |
| Final | 10 | 497,36 / 494,49 | 346,51 / 347,83 | 151,73 / 149,18 |
| Final | 30 | 490,56 / 487,75 | 340,07 / 342,20 | 147,75 / 145,25 |
| Final | 70 | 470,42 / 469,88 | 333,71 / 334,42 | 133,04 / 132,80 |

În ambele rulări memoria privată și VRAM scad între 10 și 70 s. La 70 s diferența față de A1 inițial rămâne +42,73 / +46,36 MiB RAM privată și +11,16 / +11,30 MiB VRAM. Aceasta nu stabilește singură existența unui leak. Managerul de resurse are o așteptare de 30 s pentru unele eliberări, dar proba nu atribuie scăderea acestui mecanism. În rularea cu UI actualizat, un al doilea client a apărut la ultimul eșantion, pe care l-am exclus. Etapele din tabel au fost capturate anterior, iar scriptul a raportat eroare la închidere.

Proba CPU a încercat ferestre activă, fără focus și minimizată. Windows a raportat că etapa de fundal rămâne cu focus și etapa de minimizare nu este minimizată. Aceste două etichete și comparațiile bazate pe ele sunt invalide. În intervalul activ verificat, CPU a fost aproximativ 18,9% dintr-un core pe C1; nu este o măsurare multi-client. Codul `SkipRenderBuffering(3000)` actualizează un termen pentru logica de buffering, iar funcția nu reprezintă singură un FPS cap. Sursele audio solicită muzica și când volumul este zero; efectul asupra cache-ului nu a fost măsurat.

Date și scripturi în `.network-sql-playtest/marty-x64-20261207/memory-settle-75s/`, `memory-settle-current-ui/` și `cpu-window-stages/`. Nu există încă atribuire la heap nativ, pool-uri, texturi sau audio și nici o măsurare validă CPU cu mai multe ferestre.

## MartySama x64 — regiuni private și obiecte Python după warp (2026-12-07)

Accesul cu `OpenProcess(PROCESS_VM_READ)` din proces separat a fost refuzat. Am folosit handle-ul procesului obținut de scriptul care a lansat clientul și `VirtualQueryEx`. La 1280×720 windowed, MSAA 0, pe ruta A1 → B1 → C1 → A1 → B1 → C1 → A1, regiunile private committed la primele cadre ale celor trei opriri A1 au fost 406,15 → 444,70 → 453,35 MiB. Regiunile mapped committed au rămas la 62,41 MiB, iar image committed la 252,86 MiB. Aceste categorii descriu spațiul virtual și nu sunt direct aditive cu private bytes, working set sau VRAM. Creșterea regiunilor private a fost 47,20 MiB; nu identifică allocatorul sau conținutul lor.

O a doua rulare a capturat obiectele urmărite de garbage collector-ul Python la checkpointurile A1. Totalul `sys.getsizeof`, valoare superficială pentru obiectele urmărite, a fost 4,68 → 4,93 → 5,20 MiB, cu 27.306 → 30.177 → 33.085 obiecte. Numărul dicționarelor a crescut cu 2.585 și dimensiunea lor superficială cu aproximativ 358 KiB. Această metodă omite obiectele netracked, memoria nativă, bufferele și memoria referită de obiecte. Folosește obiecte temporare pentru profilare. Creșterea observată justifică verificarea referințelor UI, fără a atribui întregul plus de aproximativ 43 MiB din regiunile private Pythonului.

În rularea fără profilul Python, CPU în repaus a fost 4,34 ms/frame și 25,98% echivalent dintr-un core. Profilul Python rulează la checkpoint și perturbă acele momente. Codul x64 omite deja randarea când fereastra este minimizată; pierderea focusului apelează `SkipRenderBuffering(3000)`. Efectul asupra CPU și rețelei cu mai multe ferestre nu a fost măsurat. Date în `.network-sql-playtest/marty-x64-20261207/memory-handle-route/` și `memory-python-route/`.

## MartySama x64 — începutul profilării memoriei (2026-12-07)

O rulare suplimentară a parcurs A1 → B1 → C1 → A1 → B1 → C1 → A1, la 1280×720 windowed și MSAA 0. La prima oprire stabilă pe A1, mediana a fost 438,23 MiB RAM privată, 314,52 MiB working set și 129,68 MiB VRAM dedicată. La ultima oprire pe A1, valorile au fost 483,98 MiB, 336,36 MiB și 147,70 MiB, respectiv. Diferența RAM privată a fost +45,76 MiB, fără atribuire la un subsistem sau dovadă de leak.

Încercarea de clasificare a regiunilor cu `VirtualQueryEx` nu a reușit: `OpenProcess` a returnat eroarea Windows 5 (access denied). VMMap și debuggerul Windows nu au fost găsite în locațiile verificate. Fișierul `regions.txt` conține o linie incompletă și nu constituie o captură validă. Datele de proces și evenimentele sunt în `.network-sql-playtest/marty-x64-20261207/memory-profile-route/`. Profilarea pe heap și atribuirea către Python, audio, pool-uri sau resurse rămân de făcut.

## MartySama x64 cu Python 3.14 vs. reperele istorice (2026-12-07)

Două rulări în joc cu executabilul Release x64 instalat de Gemini, SHA-256 `6633921A9FDF9F61…`, pe Ryzen 5 3500X și GTX 1660 SUPER. Fiecare rulare a parcurs A1 → B1 → C1 → A1 → B1 → C1 → A1 cu un singur client, la 1280×720 windowed, MSAA 0, umbre 3, vizibilitate 3 și texturi comprimate. Clientul a folosit instanța locală MartySama din FreeBSD. Reperul Win32 este `marty-single-windowed`, iar M2Dev x64 este `m2dev-single-windowed-r2`, ambele din comparația anterioară.

| Metrică | MartySama x64, două rulări | MartySama Win32 istoric | M2Dev x64 istoric |
|---|---:|---:|---:|
| CPU proces în repaus, ms/cadru | 4,17–5,35 | 4,17 | 3,70 |
| CPU în repaus, echivalent dintr-un core | 25,33–31,92% | 25,28% | 22,50% |
| RAM privată la A1 final, MiB | 479,24–479,98 | 368,82 | 428,81 |
| Vârf RAM privată pe traseu, MiB | 489,42 | 379,32 | 440,83 |
| Working set la A1 final, MiB | 330,51–339,77 | 282,20 | 396,07 |
| VRAM dedicată la A1 final, MiB | 139,55–141,35 | 148,42 | 95,54 |
| FPS render mediu la A1 final | 58,61–60,94 | 60,61 | 60,89 |

Față de MartySama Win32, x64 a folosit aproximativ 110–111 MiB în plus de RAM privată, cu 7–9 MiB mai puțină VRAM dedicată. Costul CPU a egalat reperul istoric în rularea B și a fost cu 28% peste el în rularea A. Față de M2Dev, x64 a folosit 50–51 MiB în plus de RAM privată și 44–46 MiB în plus de VRAM dedicată, cu 13–45% mai mult CPU per cadru. FPS-ul final a rămas apropiat. Măsurarea CPU exclude primele două secunde după fiecare sosire. Testul compară buildurile complete. Configurația D3D, scenele și serverul din reperul istoric M2Dev pot influența diferențele.

Datele brute și analiza se află în `.network-sql-playtest/marty-x64-20261207/`, în `route-x64-msaa0-a`, `route-x64-msaa0-b` și `summary.json`. Directorul conține și captura de control Win32 din aceeași sesiune. Proba MSAA 8 a fost anulată înainte de lansare.

## MartySama — gruparea patch-urilor îndepărtate de teren (2026-12-06)

Prototipul unește lista de triunghiuri a patch-urilor hardware îndepărtate cu stare comună. Offseturile indicilor păstrează ordinea originală a patch-urilor și a triunghiurilor. Trecerea texturată și procesarea umbrelor au rămas la traseul existent. Grupul are maximum 128 de patch-uri și respectă limita de indecși pe 16 biți. Când selecția ori bufferele sunt incompatibile, se folosește traseul original.

Comparația validă a alternat controlul și gruparea de câte trei ori în fiecare scenă, cu același executabil și aceeași configurare. Am confirmat 1280×720 windowed, MSAA 0, un singur client pe toate cele 75 de eșantioane de proces și `IMMEDIATE` din swap chain. Timpii CPU nativi au fost agregați pe 1.043 cadre înainte și 1.026 după, după stabilizare. Capturile PNG au fost luate în ferestre separate de cele folosite pentru CPU.

| Metrică | Înainte | Cu grupare |
|---|---:|---:|
| Draw-uri indexate ale terenului/frame | 113,90 | 111,94 |
| CPU NVIDIA/frame | 1,708 ms | 1,949 ms |
| CPU total/frame | 5,138 ms | 5,467 ms |
| FPS prezentate în ferestrele măsurate | 57,89 | 56,85 |

Draw-urile au scăzut de la 113 la 112 în A1 și de la 123 la 118 în B1. În C1 au rămas la 106, cu toate cadrele pe traseul existent. Timpul CPU NVIDIA a scăzut în A1 și a crescut în B1 și C1. Creșterea din C1 indică variație între ferestre chiar fără draw-uri grupate. Rezultatul nu demonstrează o economie de CPU. Maximul contabilizat pentru datele de vârf păstrate pe CPU a fost 3.995.136 B, iar bufferele unui grup au atins 41.616 B de vertex buffer și 6.624 B de index buffer. Grupurile din ferestrele cronometrate au reutilizat buffere deja construite.

În comparația vizuală a celor trei perechi PNG nu am observat cusături, goluri sau schimbări de textură ale terenului. Între 98,73% și 99,33% din pixelii RGB ai cadrelor întregi au fost identici. Capturile provin din cadre diferite și includ animații și interfață. Prima rulare de performanță a fost exclusă integral după două eșantioane cu doi clienți.

Date și montaj vizual în `.network-sql-playtest/d3d-interval-ab-20261206/terrain-batch-verified/`, cu `terrain-batch-summary.json`, `terrain-visual-summary.json` și `terrain-visual-pairs.png`. Prototipul a rămas în buildul de diagnostic.

## MartySama — costul trecerilor D3D pe firul NVIDIA (2026-12-06)

Am măsurat A1, B1 și C1 în aceeași copie a clientului, la 1280×720 windowed, un singur client, MSAA 0, umbre 3, cache SpeedTree și `IMMEDIATE` confirmat. Fiecare scenă a alternat, de câte două ori și în ordine echilibrată, controlul cu dezactivarea izolată a trecerii de umbre, teren sau personaje. Comenzile D3D au fost contorizate pe trecere. Am măsurat separat timpul CPU din firele cu punctul de intrare în `nvd3dum.dll`. Analiza exclude primele 5 s după warp și primele 1,5 s ale fiecărei ferestre.

| Trecere dezactivată | CPU NVIDIA economisit în A1 | B1 | C1 | Media pe scene |
|---|---:|---:|---:|---:|
| Teren | 0,227 ms/frame | 0,715 | 0,133 | 0,358 |
| Personaje, pass-ul vizibil | −0,173 ms/frame | 0,317 | 0,122 | 0,089 |
| Generarea texturii pentru umbre | −0,173 ms/frame | 0,000 | −0,121 | −0,098 |

Valori pozitive înseamnă reducerea consumului când trecerea este omisă. Controlul a consumat 2,118 ms NVIDIA/frame la 58,56 FPS. Terenul a fost singura trecere cu o reducere în toate cele trei scene. Omiterea desenării personajelor a păstrat deformarea și trecerea separată de umbre. Omiterea generării umbrelor a lăsat textura existentă disponibilă pentru trecerile care o citesc.

| Comenzi în control, medie per cadru | Teren | Personaje | Umbre |
|---|---:|---:|---:|
| `DrawIndexedPrimitive` | 192,8 | 9,7 | 5,0 |
| `SetTextureStageState` | 390,6 | 18,6 | 3,0 |
| `SetTexture` | 369,2 | 10,3 | 0,0 |
| `SetRenderState` | 309,3 | 30,7 | 2,0 |
| `SetTransform` | 298,6 | 9,7 | 9,0 |
| Transformări identice cu valoarea din cache-ul de stare | 4,7 | 0,3 | 0,0 |
| `DrawPrimitiveUP` și `DrawIndexedPrimitiveUP` | 0 | 0 | 0 |

Trecerea de umbre a folosit în plus două schimbări de render target, două schimbări de depth surface și un `Clear` pe cadru. Cele aproximativ 12 apeluri `DrawPrimitiveUP` pe cadru apar în agregatul celorlalte treceri. Contoarele acoperă apelurile prin `CStateManager` și apelurile directe selectate din trecerea de umbre. Frecvența unei comenzi descrie volumul trimis, iar suprimarea unei treceri măsoară efectul total al acelei treceri asupra firului NVIDIA.

A doua probă a comparat controlul, omiterea `DrawIndexedPrimitive` numai din teren și omiterea întregii treceri de teren. Fiecare condiție a apărut de două ori pe scenă. Am exclus primele 1,25 s din fiecare fereastră. Controlul a rulat la 55,69 FPS, varianta fără draw-uri indexate la 55,52 FPS, iar varianta fără trecerea de teren la 54,12 FPS.

| Variantă în proba țintită | NVIDIA CPU/frame | Reducere medie față de control |
|---|---:|---:|
| Control | 2,006 ms | – |
| Fără `DrawIndexedPrimitive` în teren | 1,739 ms | 0,264 ms |
| Fără trecerea de teren | 1,534 ms | 0,472 ms |

Omiterea draw-urilor indexate a redus CPU-ul în A1, B1 și C1 cu 0,237, 0,474 și 0,081 ms/frame. Controlul din această a doua probă a avut aproximativ 114 draw-uri indexate de teren per cadru. Varianta țintită a trimis zero, cu aproximativ 225 de legări de textură și 248 de schimbări de stare ale straturilor în ambele variante. Cu excluderea redusă la 0,75 s, efectele medii au fost de 0,184 ms pentru omiterea draw-urilor și 0,576 ms pentru omiterea trecerii. Măsurarea surprinde și lucrul pe care driverul îl face ca urmare a desenării, inclusiv aplicarea stării amânate. Diferența rămasă între moduri nu atribuie timp CPU unui apel individual de tip `SetTexture` sau `SetTransform`.

Prima candidată pentru un test de optimizare este reducerea draw-urilor indexate per strat de teren, începând cu patch-urile care pot folosi aceleași texturi și stări, cu păstrarea ordinii de blending și verificarea aspectului. Transformările exact identice au fost rare în raport cu volumul terenului.

Date și analiză în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `render-pass-cpu` și `render-terrain-commands`, cu `thread-cpu-profile.tsv` și `render-summary.json` pentru fiecare.

## MartySama — firele auxiliare în repaus (2026-12-06)

Am refolosit traseul A1 → B1 → C1 → A1 → B1 → C1 → A1 cu un singur client, 1280×720 windowed, `IMMEDIATE` confirmat, MSAA 0, cache SpeedTree și patchul coordonatelor minimapei activ în copie. Profilul în proces a înregistrat timpi CPU cumulați, identificatorul și ora de creare a fiecărui fir, adresa de intrare și modulul corespunzător. Analiza folosește 54 de intervale stabile la cel puțin 5 s după warp, cu tranzițiile excluse, cumulat 2.099 cadre prezentate în 35,5 s.

| Fir sau grup | CPU/frame | Observație |
|---|---:|---|
| Fir principal, măsurat direct | 2,695 ms | Update și randare pe firul principal |
| `nvd3dum.dll`, NVIDIA | 1,645 ms | Un singur fir activ în toate intervalele |
| `DSOUND.DLL`, DirectSound | 0,104 ms | Două fire au acumulat timp CPU măsurabil |
| `mss32.dll`, Miles Sound System | 0,104 ms | Un fir a acumulat timp CPU măsurabil |
| Alte fire observate | Sub rezoluția timpilor CPU | Inclusiv un fir cu intrare în executabil |
| Total proces | 4,541 ms | Firul principal și toate celelalte fire |

Suma firelor auxiliare este 1,854 ms/frame, iar diferența proces minus fir principal este 1,846 ms/frame. Proba anterioară a măsurat 2,058 ms prin diferență. Firul NVIDIA a reprezentat 88,8% din suma auxiliară directă. Costul lui a variat între 1,21 și 2,72 ms/frame pe opriri. Modulul este atribuit prin punctul de intrare al firului. Proba nu identifică stiva executată sau comenzile D3D responsabile la fiecare interval.

Prioritatea următoarei profilări este numărarea comenzilor trimise driverului, pe treceri de randare. `CPythonApplication::RenderGame` trimite separat trecerea de umbre, fundalul și personajele. `CStateManager::SetTransform` trimite transformările în timpul scenei, iar `DrawPrimitiveUP` și `DrawIndexedPrimitiveUP` folosesc datele furnizate de apelant. Acestea sunt puncte concrete de măsurat pe fiecare trecere. `SetRenderState`, `SetTexture` și `SetStreamSource` au deja verificări pentru valori identice. Consumul audio observat este semnificativ mai mic.

Date și analiză în `.network-sql-playtest/d3d-interval-ab-20261206/thread-cpu/`, cu `thread-cpu-profile.tsv` și `thread-summary.json`. Scriptul de analiză este `analyze-thread-cpu.py` în directorul părinte.

## MartySama — actualizarea la schimbare a coordonatelor minimapei (2026-12-06)

Am rulat înainte și după pe traseul A1 → B1 → C1 → A1 → B1 → C1 → A1. Executabilul de diagnostic și configurația au avut aceleași hashuri. Swap chain-ul a confirmat 1280×720 windowed, MSAA 0 și `IMMEDIATE`. La fiecare eșantion a rulat un singur client. La toate cele șapte opriri, eticheta a conținut textul așteptat pentru poziția personajului. Verificarea izolată a metodei a acoperit staționarea, mișcarea în aceeași celulă afișată, schimbarea textului, rotunjirea, zero cu semn, schimbarea formatului de limbă și reinițializarea etichetei.

| Metrică | Înainte | După |
|---|---:|---:|
| Coordonate minimapă în eșantioanele native stabile | 16,86 µs CPU/frame | 11,17 µs CPU/frame |
| Corpul `MiniMap.OnUpdate` | 52,08 µs CPU/frame | 45,98 µs CPU/frame |
| Procesul clientului în repaus | 3,928 ms CPU/frame | 3,863 ms CPU/frame |

Estimarea locală folosește 178 de eșantioane înainte și 177 după, cu aceleași marcaje de profilare în jurul secțiunii. Economia locală măsurată este de 5,69 µs/frame, aproximativ 0,15% din costul total de referință al clientului. Diferența CPU la nivel de proces include variația între rulări și nu poate fi atribuită patchului din această pereche. Datele brute și sinteza sunt în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `minimap-coordinate-before`, `minimap-coordinate-after` și fișierul `minimap-coordinate-summary.json`.

## MartySama — ferestre și callback-uri în OnUIUpdate (2026-12-06)

Probe în copia de diagnostic pe traseul A1 → B1 → C1 → A1 → B1 → C1 → A1, la 1280×720 windowed, un singur client, MSAA 0, cache SpeedTree activ și `IMMEDIATE` confirmat. Am păstrat ferestrele de măsurare de la 5 s după warp până înainte de următoarea tranziție. Am verificat că eșantioanele detaliate nu conțin `LoadingWindow` sau `PhaseCurtain`. Captura generală a folosit 178 eșantioane detaliate și 177 eșantioane intercalate care măsoară doar totalul `OnUIUpdate`. Ciclurile sunt convertite la timp CPU cu timpii firului principal pe fiecare oprire.

| Componentă | CPU mediu pe eșantion |
|---|---:|
| `OnUIUpdate` inclusiv, eșantionare doar la intrare și ieșire | 0,568 ms |
| `OnUIUpdate` inclusiv, probe detaliate | 0,653 ms |
| `UpdateGame` din callback-ul `GameWindow` | 0,250 ms |
| Automatizarea traseului din același callback | 0,189 ms |
| Corpurile callback-urilor, după excluderea celor două de mai sus | 0,112 ms |
| `MiniMap.OnUpdate` | 0,047 ms |
| `GameWindow.OnUpdate`, fără update-ul jocului și automatizare | 0,019 ms |
| `TaskBar.OnUpdate` | 0,017 ms |
| Căutări de callback fără metodă găsită | 0,016 ms |
| Traversare și verificarea vizibilității, inclusiv cost de probă | 0,038 ms |

Arborele vizitează în medie 291 de noduri, dintre care 89 vizibile. Dispecerul încearcă 23 de callback-uri, găsește 9, iar 14 căutări nu găsesc metoda. Costul cumulat al căutărilor ratate este mic. Timpul traversării este rezidualul după scăderea actualizării nodurilor și a curățării ferestrelor, deci include overhead de instrumentare. Diferența între eșantioanele intercalate este de aproximativ 0,085 ms pentru `OnUIUpdate` inclusiv. Tabelul conține etape părinte și copil.

Minimapa este cel mai costisitor callback de interfață în captură. În proba separată cu același executabil și aceeași configurație, pe 178 de eșantioane detaliate, `MiniMap.OnUpdate` a consumat 0,052 ms. Apelul către `miniMap.Update` a consumat 0,0065 ms, iar ramura Python care alege formatul, formatează și trimite coordonatele prin `SetText` a consumat 0,0168 ms. Restul callback-ului include citirea poziției, tooltip-urile și verificările butoanelor. Motorul de text verifică deja dacă șirul primit s-a schimbat înainte de regenerare. Prima intervenție candidată este actualizarea textului doar când se schimbă coordonatele afișate, cu invalidare la reinițializarea ferestrei și schimbarea hărții. Merită măsurate ulterior actualizările redundante ale tooltip-urilor. `TaskBar.OnUpdate` scanează quicksloturile la intervale de 500 ms și actualizează alte elemente ale HUD-ului. Beneficiile estimabile din aceste măsurători sunt de ordinul sutimilor de milisecundă pe cadru.

Date și analiză în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `ui-cpu` și `ui-cpu-minimap`, cu `ui-cpu-profile.tsv`, `ui-summary.json` și scriptul `analyze-ui-cpu.py` alături de directoare.

## MartySama — update, UI și rețea în repaus (2026-12-06)

Trei rulări complete pe traseul A1 → B1 → C1 → A1 → B1 → C1 → A1 au folosit 1280×720 windowed, MSAA 0, cache SpeedTree activ, `IMMEDIATE` confirmat și un singur client. Rularea de control fără probe a avut 4,012 ms CPU/frame, față de 3,99 ms în confirmarea cu probe, cu aceleași hashuri ale executabilului și configurației. Prima captură instrumentată a avut 5,37 ms. Metoda de agregare din benchmarkul anterior folosește timpii procesului și FPS în ferestrele stabile de după sosire. Reperul M2Dev salvat este 3,697 ms în total. În oprirea finală, cu fereastra cea mai lungă, controlul MartySama a avut 4,17 ms față de 3,48 ms în M2Dev. Comparația include scene și setări D3D istorice diferite între clienți.

Profilul nativ de confirmare a urmărit 3.158 cadre prezentate, începând la cel puțin 5 s după warp. Timpul CPU al firului principal și al procesului a fost măsurat prin Windows. Repartizarea pe etape în firul principal este estimată din ciclurile măsurate local. Ferestrele și numărul cadrelor folosite de profilul nativ diferă de agregarea istorică.

| Etapă | ms CPU/frame, profil nativ |
|---|---:|
| Alte fire din proces, cumulat | 2,058 |
| `OnUIUpdate`, în afara `UpdateGame` | 0,852 |
| Randare UI, în afara `RenderGame` | 0,538 |
| `RenderGame` | 0,503 |
| `UpdateGame` | 0,218 |
| Apeluri rețea, conectare și marcaje de breaslă pe firul principal | 0,068 |
| `Present` | 0,124 |
| Restul firului principal | 0,175 |
| Total proces în fereastra nativă | 4,537 |

`UpdateGame` a inclus 0,101 ms pentru personaje, 0,087 ms pentru fundal și 0,020 ms pentru efecte și sunet. `OnUIUpdate` include traversarea ferestrelor, callback-urile Python și scriptul de măsurare. Rețeaua sincronă de pe firul principal are un cost mic chiar față de diferența de 0,315 ms din control. Reperul M2Dev are CPU total, așa că diferența pe fiecare etapă rămâne neatribuită. Timpii celor 2,058 ms de pe alte fire provin din diferența proces minus fir principal. Samplerul extern nu a putut citi timpii individuali ai acelor fire. Timpul scurs în `Present` a fost 0,450 ms/frame, iar în `Sleep` 13,850 ms/frame.

Date și analize în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `idle-cpu`, `idle-cpu-control` și `idle-cpu-confirm`. Fișierele `process-summary.json`, `phase-summary.json` și `idle-cpu-profile.tsv` păstrează măsurătorile folosite.

## MartySama — cache-ul modelelor de bază SpeedTree (2026-12-06)

Patru rulări pe copia de test au acoperit traseul A1 → B1 → C1 → A1 → B1 → C1 → A1. Prima pereche a rulat fără cache, apoi cu cache. A doua a inversat ordinea. Toate rulările au folosit același executabil de diagnostic și aceeași configurație după SHA-256, 1280×720 windowed, MSAA 0, `IMMEDIATE` confirmat de swap chain și un singur client. Timpul `GU.BG` este timpul scurs și exclude intrarea inițială și revenirea la poziția inițială la încheierea scriptului. CPU de proces pe frame stabil exclude primele 2 s după fiecare sosire. Valorile p95 `GU.BG` stabil exclud primele 5 s.

| Metrică | Prima pereche, fără → cu cache | Perechea inversată, fără → cu cache |
|---|---:|---:|
| Încărcări modele de bază | 70 → 21 | 71 → 23 |
| Timp cumulat pentru modelele încărcate | 869,08 → 273,78 ms | 870,28 → 292,16 ms |
| Cadre cu `GU.BG` ≥5 ms | 60 → 55 | 62 → 52 |
| `GU.BG` p99 | 8,19 → 6,84 ms | 8,09 → 5,68 ms |
| `GU.BG` maxim | 79,36 → 51,89 ms | 72,70 → 54,27 ms |
| `GU.BG` stabil p95 | 0,189 → 0,191 ms | 0,178 → 0,179 ms |
| CPU proces pe frame stabil | 4,16 → 4,69 ms | 5,06 → 5,05 ms |
| RAM privată maximă proces | 378,15 → 378,73 MiB | 387,49 → 388,86 MiB |
| VRAM dedicată maximă proces | 148,49 → 146,78 MiB | 159,38 → 155,13 MiB |

Cache-ul a redus reproductibil costul încărcării după warp. Creșterea CPU de proces în repaus din prima pereche nu s-a repetat în perechea inversată. Vârful contabilizat al cache-ului inactiv a fost de 10 modele, 15,92 MiB RAM și 12,51 MiB VRAM în ambele rulări, sub limitele de 32, 16 MiB și 24 MiB. Dimensiunile resurselor D3D și estimarea memoriei opace din SDK sunt contorizate separat de RAM privată și VRAM dedicată ale procesului. Testul acoperă cele trei hărți. Deconectarea în timpul unui warp, pierderea dispozitivului și un soak pe mai multe hărți rămân de verificat separat.

Date brute și analiză în `.network-sql-playtest/d3d-interval-ab-20261206/`, directoarele `cache-before`, `cache-after`, `cache-before-reverse`, `cache-after-reverse` și fișierele `cache-summary.json`, `cache-summary-reverse.json`.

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
# [OpenAI] 2026-12-07 — Heap-uri native și statistici DXGI

## Referințe la eliberarea texturilor de teren (2026-12-07)

Buildul izolat SHA-256 `9D48D905BC9E70A1DBB6B54190683DC84B1E9234D50C894E3527BCE7220642D1` a jurnalizat valoarea returnată de `Release()` în cele trei bucle de eliberare a măștilor din `CTerrain`. S-a folosit formatul original al măștilor, 1280×720, MSAA 0 și traseul A1–B1–C1–A1–B1–C1–A1. Traseul a ajuns la `DONE`, iar toate cele 129 eșantioane indică un client responsiv. Logul conține 675 apeluri observate în `RAW_DeallocateSplats`, toate cu valoarea returnată 0 la primul apel. Nu au apărut apeluri observate din celelalte două ramuri instrumentate. Adresele pot fi reutilizate, deci numărul de adrese unice nu reprezintă numărul de texturi create. Date în `.network-sql-playtest/marty-x64-20261207/terrain-release-refs/terrain-release-profile.tsv` și `events.log`.

Pentru aceste eliberări, contorul returnat nu indică alte referințe COM rămase după cedarea referinței terenului. Nu este identificată astfel o referință D3D care să păstreze aceste obiecte pe traseul testat. WPR urmărește alocările grafice de nivel inferior, iar asocierea lor individuală cu obiectele COM și momentul efectiv al eliberării în driver nu au fost stabilite. Codul original repetă `Release()` până la zero în trei locuri; dacă ar exista alte referințe valide, o astfel de buclă le-ar putea consuma fără a le deține. Proba nu a exercitat această condiție și nu dovedește o eroare în execuția măsurată. Jurnalizarea implică operații pe fișier și poate modifica timpii. Nu a fost aplicată o optimizare sau o modificare de producție.

## Măști alfa pentru teren în format A8 (2026-12-07)

Verificare suplimentară la aceeași poziție A1, cu capturi la 30 s, în directoarele `visual-rgba` și `visual-a8`. Camerele au avut unghiuri diferite, astfel imaginile nu permit comparație pixel cu pixel. Utilizatorul a confirmat că terenul arată acceptabil și a cerut să nu mai fixăm camera. Cele două curse au încheiat ruta cu două ture. La 70 s pe A1 inițial versus final, controlul avea aceleași 83 texturi alpha de teren (415 niveluri), aceleași buffere Granny rigide (109) și index (120), dar pool-ul Granny liber a crescut 110 → 159 buffere, 5.568.000 → 7.136.000 bytes. Acest pool păstrează buffere pentru reutilizare în `__FreeDeformVertexBuffer`; nu este dovadă de leak. Resursele active din manager au rămas 1.748, însă referințele au crescut 7.511 → 11.987. Probele UI anterioare au arătat ferestre vechi ținute de closure-uri și reducerea referințelor după GC, fără scădere vizibilă a Private Bytes. În A8, texturile alpha de teren rămân 83, pool-ul liber crește 111 → 155, iar referințele managerului 7.454 → 11.752. Setul de resurse active a fost 1.748 → 1.745, iar bufferele Granny rigide 109 → 107, prin urmare checkpointurile nu sunt perfect identice. Aceste contoare nu atribuie celor 97 alocări WPR un proprietar specific; alocările driverului sau referințele din afara inventarului nu sunt vizibile complet.

Același build x64 Release (`133D67F7BE2988D8CDAC7CAC5A31390A8281F78BDFD86AFB64F6424341AF2286`) a parcurs două ture A1–B1–C1–A1 în fiecare variantă, la 1280×720 și MSAA 0. La toate cele șapte checkpointuri, descriptorii confirmă aceleași 83 de măști cu 415 niveluri mip. Dimensiunea logică a măștilor scade de la 27,64 la 6,91 MiB (−20,73 MiB, −75%). Tabelul folosește mediana a patru eșantioane la fiecare checkpoint A1 după circa 70 s.

| Indicator (MiB) | Control inițial → final | A8 inițial → final | Diferență A8 la final |
|---|---:|---:|---:|
| Private Bytes | 412,00 → 463,60 | 394,44 → 448,93 | −14,67 |
| GPU dedicat | 118,56 → 126,87 | 98,31 → 112,29 | −14,58 |
| GPU committed | 145,90 → 168,60 | 126,63 → 153,11 | −15,49 |

Creșterea între început și final persistă în ambele variante. În A8 datele arată +54,49 MiB Private Bytes față de +51,60 MiB în control, iar GPU dedicat +13,98 MiB față de +8,31 MiB. O singură rulare per variantă lasă variația între rulări necunoscută. În repausul final, mediana a fost 61 FPS în ambele probe și aproximativ 2,01–2,02 ms de randare raportată. Echivalența vizuală și compatibilitatea pe alte adaptoare rămân de validat înainte de instalare. Date în `terrain-rgba-control/`, `terrain-a8-test/comparison.txt` și `analyze-terrain-a8.py` din directorul local al benchmarkului.

Am verificat șase evenimente ETW de alocare 256×256 în jurul secundei 223,14 și un eveniment 1024×1024 la secunda 222,68 din captura anterioară. Stack-urile ajung în D3D9 și în același fir NVIDIA, fără cadru din executabilul clientului, chiar folosind PDB-ul buildului capturat. Originea exactă a acestor alocări rămâne neatribuită. Fișierele extrase sunt `dxg-terrain-stacks.csv` și `dxg-target-stacks.csv` în directorul `wpr-gpu-route`.

În calea `CTerrain::AddTexture32`, formatul original A8R8G8B8 stochează masca în canalul alfa, iar RGB este zero. Căile HTP și STP folosesc alfa măștii pentru amestec și culoarea din etapa anterioară. Buildul experimental folosește un flag de diagnostic pentru a încerca `D3DFMT_A8` cu aceleași dimensiuni, usage și niveluri mip. Dacă `CreateTexture` refuză A8, revine la formatul original. Copierea păstrează valoarea fiecărui pixel și respectă pitch-ul raportat pentru fiecare mip. [Formatul A8 în Direct3D 9](https://learn.microsoft.com/en-us/windows/desktop/direct3d9/d3dformat).

**Traseu rulat în timpul unei capturi WPR GPU pornite de utilizator:** build diagnostic `C368EB3A6BA94D7F1ED0538787C8E9992F939EF7C831A7E264A8956E8E0A29EF`, aceleași setări și traseu cu două ture; 129 de eșantioane cu un client responsiv. Private Bytes, mediană, 410,744 → 459,844 MiB (+49,100); blocurile heap ocupate 190,128 → 205,947 MiB (+15,819); regiunile private committed 375,258 → 424,152 MiB (+48,895); categoria `PAGE_READWRITE | PAGE_WRITECOMBINE` 145,559 → 167,605 MiB (+22,047). În heap-ul principal, categoria 8–16 KiB a crescut cu 823 blocuri / 9,458 MiB. Totalurile se suprapun și nu se adună. Rezultate în `.network-sql-playtest/marty-x64-20261207/wpr-gpu-route/`.

Utilizatorul a salvat captura `gpu-trace.etl` din terminal administrativ. `xperf -a tracestats` indică durată 7:12, 0 evenimente și 0 buffere pierdute; fișierul are 4.038.066.176 bytes și cuprinde date la nivel de sistem. S-au extras evenimentele `Microsoft-Windows-DxgKrnl` de tip `AdapterAllocation`, `DeviceAllocation` și `TerminateAllocation` între 140 și 347 s de la începutul ETL; `analyze-wpr-allocations.py` filtrează PID 18748 și același `hDevice` pentru a include distrugerile executate pe firul System. Limitele comparației 217,0–345,6 s sunt estimate prin corelarea marcajelor clientului cu eșantioanele collectorului; precizia este de ordinul intervalului de eșantionare, nu sincronizare exactă.

În acel interval, `AdapterAllocation` a raportat 3.429 starturi / 215,008 MiB și 3.332 stopuri / 193,113 MiB: **net +97 alocări / +21,895 MiB dimensiune declarată**. Dintre alocările începute în interval, 2.524 au și stop asociat după identificatorul global, iar 905 nu au încă stop în interval; la 901 dintre acestea, `DeviceAllocation` raportează o adresă care cade într-o regiune `MEM_PRIVATE` cu `PAGE_READWRITE | PAGE_WRITECOMBINE` în snapshotul final. Aceasta confirmă o legătură între alocări grafice și acele regiuni, dar diferența de 21,895 MiB nu este identică prin definiție cu creșterea de 22,047 MiB din `VirtualQuery`; sunt indicatori diferiți și nu trebuie adunați.

Cele mai mari clase după diferența netă de evenimente sunt: 18 alocări cu descriptor format 21 (corespunzător `D3DFMT_A8R8G8B8`), 256×256, 393.216 bytes fiecare (+6,75 MiB); una cu format 21, 1024×1024, 5.636.096 bytes (+5,375 MiB); și 20 cu format 100 (`D3DFMT_VERTEXDATA`), 64×8, 131.072 bytes (+2,5 MiB). Descriptorii WDDM nu dovedesc singuri proprietarul de nivel înalt, poziția în VRAM sau un leak. De exemplu, inventarul D3D al texturilor alfa de teren are 83 pointere unice atât inițial, cât și final; asemănarea dimensiunii nu dovedește că alocările nete sunt teren. Diferența dintre DXGI `CurrentUsage` și contorul GPU Windows rămâne neexplicată. Analiza nu surprinde stackuri de alocare heap nativ și nu atribuie cele 823 blocuri 8–16 KiB.

Prima captură a folosit buildul izolat SHA-256 `E265DCB4C1841A42C6502EC2A95337815CB69BE2C1EFF99B4254D093F584755D`, 1280×720 windowed, MSAA 0, două ture A1–B1–C1–A1–B1–C1–A1; comparația folosește 70 s pe A1 inițial și final. `HeapWalk` rulează în proces asupra heap-urilor returnate de `GetProcessHeaps`, blocate individual pe durata parcurgerii, apoi scrie datele. Sunt instrumentate șase heap-uri; toate au fost parcurse cu succes, iar codul final 259 este `ERROR_NO_MORE_ITEMS`. Instrumentarea blochează temporar heap-ul, introduce overhead și nu capturează stackurile sau toate regiunile private. Datele sunt în `.network-sql-playtest/marty-x64-20261207/native-heap-dxgi/` și scriptul `analyze-native-heap-gpu.py`.

| Indicator | A1 inițial | A1 final | Diferență |
|---|---:|---:|---:|
| Private Bytes, mediană, MiB | 412,219 | 464,289 | +52,070 |
| Blocuri heap ocupate, MiB | 190,638 | 206,120 | +15,482 |
| Număr blocuri heap ocupate | 616.272 | 656.439 | +40.167 |
| Blocuri heap libere raportate, MiB | 9,301 | 18,817 | +9,516 |
| Contor Windows GPU dedicat, mediană, MiB | 119,629 | 128,262 | +8,633 |
| DXGI `CurrentUsage` local, MiB | 118,188 | 96,762 | −21,426 |
| DXGI `CurrentUsage` non-local, MiB | 8,289 | 10,676 | +2,387 |

În heap-ul principal, categoria de blocuri cu `cbData` între 8.192 și 16.383 bytes a crescut cu 821 blocuri și 9,432 MiB; nu avem stackurile pentru a determina cine le-a alocat sau dacă sunt leak. Restul diferenței de Private Bytes nu poate fi atribuit prin scăderea simplă a mărimilor `HeapWalk`: contabilizarea blocurilor, regiunilor libere, alocărilor private și a driverului poate fi diferită sau suprapusă. Valorile de memorie ale procesului sunt mediane din 3, respectiv 2 eșantioane la ±3 s; heap-ul este un snapshot.

DXGI a identificat adaptorul device-ului D3D prin LUID și a raportat cu succes consumul procesului pentru segmentele local/non-local. Contorul Windows și DXGI nu coincid la final; eșantionarea și semantica lor diferă posibil, iar cauza discrepanței nu a fost stabilită. Valorile nu se însumează și nici nu arată cât este alocat intern de driver. [Documentația Microsoft pentru DXGI CurrentUsage](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/ns-dxgi1_4-dxgi_query_video_memory_info). WPR GPU nu a fost pornit: procesul Codex din afara sandbox-ului rulează cu token Medium, iar grupul Administrators este `deny only`. Nu există captură ETW în această probă.

**Repetare cu `VirtualQuery`:** build diagnostic SHA-256 `C368EB3A6BA94D7F1ED0538787C8E9992F939EF7C831A7E264A8956E8E0A29EF`; aceleași setări, traseu și checkpointuri; date în `.network-sql-playtest/marty-x64-20261207/native-regions-dxgi/`. Toate cele 129 eșantioane au avut un client responsiv. Private Bytes a fost 415,584 → 465,406 MiB (+49,822); blocurile ocupate raportate de heap 190,560 → 205,839 MiB (+15,279). În ambele probe categoria 8.192–16.383 bytes a crescut cu exact 821 blocuri și 9,432 MiB; aceasta indică un mecanism repetabil, dar nu stabilește sursa alocării.

Suma regiunilor `MEM_PRIVATE`/`MEM_COMMIT` din `VirtualQuery` a fost 380,074 → 429,742 MiB (+49,668). Gruparea după adresa bazei de rezervare arată 42,391 MiB în baze prezente numai la final, 1,082 MiB în baze prezente numai inițial și +8,359 MiB net în bazele prezente la ambele momente. Reutilizarea adreselor și diferența dintre rezervare și ownership fac gruparea indicativă, nu o urmă de alocări; valorile nu se adună la heap sau Private Bytes.

După protecția paginilor, categoria `PAGE_READWRITE | PAGE_WRITECOMBINE` (0x404) a crescut 149,230 → 171,812 MiB (+22,582), iar `PAGE_READWRITE` (0x4) 227,824 → 254,543 MiB (+26,719). Write-combining este un indiciu de utilizare legată de dispozitive, dar protecția nu identifică alocatorul, procesul de driver sau VRAM-ul fizic. [Microsoft: memory protection constants](https://learn.microsoft.com/en-us/windows/win32/memory/memory-protection-constants). Contorul Windows GPU dedicat a fost 122,723 → 130,691 MiB, iar DXGI local 121,250 → 105,211 MiB; discrepanța este din nou prezentă și rămâne neexplicată. Capturile nu identifică alocările interne ale driverului.

# [OpenAI] 2026-12-07 — Buffere generale, modele Granny și contoare GPU

## [OpenAI] Audio și ferestre UI în timpul teleportărilor (2026-12-07)

Două probe izolate Release x64, același executabil instrumentat SHA-256 `1962E72BF223D369F35C95586BC334DA524167203663BC9047F3F5E0F16C8AAF`, 1280×720 windowed, MSAA 0, `MUSIC_VOLUME 0.000`. Traseul A1–B1–C1–A1–B1–C1–A1 a inclus 75 s pe A1 inițial și 115 s pe A1 final. Capturi la A1 inițial 10/30/70 s, revenirea intermediară 5 s și A1 final 10/30/70/110 s. La 72 s pe A1 final a fost apelat explicit `gc.collect()` exclusiv în proba de diagnostic; checkpointul 110 s este la circa 38 s după GC. Fiecare probă a terminat traseul, cu un singur client și toate eșantioanele marcate responsive. Scriptul de măsură și datele sunt în `.network-sql-playtest/marty-x64-20261207/audio-ui-normal/` și `audio-ui-details/`; analiza este `analyze-audio-ui.py`.

**Proba normală:** cache-ul audio al fișierelor a fost 4.288.257 bytes / 5 fișiere la A1 inițial/70 s și 4.444.013 bytes / 8 fișiere la A1 final/70 s: +155.756 bytes, aproximativ 0,149 MiB. Trei fișiere BGM însumau 3,889 MiB în ambele momente, inclusiv `enter_the_east.mp3` de 3.289.237 bytes. Aceasta era în cache și slotul era raportat ca redând, deși volumul era zero; `characterselect.mp3` avea slot inițializat dar nu reda. Creșterea audio a fost formată din trei sunete de cal. După GC cache-ul a rămas 4.444.013 bytes. Contorul măsoară bytes din vectorii cache, nu heap-ul decodoarelor sau memoria audio totală; nu dovedește câtă memorie ar fi recuperată prin streaming.

| Indicator | A1 inițial 70 s | A1 final 70 s, înainte GC | A1 final 110 s, după GC |
|---|---:|---:|---:|
| `CharacterWindow` urmărite GC | 2 | 8 | 1 |
| `ui.ImageBox` urmărite GC | 394 | 874 | 314 |
| `ui.TextLine` urmărite GC | 576 | 906 | 521 |
| Referințe din snapshot `CResourceManager` | 7.593 | 12.155 | 9.373 |
| Dintre acestea, căi UI | 3.505 | 7.599 | 5.321 |
| Private Bytes, MiB | 414,432 | 464,736 | 464,770 |
| GPU dedicat, MiB | 118,766 | 126,598 | 126,598 |

GC a raportat 4.334 obiecte colectate; reducerea numărului de obiecte și referințe este observată, dar RAM-ul privat și GPU dedicat nu au scăzut vizibil după GC în această probă. Valorile de memorie sunt mediane din câte 4 eșantioane ±3 s; nu izolează modificări mai mici ori efecte pe alte trasee. Referințele numără valori din inventarul managerului, nu memoria în MiB. `gc.get_referrers` include referințe temporare create de instrumentare, așadar tipurile lor sunt indicii, nu contoare exacte de ownership.

**Proba cu detalii deschise:** `CharacterWindow` și fereastra de detalii au fost deschise intenționat pe prima hartă, înainte de teleportări. La checkpointul inițial și la A1 final/70 s, o fereastră de caracter avea `chDetailsWnd`, iar `gc.get_referrers` includea o referință directă `uiCharacterDetails.CharacterDetailsUI` către o fereastră de caracter; numărul de ferestre de caracter era 2 → 8. După GC (5.069 obiecte colectate) și așteptare, contorul a revenit la o fereastră de caracter, fără `chDetailsWnd` și fără referința respectivă. Referințele la resurse UI au fost 3.716 → 7.406 → 3.860. Private Bytes a fost 413,492 → 468,412 → 468,422 MiB; GPU dedicat 119,234 → 132,766 → 132,766 MiB. Mediane din 3, 4 și 3 eșantioane, respectiv.

Această a doua probă este exploratorie: după deschiderea ferestrei jurnalul a raportat `RecursionError: Stack overflow` și `lost sys.stderr`, fără stack util; relația cauzală nu a fost stabilită, iar erori ulterioare pot să nu fi fost vizibile pe stderr. Clientul a rămas responsiv și toate checkpointurile au fost atinse. Numele modulului clasei de detalii la runtime este `uiCharacterDetails`, diferit ca majuscule de filtrul direct din instrumentare; prezența raportată se bazează pe atributul părintelui și pe tipul referinței, nu pe un contor complet independent al tuturor instanțelor de detalii. Nu se poate concluziona din această probă cât RAM sau VRAM ocupă fereastra ori dacă eroarea apare în utilizare normală. Nu a fost aplicat un fix de producție.

Test izolat MartySama x64, 1280×720, MSAA 0, două ture A1–B1–C1–A1, cu același client și câte 75 s pe A1 inițial și final. Snapshoturile sunt la 10, 30 și 70 s; memoria de mai jos reprezintă mediana eșantioanelor din intervalul ±3 s în jurul momentului de 70 s (2 eșantioane inițial, 4 final). Clientul a rămas responsive, iar traseul s-a încheiat. Buildul instrumentat introduce un registru de buffere și are overhead propriu; nu este buildul instalat. Fișiere: `.network-sql-playtest/marty-x64-20261207/granny-buffer-runtime/` și `analyze-granny-runtime.py`.

| Indicator | A1 inițial | A1 final | Diferență |
|---|---:|---:|---:|
| Private Bytes | 408,686 MiB | 454,473 MiB | +45,787 MiB |
| Working Set | 291,928 MiB | 327,215 MiB | +35,287 MiB |
| GPU Dedicated Usage | 118,754 MiB | 121,414 MiB | +2,660 MiB |
| GPU Shared Usage | 7,840 MiB | 11,312 MiB | +3,472 MiB |
| GPU Total Committed | 146,465 MiB | 163,461 MiB | +16,996 MiB |

Contoarele GPU sunt indicatori diferiți și nu trebuie adunate ori atribuite integral driverului. La 10 s după revenirea finală, valorile au fost mai mari (479,691 MiB Private Bytes și 138,180 MiB GPU dedicat), deci timpul de stabilizare contează.

**Repetare cu inventarul pool-ului Granny.** Build diagnostic SHA-256 `73566B07D6216FA186B8DD856D2FFC202A5D719EE43AE72C177A4861FB3C6709`, aceleași setări și traseu, captură completă în `.network-sql-playtest/marty-x64-20261207/granny-pool-runtime/`. La A1/70 s, pool-ul liber de deformare are 111 buffere / 5.600.000 bytes (5,34 MiB) inițial și 181 / 7.840.000 bytes (7,48 MiB) final: +70 buffere de 32.000 bytes, +2,14 MiB logic. La revenirea intermediară A1/5 s avea 182 / 7.872.000 bytes. Sunt buffere păstrate pentru reutilizare de `__FreeDeformVertexBuffer` în `EterGrnLib/LODController.cpp`, fără plafon de număr per clasă în codul inspectat; pool-ul este distrus la închiderea aplicației. Nu este suficient pentru a declara leak sau a justifica o modificare fără testarea efectelor asupra performanței. Pool-ul se suprapune cu registrul de wrapper, nu se însumează cu acesta; registrul total arată +61 buffere net, în timp ce numărul liber a crescut cu 70, deoarece inventarul celor ocupate se schimbă și el. Nu se poate reconstitui proveniența exactă a fiecărui pointer doar din aceste snapshoturi.

În această repetare Private Bytes au fost 413,506 → 464,191 MiB (+50,685 MiB), GPU dedicat 118,762 → 126,969 MiB (+8,207 MiB), shared 8,590 → 9,883 MiB (+1,293 MiB), GPU committed 146,473 → 168,977 MiB (+22,504 MiB). La 10 s după revenire Private Bytes era 489,340 MiB și GPU dedicat 143,562 MiB. Mediane și limite identice cu prima probă: 2 eșantioane inițiale, 4 finale; variația între curse împiedică echivalarea diferențelor logice D3D cu diferențele de memorie fizică.

Inventarul wrapperelor urmărește referințele proprii `CGraphicVertexBuffer` și `CGraphicIndexBuffer`: vertex 984 / 16,026 MiB inițial, 1.045 / 17,8876 MiB final; index 122 / 0,4664 MiB la ambele momente. Diferența este de 61 descriptori vertex de câte 32.000 octeți, adică 1,8616 MiB logic. Bufferele fixe Granny identificate în ResourceManager sunt identice ca descriptori: 107 vertex / 3,2704 MiB și 118 index / 0,4605 MiB. Aceleași nume de resurse și aceleași contoare: 881 fișiere, 123 modele, 763 motions, 124 meshes. Bufferele Granny și de teren se suprapun cu registrul wrapperelor: categoriile nu se însumează.

Descrierile D3D indică dimensiuni logice, nu consumul fizic exact de RAM/VRAM; registrul nu include toate obiectele D3D, memoria internă Granny, instanțele/posele sau alocările interne ale driverului. Nu s-a demonstrat că diferența rămasă este un leak sau că aparține driverului. WPR nu era pornit; încercarea de pornire a profilului GPU a eșuat cu `0xc5585011` (politica de profilare a performanței sistemului), deci nu există un ETW care să atribuie alocările driverului. Fără o captură privilegiată și un instrument de analiză adecvat, nu se poate determina câți MiB sunt efectiv alocați intern de driver.

