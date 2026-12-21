# WEST R36 — robustesse Fast4 et répartition Modal compensée
22 décembre 2026 Europe/Paris. Parent R35 e1ad600ed34a3d518613f216ab7921a606f79c28.
**PASS ciblés en émulation, NO-GO intégration produit.** Aucune modification du moteur, SDK, BLOK, port, commande, son, cadence ou fréquence, aucun flash/APK. Ne pas fusionner.

## Filiation et limites
Registre, fiche, passation, santé/journal consultés; R35 Fast4 (phase 900/180ms) est la référence diagnostic. FLY R13 non admis, EAST/FLY inchangés ; pas de doublon chantier.
BOOST R15 local-precise, carnet du fichier Library BOOST-R15-WEST-Carnet-Codex-2026-12-22.md lu R35, archive BOOST-R15-WEST-Banc-Soft-Double-2026-12-22.zip et bench local vérifiés par MANIFEST.sha256 (proofs/boost-r15-manifest-check.log). Les cinq fichiers du candidat ont été régénérés à partir des 34 donneurs historiques et comparés octet à octet aux fichiers générés du banc local-precise ; COMPENSATED-PINS.sha256. Le banc original préservait 12 SHA et huit scènes, mais refus de charge simultanée 240MHz; R36 ne requalifie pas ces masters ni le vrai 0036. Aucun donneur ni binaire distribué.
Deux familles de bancs séparées :
- Stockage : vraie copie du témoin R35 fast4, SDK coop exact, CPU0 EAST historique/FLY R09/SRC synthétique, CPU2 Ring/Multi/Pulse à pool nul non sommés, LCD, GLO polling, stockage RAM 4 lecteurs/REC DRY. Changer UNIQUEMENT phase/durée blackout mémoire. Pas vrai USB, full WEST/Looper/FX wet propriétaires. 240MHz émulés, 256/44117,647 Hz, période 139264 ticks24 = 5802,667us; 10240 blocs >=59s actifs + STOP/drain, 64s simulées.
- Modal : vrai fragment statique strike/modal() du générateur local-precise (PRECISE_MODAL, MODAL_PRECALC, PRECISE_SINE et tables originales) en référence, fonctions per-lane compensées indépendantes de la sonde, pas un moteur WEST. Nouveau app minimal silencieux, 240MHz JIT/strict, appels réels SDK plat_cpu2_run/wait/sync dans app_render. Les runs alternent référence et split sur deux callbacks SEPARÉS, l'horloge du calcul série et split n'inclut ni construction contrôles ni vérification oracle, mesures de ces postes séparées. Pas de garde CRC production ni stockage/EAST/FX concurrent dans cette sonde, aucune promesse globale. Contrôles synthétiques pré-générés, reset note à chaque 4e bloc. CPU2 ne modifie que son job privé; vecteur de contrôles lu immuable, métadonnées/epoch/complete/core vérifiés après join, deux buffers distincts. Si non joint ou refus : arrêt sticky test sans relire/réutiliser job, aucune tentative de replay. Wait SDK 8ms > bloc; aucune preuve WCET/matériel. 
## Stockage Fast4
| Strict 64s, phase/durée ms | Pic ticks | Réserve min frames | Alertes/crit./trous | REC octets | Verdict |
|---|---:|---:|---:|---:|---|
| R35 900/180 | 114353 | 4096 | 0/0/0 | 10485760 | PASS |
| R36 1337/180 | 114322 | 3840 | 0/0/0 | 10485760 | PASS |
| R36 2100/180 | 114322 | 4096 | 0/0/0 | 10485760 | PASS |
| R36 900/240 | 114353 | 1280 | 71/0/0 | 10485760 | REFUS marge (données exactes) |
Les 3 nouveaux longs : 30720 jobs CPU2 acceptés, 30 Mio REC DRY avec FNV484013653 chacun, FX FNV3739238391, Q23 2621440 produits/consommés FNV694287259, FLY/EAST dry/wet/control empreintes R32 égales, aucun trou/xrun/starvation/repli/attente finale. Comparaison empreintes/compteurs, pas chaque mot wet. RAM tous 246404 B. 180ms autres phases PASS ; 240ms plus sévère passe données mais seuil warning 2205 frames franchi 71 fois (1280=29ms nominal, crit 882 jamais franchi) : NON ADMIS réserve. Ne pas modifier seuils ni augmenter ring pour masquer problème. 12s JIT même FNV de préfixe et même pic 72633 ticks sur chaque, aucun warning (severest min2304). 
## Modal : matrice 1/5…5/1, chunks 16/32/64/128
O2 et ASan/UBSan hôte (LSan désactivé): 28800 floats exacts, 2880 états lanes bit-exacts, 480 jobs fake core séquentiel ; pas mesure temporelle hôte. JIT et strict natifs 16s, chaque 40 cas x12, 28800 floats et 2880 états contrôlés, 480 jobs CPU2 (plat_core=1), 960 callbacks de test, zéro erreur/abort/starved. RAM linker 41940 B = 3668 ram_text +30588 B data/bss +7684 B pool, ceci inclut app silencieuse + SDK et sonde; job 5256 B, buffers autres 4216 B et référence 464 B; pas addition à WEST. Meilleur partage 3+3, termes CPU2 individuels puis addition compensée dans l'ordre original 0..5. Pas somme partielle CPU2 réassociée.
| Modal excité, 128 frames | Série pic ticks | 3+3 pic ticks | Gain |
|---|---:|---:|---:|
| JIT | 25216 (1050,67us) | 15785 (657,71us) | 37,4% |
| strict | 34481 (1436,71us) | 22324 (930,17us) | 35,3% |
Mesures calcul sans vérification, mais inclut soumission/jointure et réduction exacte ; max checker strict sur la ligne 3+3 dans JSON. Worker concurrent ne pas additionner CPU2 et CPU0. En strict déséquilibré 1/5 ou 5/1 pas gain intéressant; 2/4 et 4/2 intermédiaires. Ne pas prétendre que le moteur complet gagne 35%.
## Modal : bloc de 279 frames et réduction de RAM
Sonde bloc 3/3, mesure le travail couvrant 279 frames (lot historique R15 48k), 5 tailles de chunk 16/32/64/128/279, libre et excité, 12 répétitions ; 279 n'est pas le nombre de frames audio de la callback SDK (256). 33480 floats exacts, 720 états lanes exacts aux frontières de bloc, 864 jobs indépendants, 240 callbacks test, JIT et strict 4s exacts. Hôte O2/SAN même preuve. Coût complet du sous-calcul Modal, pas DSP WEST. Contrôles générés avant chaque référence de test.
| Strict excité, 279 frames | Série pic ticks | 3+3 pic ticks | Pic job CPU2 ticks |
|---|---:|---:|---:|
| 16 | 75227 | 48104 | 2452 |
| 32 | 75085 | 47602 | 4901 |
| 64 | 75094 | 47505 | 9890 |
| 128 | 75012 | 47408 | 19812 |
| 279 | 75013 | 47344 | 43155 |
Chunk64 garde 5 jointures incluant dernier lot 23 frames ; 47505 vs 47344 ticks (~6,71us de différence dans ces scènes distinctes), durée de job max 412us vs 1798us ; toiles d'entrée et sorties locales sans retarder son. N=279 matrix RAM 45860 B, job 6788 B, autres buffers 9000 B, référence 464 B. Fixer la capacité à 64 économise 215*(3*8+8)=6880 B de buffers (termes et subtotal), plus 640 B de traces de moins (2 cas vs10) ; à vérifier via build paired. Le contrôle 64 fixe réduit les jobs indivisibles, mais formule join SDK inchangée; aucune garantie 8ms. 

