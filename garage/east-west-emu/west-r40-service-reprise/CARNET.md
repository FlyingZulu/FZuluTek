# Carnet R40 — WEST 22 décembre 2026
Accord utilisateur « Continue optimisations ». Registre ouverture 49db2ef2c24103f81783f914e68d99a885e249ae, point 319fd2adeb4bd3463c1a6bf5375945ec6cc58e7b. Parent Garage R39 épinglé, aucune modification hors témoin. R39 pins vérifiés, diff source ne touche que app.c ; aucune modification DSP, cadence, taille ring, garde, SDK, port ou UI produit. SDK embarqué à 240 MHz, emu strict/JIT ; tests physiques et APK non effectués. Pas de nouveau geste validé. 
## Tests courts, 1800 blocs/12 s strict
Toutes les variantes terminées : données exactes à la référence indépendante R37, 1 843 200 octets REC, 460 800 Q23 SRC, 502 200 sorties Modal, 1800 jobs et zéro trou/xrun/erreur, sauf alertes de marge listées. Trace instrumentée séparée, RAM +28 B (non admise). RAM tous candidats non tracés 262456 B, pile CPU2 380 B.
| Mode/phase/blackout | réserve min frames | WARN | pic ticks24 | dessins écran total | polls GLO |
|---|---:|---:|---:|---:|---:|
| R39 512 phase2100/240 |1792|14|111785|543|582|
| R40 borné512 s2 phase2100/240 |1792|3|111861|526|512|
| R40 borné1024 s2 phase2100/240 |2048|1|111822|525|523|
| R40 borné2048 s2 phase2100/240 |2304|0|111836|526|523|
| R40 borné2048 s2 phase1337/240 |2304|0|111830|519|528|
| R40 borné2048 s2 phase900/240 |2048|2|111784|524|525|
| R40 borné2048 s2 phase900/180 |4864|0|111817|523|514|
| R40 budget3072 phase2100/240 |1792|3|111716|554|583|
| R40 budget6144 phase2100/240 |2304|0|111666|547|574|
| R40 budget6144 phase1337/240 |2304|0|111701|539|560|
| R40 budget6144 phase900/240 |2048|3|111696|541|556|
| R40 budget6144 phase900/180 |4352|0|111709|542|556|
| R38 1024 phase900/180 |4096|0|112152|483|472|
La phase2100 R40 budget6144 réduit le pic de 119 ticks24 vs R39 2100 (~4,96µs), réserve +512 (+28,57%), dessins +4, polls -8. Borné2048 +51 ticks, dessins -17/polls -59. R40 budget6144 à 180ms comparé R38 même court 900 : pic -443 (~18,46µs), réserve +256, dessins +59, polls +84 (polls ≠ ACK). Borné2048 même porte : pic -335 (~13,96µs), réserve +768, dessins +40, polls +42. Pas de régression de données, mais pas de qualification 240ms générale. Slice4 borné2048 3 WARN/1792, early1024-s1 0 WARN/2304 mais 503 dessins/479 polls et non requalifié autres phases. Prestrip512 3 WARN/1792 ; fixed512 s1 2 WARN/1792. 
Trace instrumentée phase2100 min bloc243 à phase2334, lecteur2, REC min1920 ; 3 WARN ; champs resume/firstwarnphase non raccordés dans le code effectivement compilé, zéros inutilisables, ne pas les transformer en mesures. Échec de génération initial par assertion occurrences 10 vs11, corrigé avant build. 
## Hôte
O2 et ASAN/UBSAN sans erreur : quantum 40560 sélections, 620 clamps, 785020416 octets exacts et 307314 interleavings par build ; modèles C de SPSC, pas la vraie mémoire cible multicœur, pas I/O. Budget 3072/6144 : 355576 cas exhaustifs, 761088 transferts et 29198 wraps par build, deux occasions SRC dans tous les cas testés. Gardes et seuil inchangés.
## Raccord FLY / propriétaire
Lecture du witness : zulu_fly.h R08 et bench.c appelle zf_process à 6 positions synthétiques. Pas de double WAIT ni scout R10 du contrat R18 PASSATION-R39, pas de fusion R18. Revue Audio Clean R02 et veille de la Bibliothèque, aucune baisse densité ni SDK/ATEK intégré. Vrai WEST 0036 non repéré dans arbres app/app-zulutek de main 5510f69e77034582597427616c0ea795748644ee ; ne pas prétendre avoir prouvé l'absence sur toutes branches. 
## Longs JIT et état intermédiaire
Les deux témoins R40 borné2048 s2 64s JIT : 10 240 jobs, REC 10 485 760 B, SRC 2 621 440, Modal 2 856 960, empreintes indépendantes R38 exactes, 0 WARN/CRIT/frontière/erreur. Phase2100/240 : 66323 ticks/min2304, 3651 dessins, 10150 polls ; phase900/180 : 66318 ticks/min5120, 3656 dessins, 10177 polls. Une demi-trame supplémentaire après arrêt du témoin phase2100 (64005ms) n'affecte ni les comptes actifs ni les données. Strict long apparié en cours au checkpoint ; aucune qualification longue stricte supposée. `incomplete.csv` indique état au moment de la collecte. Les deux binaires JIT copiés des dossiers strict, FWSC et ELF SHA vérifiables.

