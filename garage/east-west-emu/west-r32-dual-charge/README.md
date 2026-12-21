# WEST R32 — deux cœurs / charge simultanée
21/12/2026 · Garage isolé · parent R31 e99207ddde74dceebf669567721a10910cd50eac
**PASS témoin diagnostic double cœur, NO-GO intégration produit.** Voir CODEX.md, JIANT-ETUDE.md, CARNET.md et proofs/. Aucun changement de BLOK, de geste, de son, de pilote USB amont ou de branche produit. Pas de flash.

## Périmètre
Copie exacte du témoin R31 (R31-INPUTS.sha256, références R31/R15). SDK coop USB diagnostic, CPU2 activé via API SDK documentée. CPU0 EAST historique + FLY R09 + consommation SRC synthétique 48k; CPU2 Ring/Multi/Pulse stress isolé; stockage RAM 4 lecteurs et REC, LCD temporisé, GLO fixture en boucle main. FX calculés mais non sommés dans le out/REC du témoin. Le vrai propriétaire WEST 0036 manque; garde double native restée bloquée. Pas de test USB physique, ni WEST complet, ni KIT/morph véritable.
La copie sauvegarde état et entrée des FX à pool nul avant dispatch; attend la jointure; au cookie invalide restaure/rend une fois sur CPU0 puis désactive CPU2. Pas de changement des kernels. Pas de délai artificiel d'un bloc wet/dry, de réduction de voix ni de qualité.

## Résultats
Tous les temps en ticks 24 MHz rapportés à un bloc de 256 à 44117,647 Hz (5802,667 us). CPU lissé SDK en régime actif, pas une mesure de CPU total.
| 12 s JIT | R31 | R32 série | R32 dual |
|---|---:|---:|---:|
| CPU audio lissé | 68% | 69% | 43% |
| Pic callback us | 4325,625 | 4325,750 | 2850,167 |
| RAM linker code+data/bss+pool B | 236464 | 241172 | 241188 |
| Blocs lecteurs vides | 18 | 18 | 0 |
| Pressions critiques | 29 | 29 | 0 |
| REC en attente B | 1760256 | 1760256 | 0 |
| LCD groupes | 504 | 497 | 648 |

R32 dual: 1927 jobs acceptés/terminés, 0 repli; 493312 Q23 exacts, min queue 2048; REC 1973248 B exact. CPU2 max job 34711 ticks, submit 176, wait 53, join 646; watermark pile 372 B sur réserve 2816 B. RAM +4724 B vs R31 (+16 vs série R32). Les pics sont ceux du modèle émulé.

**Interpréteur strict (4 s) :** série 122%, 182223 ticks pic (7592,625 us), 264 xruns SDK & 259 demi-tampons manqués, 264 blocs actifs; dual 71%, 110042 ticks pic (4585,083 us), 0 xrun et 0 demi-tampon manqué, 529 blocs actifs, 541696 B REC exact et sans attente. Les populations diffèrent car le témoin série décroche. Strict n'est pas le JIT; aucune extrapolation physique. Essai strict long à faire.

**Long JIT (3×64 s dont 59,419 s actifs chacun)** : nominal + stockage suspendu artificiellement 180ms par période 3000ms, phase 900/1337. Chaque fois, 10240 blocs, 2621440 Q23 exacts, 10485760 B de REC exact (FNV484013653), aucun trou, pression critique, xrun, starvation, fallback, perte ou attente finale. 30720 jobs CPU2, 30 Mio capturés au total. Pic 68404 ticks pour les trois; RAM 241188 nominal /241204 stress. Pression lecteur min. 4608/4864 frames restantes après lecture (vs 12544 nominal); queue descend à 256 pendant la fin finie. LCD groupes actifs 3417/3418/3418. FLY et EAST empreintes égales. CPU lissé final = 0 après STOP, non comparable aux 12 s. Oracle natif série indépendant: FNV3739238391 (5242880 floats FX) égal pour les 3 cas; préfixe 128 blocs FNV941467544 pour tous les 8 cas incl fautes/oracle, pas comparaison exhaustive octet à octet des FX. GLO observe plus de blocs mais ne constitue pas de file événements fiable.

**Repli, deux refus explicites :** cookie invalidé après 97e job, restauration + recalcul, 96 réussites puis 1 repli; 16 trous lecteurs /26 critiques /1658880 B REC pending. Flaky CPU2 émulé 1e-5, seed42: 25 misreads dont 24 rejetées, job CPU2 jamais accepté, 15 trous/29 critiques/1759232 B pending. Les deux refusés malgré absence de xrun SDK en JIT. Watchdog SDK 8ms > 5,803ms. Une corruption silencieuse du résultat qui respecte le cookie n'est pas détectée à coup sûr. Prévoir mécanisme admission/repli fiable sur plusieurs FM1; aucune désactivation cachée de BLOK.

**No-regression :** relecture R30 donneurs authentiques sur Linux : 12/12 SHA des 4 masters, 696/696 routes par run, 19940 frames indépendantes, 5 transitions saut 0 PCM, SRC partitions identiques, 0 clip. E/F, D2 et N2 restent référence, pas de nouvel essai produit E/F ni anti-clic P2/R38 ni gestes, pas de nouvelle APK.

## Reproduction
1. Reconstruire R31 (README, CODEX, pins référencés) et R15 dans R15_ROOT ; le dossier BASE est le witness R31 avant build. Vérifier `(cd "$BASE"; sha256sum -c /chemin/R31-INPUTS.sha256)`. Tests sur copies. Dépendances non redistribuées.
2. Dossiers neufs sous OUT, puis `bash run.sh "$R15_ROOT" "$BASE" "$OUT/serial" 0 12000` et idem dual mode 1, fault mode 2. Longs : mode 1 64000 10240 0 900 ; puis mode 1 64000 10240 180 900 et 180 1337. Oracle: mode 0 64000 10240 0 900 1. Créer chaque dossier avant; ne pas mélanger configurations.
3. Flaky : utiliser binaire dual avec `--flaky-core1 0.00001 --seed 42 --mhz 240 --bench 12000`. Strict : mêmes binaires série/dual, `FM1_STRICT=1`, durée 4000, autres variables de run.sh conservées. Copier build.log du binaire utilisé dans les dossiers de mesure. Appeler verify.py (refus voulu pour profils en faute) puis inspect32.py. Oracle-only : inspect32.py --oracle.
4. `python3 verify-matrix.py "$OUT" matrix.csv` ; vérifier preuves strict séparément. Log R30 dans proofs/masters-replay.log; lancer R30 run.sh suivant le README du parent.
5. Lire CODEX.md avant toute intégration. RAM linker ne prouve pas la marge heap/stack réelle. Pas de firmware à installer.
