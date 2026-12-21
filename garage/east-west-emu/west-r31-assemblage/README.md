# WEST R31 — assemblage fonctionnel isolé / coexistence GLO
WEST-R31-ASSEMBLAGE-20261221 · 21/12/2026 Europe/Paris · Garage uniquement.
**PASS banc historique sur hôte, NO-GO FM-1 à 240 MHz.** Aucun BLOK/son/port/geste/façade/SDK amont/branche produit modifié, aucun flash. Pas de nouveau preset, de polyphonie produit ou d'APK. Ne pas adopter ces fixtures comme propriétaire musical.

## Provenance
- Parent de livraison BOOST R15 FZuluTek `5a8466891c4a92aede126cb3ba2f61300473dbb2`, branche isolée; GLO R02 `d5e1fe63b2a6e6aac14af1ca12a9029a93790cdc` référence, WEST R30 Atelier `b33b4d31ff489a42548b7229ec4a8c899a8f17a6`, passation `af9b1fc3cc2584142599b4cafe5e3818a8bc34c5`, FLY R11 `3453978e576a2cc8fab68e89ebf34bb814a94211`, EAST R03 `a18920140868c8fb71f218569b1a117eaf8a7ce4`.
- 34 blobs WEST de PINS R15 vérifiés SHA256 + Git ; 14 blobs FLY/GLO relus GitHub et comparés ; 4 sources FX du témoin R03 reconstruit vérifiées aux SHA du script reconstruct.sh (R34 générateur float, R39 stable/compensated/pulse opt, R36 ring inchangé). Pas de prétention à l'ensemble des 7 effets R44 : seuls Ring, Multi, Pulse, Crush sont exécutés dans cette chaîne host POST.
- Derniers Registre/passation, santé/journal et règles consultés ; R61 validée graphique, R02 GLO confirmé : SWING dédiée SELECT/ALGO, TEMPO lecture seule, retour existant. Pas de modification sur les maquettes. R15 coop USB est **une copie SDK diagnostique non admise**.
- 0036 et runtime propriétaire FM1 toujours manquants. WEST historique 0021 PCM C/R26 N2/R28/R29 D2/R30 est utilisé pour le test réel, jamais substitué au propriétaire produit.

## Essais hôte — chaîne réelle des noyaux historiques
Trois instances indépendantes mono à 48 kHz : FM avec PCM porteuse cycle + modulation grain, Grain w8 D2/N2, PCM direct nappe-poche. Note 48, 67, 60 puis -1 par tranches de 24000 frames, fractionnement aux frontières, pas de sémantique transport produit inventée. FLY R09/R10 sur FM, pin PCM16 généré par une autre instance authentique, 2048 frames/128 fade, deux scouts WAIT sur même trajectoire, certification de continuité conservatrice (false). R30 SRC trois états, 125 phases×80 taps, cadence nominale 44100 et mix diagnostic. Ring/Multi/Pulse/Crush POST stéréo, sans allocation DSP de ces kernels (pas de pool delay). GLO R02 dans même boucle : admission de commandes sur des IDs fictifs, sans application aux paramètres sonores, doubles et epoch périmé refusés. Pas de Looper/REC/USB/LCD réel dans ce bench; le banc natif séparé couvre pression stockage/affichage.

Chaque profil 10336 blocs de 256 = 2646016 frames 44,1k, 60,000 s environ; 2878865 frames 48k par voix. Profil 0 voix+SRC+mix; 1 +FLY+FX; 2 +GLO. O2 trois profils et san profil 2. Validation **8 636 595 échantillons PCM16 des voix** identiques par comparaison indépendante (pas seulement empreinte), 38 441 318 octets identiques entre profils 1/2/SAN, 10336 admissions GLO + 20672 refus, 5080 blocs FLY dry exactement PCM16 identiques, 5256 wet/transitions, 11730 joins/8942 no-join des scouts. Aucun clip aux voix ni non-fini. Mix max absolu 0,15032, pas de nouvelle écoute validée.
 
| Charge hôte | Moyenne µs | P99 µs | Pic mur µs |
|---|---:|---:|---:|
| Voix+SRC+mix | 136,204 | 307,329 | 2320,630 |
| FLY+4 FX et voix | 175,259 | 442,441 | 7968,099 |
| + GLO | 167,149 | 320,659 | 2687,948 |
| + GLO SAN | 541,235 | 795,007 | 8999,046 |

Mesure wall-clock hôte Linux non temps réel, includes appels instrumentés, exclut hash/écriture; pic du profil 1 dépasse 5,805ms, les moyennes non monotones reflètent variations de vitesse/ordonnancement, pas de gain attribué à GLO. Voix ~82,5 µs, SRC ~49,2 µs, FLY/scouts ~1,01 µs, mix+4 FX ~33,95 µs, GLO moyenne 0,28 µs dans profil 2. Pas d'extrapolation horloge/MHz vers FM1. RAM structure assembly hôte 16392 B; modèle ABI Pi32v2 compilé **sans linker ni exécuter** = 16100 B (3 lanes 856 B chacune, voice 568 B, SRC 172 B, FLY 120 B, GLO fixture 220 B, PB24 560 B/instance, pin 4096 B inclus), exclu table ROM, piles, heap, stockage, moteur, SDK et vérification. Pas un budget complémentaire à additionner au linker du témoin natif.