## 64 s phase2100 / 240 ms strict : terminé
R40 borné2048 s2 phase2100/240 : **PASS DIAGNOSTIC**. 10240 blocs/jobs, 10 MiB REC, 2621440 SRC, 2856960 Modal ; mêmes ELF/FWSC SHA strict/JIT et FNV indépendantes R38 (REC 484013653 ; SRC 694287259 ; Modal 1545617506/état480591872 ; FX 3739238391). 0 WARN, 0 CRIT, 0 xrun, trou, sous-alimentation, refus ou erreur. Reserve min2304, SRC min256 en fin de production totale. Pic111871 ticks24 (80,33 %), RAM262456 B, pile CPU2 380 B, verrou SDK3µs. LCD2963 total/2734 actifs, polling GLO2958 (non ACK). Intervalle entre appels média max5850154 ticks (~243,76 ms), lecteur5120 B, watermark REC43008 B. Temps mur586,37 s, non DSP. R39 long précédent phase900/240 refus40 WARN, mais **phases différentes** : pas comparaison appariée de 40→0 ; amélioration appariée phase2100 courte 14→0 WARN et phase2100 longue maintenant sans alertes. Pas de généralisation, phase900 courte reste refus 2 WARN, même budget6144 3. 

## 64 s phase900 / 180 ms strict : terminé
R40 borné2048 s2 phase900/180 : **PASS DIAGNOSTIC**. Même ELF/FWSC que JIT ; 10240 jobs et 10 MiB REC, 2621440 SRC, 2856960 Modal exacts. Zéro WARN/CRIT/erreur/xrun/trou/refus. Pic111846 ticks24 (80,31 %) vs R38 112279 (80,62 %) : -433 ticks/-18,04µs au pic. Réserve4864 vs4096 (+768/+18,75 %), lecteur10240 vs8704 B, watermark REC31744 vs35840 B. LCD2970 vs2730 (+8,79 %), polls2938 vs2680 (+9,63 %) mais pas ACK ; vs R39 long 180, LCD −98/polls −355 et pic +41 ticks, réserve +1024. RAM262456 B, pile CPU2 380 B, SDK lock3µs (R38 court2µs, long non disponible), SRC min256 à fin de production. Temps mur497,18s non DSP. Le candidat 180 améliore la marge R38 longue sur cette phase, et pont 12s même phase, mais R40 n'a pas rejoué toutes les autres phases à 180 ni propriétaire réel, donc aucune promotion. 
## Décision de clôture
GO Garage pour R40 borné2048 180ms (phase900 courte et longue) et 240ms phase2100 (courte et longue), phase1337 courte ; NO-GO firmware, 240ms phase900 courte : 2 WARN. Budget6144 bon candidat court notamment phase2100 et 180, pas qualifié long. Strict/JIT 4 longs terminés avec données exactes, 40 MiB REC et 10 485 760 SRC, 11 427 840 Modal au total, 0 WARN/CRIT/trou/erreur. Toutes les portes mesurées auditées ; seul refus de génération non exécuté dans incomplete.csv. Ne pas déduire une garantie USB d'une fixture RAM. R38 demeure référence ; R40 amélioration ciblée à poursuivre phase900, vrai propriétaire et IRQ/LCD/ACK. Aucun son validé, interface, port, moteur, SDK ou référence produit modifié ; aucune APK/flash, rien à tester sur Redmi. Notion miroir à synchroniser selon Registre.
