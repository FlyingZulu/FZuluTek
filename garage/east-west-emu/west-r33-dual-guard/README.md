# WEST R33 — stricte longue / exploration du commit transactionnel
21 décembre 2026 Europe/Paris · parent WEST R32 4bc367c4b496e0abaaad7f5cc49ba73ed581f68b · Garage seul.
**PASS strict long sur binaire R32 existant. PASS garde sur hôte seulement, avec limite de détection explicite. NO-GO produit** (vrai WEST absent, repli mono non soutenable, SDK R15 coop non admis, protection non intégrée). Aucun changement kernels, BLOK, ports, paramètres, sons, gestes, SDK, fréquence ou branche produit. Aucun flash/APK. Ne pas fusionner.

## 1. Strict sur témoin R32 exact
Rejeu du binaire long-stall900 R32 existant, non recompilé, fm1-live 0.6.0 conservé de R30, 240 MHz, FM1_STRICT=1, LCD_TIMED=1, NOKEYS=1. Les fichiers SDK coop de l'ancien espace temporaire ne sont plus présents, recherche Library sans copie pertinente; le SDK R30 est différent (SECOND-CORE.md SHA différente). Aucun mélange de SDK. Empreintes du binaire et de l'émulateur dans proofs/strict-long-input.sha256, ELF dans JSON. 64 s simulées en 265,29 s mur, 10240 blocs actifs (59,419 s), blackout RAM fixture 180 ms tous les 3s phase 900, STOP/drain du témoin.
| Critère | R32 JIT (même binaire) | R33 strict |
|---|---:|---:|
| Pic callback complet µs | 2850,208 | 4574,417 |
| Pic / période 5802,667us | 49,12% | 78,83% |
| Blocs actifs | 10240 | 10240 |
| Jobs CPU2 OK | 10240 | 10240 |
| Demi-tampons manqués / xrun SDK | 0 / 0 | 0 / 0 |
| Pressions critiques / lecteur vide | 0 / 0 | 0 / 0 |
| REC drainé (B) | 10485760 | 10485760 |
| FNV REC | 484013653 | 484013653 |
| Q23 produits et consommés | 2621440 | 2621440 |
| FNV SRC / FX | 694287259 / 3739238391 | 694287259 / 3739238391 |
| FLY/EAST dry/wet/control | 3004162752/2247980948/3613590446 | identiques |
| Réserve lecteur après bloc / queue SRC min (frames) | 4608 / 256 | 4608 / 256 |
| LCD actifs | 3418 | 3398 |
| GLO observations main | 9856 | 9513 |
| RAM linker B (même ELF) | 241204 | 241204 |

L'inspecteur lit les symboles ELF/RAM et compare les compteurs/empreintes R32 documentés. Vérification préalable sur le dump JIT d'origine: exact. REC pending inféré = 10240×1024 - drainé = 0, hash exact et absence de perte détectée, pas comparaison exhaustive mot-à-mot du SRC ou des fichiers. Pas de nouveau test USB, 0036/owner absent, FX non sommés au master/REC, EAST historique + FLY R09, SRC synthétique. Pas d'interprétation du CPU lissé final à STOP (0). GLO polling non livrable. Pile CPU2 372 B; job max 69756 ticks/24=2906,5 µs; attente max 184 ticks = 7,67 µs. Marge pic environ 1,228 ms en émulation stricte, non une marge worst-case matérielle.

## 2. Candidat garde C sur Linux (pas relié au témoin ni au driver)
Utilise les quatre blobs exacts PB24/Ring R32 (FX-PINS.sha256), chaîne isolée Ring, Multi, Pulse. CPU0 garde un état maître et une entrée d'origine; job de travail séparé, jamais de pool delay actif. CRC32C de l'entrée/état initial et résultat/état final, seq/complete, bornes, config fixe. Commit uniquement après jointure confirmée; en cas de défaut, recalcul exact si borne temporelle indépendante valide, sinon refus sticky REC et état maître non touché. Worker non joint: quarantaine, aucune réutilisation ni lecture du job. Aucun vrai REC/master ni thread concurrent dans ce test. L'owner doit imposer les barrières, la protection des données CPU0 et la quiescence SDK. r33_can_offload à appeler avant toute soumission; après faute, suite en série uniquement si admission autorisée. Un refus est un indicateur pour l'owner, pas proposition de geste/audio en production déjà approuvée.

4 builds O2/SAN × nibble/byte; chacun 10240 blocs, 5 242 880 floats bit à bit égaux et état ABI complet exact vs chemin série direct (total 20 971 520 floats comparés), 7 recalculs exacts, 9 refus sans écriture de sortie ni état maître, 2 contre-exemples de corruption finie avec sceau recalculé **acceptés volontairement** (limite), 8192/8192 altérations d'un bit du bloc gauche détectées, 5 contrôles des budgets. SAN : ASan+UBSan; LSan indisponible (sandbox/ptrace), échec initial conservé, detect_leaks=0, aucun malloc dans garde. CRC ne détecte pas toute erreur de calcul du CPU2 ; ne pas assimiler à preuve de sûreté totale. Aucun coût cible mesuré.
| Hôte O2, moyen µs | nibble | byte |
|---|---:|---:|
| Référence série directe | 28,074 | 30,453 |
| Worker garde | 51,053 | 42,939 |
| Submit+join | 37,934 | 21,161 |
Les mesures mur Linux sont illustratives, non temps réel; pointes variables. Table byte 1024 B vs nibble 64 B (+960 B), code objet Pi32v2 .text 1796 vs 2162 B, hors lien. Structure garde Pi32v2 5432 B (dont état canonique 1152, job 4248), taille brute, pas addition nette au témoin car certaines allocations R32 seraient remplacées. Host 5688 B. Aucun RAM/DSP total natif pour la garde, fabsf/memcpy/memcmp/memset restent à linker; SDK R30 uniquement sonde objet. Aucun choix de variante produit.

## 3. Prochaine exploration
R32 strict série 4s atteignait 122%, pic 7592,625us, tandis que dual strict est ~4574us dans long. Écart de pics non certifié comme WCET; impossible de garantir le replay tardif en restant dans bloc 5803us. Le timeout SDK 8ms dépasse la cadence. Étudier jobs bornés plus petits ou découpages par voies indépendantes et contrôles légers, vrai graphe. Faire l'admission avant REC selon charge et protéger PART: ne publier que fichier intégral validé/flush/ACK; pas de baisse sonore cachée. Séparer défaut de transfert et calcul faux cohérent, étudier répétition de sonde déterministe hors callback et signatures ciblées, mesurer limites sans prétendre détecter tout. Tester de vrais FM1 après feu vert et owner retrouvé. Pas de touchers Redmi, aucun nouveau geste ni APK.

## Reproduction
1. Reconstruire binaire R32 depuis son README si nécessaire, vérifier empreintes; si archives exactes indisponibles, ne pas prétendre rejouer le binaire. `bash replay-strict.sh <fm1-live> <R32 long-stall900 witness/build> <dossier neuf> <R32 long-stall900.json>`.
2. Donneurs de R32 exacts (voir R31/R32), `bash run-host.sh <R32 witness/dsp> <dossier neuf>`, lire logs. Donneurs non redistribués. `bash native-layout.sh <pi32v2 root> <résultats host/donors> <dossier>`.
3. Consultez CODEX.md et CARNET.md. Pas de firmware livré. 