### Fix64 apparié
Capacité réellement fixée à 64 dans un ELF séparé. Premier contrôle non apparié conservé (ci0/1 vs ci4/5 de la matrice, ne pas comparer sans réserve). Version paired : mêmes générateurs/scènes que ci4/5 du bloc279, contrôle O2/SAN et 4s JIT/strict, 6696 floats bit-exacts, 144 états lanes, 120 jobs CPU2 et 48 callbacks de test, aucune erreur/starvation. Strict excité : 75198 ticks série (3133,25us) contre 47425 ticks dual (1976,04us, −36,93%), max worker seul 9928 ticks=413,67us, 5 jointures sur lot de 279. Pic dual dans matrice64 47505 ticks (1979,38us) ; changement de layout influence le modèle de timings, comparaison appariée de scénario, pas WCET. Diagnostic dual y compris comparaison finale 52587 ticks (~2191,13us) hors wrapper Zéro/LCD. Aucun gain du full WEST déduit.
| RAM linker et buffers | Matrice 279 | Fix64 apparié | Delta |
|---|---:|---:|---:|
| RAM totale app/SDK | 45860 | 38340 | −7520 B |
| Job privé | 6788 | 1628 | −5160 B |
| Autres buffers de sonde | 9000 | 7280 | −1720 B |
| Référence WEST | 464 | 464 | 0 |
| Matrice de métriques | 800 | 160 | −640 B |
Le delta de buffers **6880 B** provient de la capacité (pas traces) ; −7520 B RAM linker comprend la réduction de lignes de métriques. RAM totale de ce petit app n'est pas le budget de WEST. Contrôles 279 x16 B, oracle et sorties test encore présents, pas d'estimation artificielle de la RAM en vraie intégration. Le 64 fixe est recommandé pour prochain banc d'intégration parce que job plus court (≈0,414ms max modèle) et faible RAM, mais garde CRC transactionnelle à raccorder et mesurer, vraie voix et charge simultanée inconnues. Pas de pile CPU2 mesurée dans ce probe ; à faire.
## Reproduction
1. Archive BOOST R15 local-precise, vérifier MANIFEST.sha256 puis générer via python3 BENCH/tools/prepare.py BENCH/inputs COMP local-precise, comparer COMPENSATED-PINS.sha256. Ne pas redistribuer les donneurs. Utiliser l'exact SDK coop/runtime R35 (SHA R34); ne pas contourner les guards.
2. Nouveaux dossiers précréés. bash run-storage.sh SDK_COPIE RUNTIME R35_FAST4_WITNESS OUT phase durée ms_emul 0_ou_1 ; 1337 180, 2100 180 ou 900 240; 12000 JIT et 64000 strict à partir du même binaire. Les dossiers déjà construits doivent correspondre à la phase et durée. python3 measure.py OUT proofs/reference-r32-long.json (longs uniquement; short False par construction). 
3. bash run-host.sh COMP OUT_FRAIS. bash run-modal.sh SDK_COPIE RUNTIME COMP OUT 16000 0_ou_1 (matrice). Générer bloc via python3 prepare-block.py modal-probe.c BLOCK_SOURCE ; fix64 via python3 fix-chunk.py BLOCK_SOURCE FIX64_SOURCE 64 (défaut apparié, option unpaired archive). MODAL_SOURCE=BLOCK_SOURCE bash run-modal.sh SDK_COPIE RUNTIME COMP OUT 4000 0_ou_1 ; idem FIX64_SOURCE. Utiliser même binaire pour strict/JIT. python3 read-modal.py OUT. Preuves, logs et SHA dans proofs. Aucun binaire livré.