## Rejeu no-regression
- R30 run.sh original avec donneurs exacts: 4 masters × O2/128, O2/37, SAN/37 = **12 SHA exactes**, 696 routes par run, 7+4 refus atomiques, 19940 same-ID frames, 5 transitions saut 0 PCM, 4 fichiers SRC complets 0 clip, partitions 1/37/128/256 exactes. Les masters FM/Grain/PCM A/B/C/D2 restent maîtres, N2 inchangé, FM profonde sans correction préservée; E/F et anti-clic P2/R38 ne sont pas nouvellement testés. Ne pas annoncer une validation sonore produit.
- FLY R10 host O2 et SAN: 27 297 660 assertions et 185120 scans chacun. GLO R02 O2/SAN 4078 assertions, 71 admissions, 1292 refus avant callback, hash fb387909 exact. 
- Contrôle produit synthèse/transport, K01-X03, NT01-12, F01-09, A/PB, GL01-12, PRE C/M, STOP/restart, Kit/Piki/HAND en attente.

## FM-1 émulé Pi32v2 240 MHz — charge simultanée réelle du témoin, pas WEST complet
R15 usb-coop-ref, même binaire local SHA256 39b9ec6b75fcc923ee4de051a320cd86192b0f157ea0805c96a4f5ced6ad81f7, 12 s repris. Ajout minimal GLO R02 dans la boucle main **après** service stockage/SRC, aucun changement DSP/callback, test fixture un événement au dernier numéro de bloc observé. Même SDK coop copie R15, stockage RAM (4 lecteurs + REC, pas USB disque), vrai EAST historique, 3 FX Ring/Multi/Pulse, FLY R09, SRC synthétique 48k. Le scout R10 de l'hôte n'est PAS fusionné au natif. Cadence SDK 44117,647 Hz, période 5802,667us. Garde SDK passée pour témoin + GLO. 
| Mesure | R15 rejoué | R31 + GLO fixture |
|---|---:|---:|
| Pic callback (ticks /24) | 4325,625 µs (74,55%) | 4325,625 µs (74,55%) |
| CPU lissé callback | 68 % | 68 % |
| RAM linker code+data/bss+pool | 236224 B | 236464 B (+240 B) |
| SRC Q23 exacts | 493568 | 493568 |
| SRC underrun/min avant lecture | 0 / 1792 | 0 / 1792 |
| xrun SDK/half manqué | 0/0 | 0/0 |
| blocs lecteurs vides | 10 | 18 |
| pression critique | 26 | 29 |
| REC pushfail / octets non drainés | 1 / 1754112 | 0 / 1760256 |
| hash REC sur drain | exact mais incomplet | incorrect |
| LCD rectangles | 514 | 504 |
| verdict | REFUS | REFUS |
GLO main : 500 admissions + 1000 refus, 0 erreur garde; pic temps mur 96826 ticks=4034,42 µs **comprenant IRQ**, pas coût exclusif. Seulement 500 observations sur 1928 callbacks (dernier bloc observé, pas file événementielle): explicitement non conforme à une livraison de commande à chaque frame, ne jamais reprendre ce polling en produit. Quantifier coût exclusif et owner queue/ACK. Les écarts stockage et LCD interdisent toute promotion. La même garde native soft-double refuse à nouveau le véritable WEST historique (6 symboles double, preuve owner-refusal.log); aucun binaire propriétaire admis, tailles de ce lien rejeté non utilisables. R10 référence BOOST, R11/R14/R15 distincts; 360MHz non autorisé, pas de tampon plus gros/qualité réduite pour masquer le défaut.

## Reproduction
1. PINS R15 + EXTRA-PINS: récupérer blobs épinglés dans inputs/west/<folder>/<filename>, inputs/fly08..10 et inputs/glo. R30 run.sh génère inputs/generated/{voice.c,reader.c,cadence_table.h}; reconstruire FX inputs/fx via EAST R03 reconstruct.sh à partir de R44 archive privée, vérifier FX-PINS. `python3 verify-inputs.py inputs`. Donneurs non redistribués.
2. `bash run-host.sh inputs results` (créer résultats), `python3 verify-host.py results`. Génération raw temporaire de diagnostic; ne pas en faire des fichiers master. `bash layout-probe.sh inputs /chemin/pi32v2 results` : objet non exécutable. Rejouer R30, GLO R02 run.sh, FLY R10 run-host.sh suivant leurs README.
3. Reconstituer R15 tel que décrit dans son README (ports/storage/SDK/runner) ; `bash run-native-glo.sh R15_ROOT results/native-glo inputs/glo`, dossier neuf. `native-inspect.py` réemploie oracle R14 et garde R13, refuse tout REC incomplet; reproduire baseline R15 usb-coop-ref 12s à 240, copies RAM/ELF temporaires. `SOURCE=R15_ROOT OUT=nouveau_dossier bash replay-owner.sh` **doit échouer** par garde double; conserver log. Pas de binaire ou données brutes dans livraison.
4. Consulter ASSEMBLAGE.csv puis CODEX.md. Mesures et refus en proofs/, manifeste SHA. Aucun changement de référence, propriétaire, source audio, paramètres ou code de production.
