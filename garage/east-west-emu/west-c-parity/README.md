# WEST — port C de comparaison (donneur 0021)

## État
Port natif C99 du chemin voix de WEST **0021**, sans modification de l'original : Fold, Modal, FM (y compris les entrées PCM et EAST), Grain, enveloppe Release/Drone, LPG/HPG/BPG, compression, raccords de transition, lecture directe et Reverse. La référence de livraison plus récente WEST 0036 reste à récupérer : ne pas considérer ce port comme la dernière version de WEST ni le compiler dans une livraison officielle avant comparaison des sources. L'original Java demeure intact. Conserver les crédits et les licences GPL-3.0-or-later du donneur.

Source : [bundle WEST 0021](https://github.com/FlyingZulu/Atelier-zulu/blob/f636d24baf0677d605d6c16f5e055aca1388edf9/bancs-sources/WestBlOk-0021-sources.bundle), blob Git 857ce38005e0d1a4ddc5dde692adef1ba5b3fa0e vérifié, HEAD bdcdda80c76409e88b4e7ea0bba4d4166d82813a, git fsck sans erreur. Parent fa393d2 contient le snapshot EAST 0186 / WEST 0020.

## Contrat et limites
- Le port est un témoin fidèle, non un moteur optimisé pour JieLi. Même fréquence 48 kHz, même ordre d'opérations, mêmes constantes, mêmes transitions, RNG uint32 reproduisant le wrap et le décalage non signé Java, même quantification PCM 16 bits. Pas de fast-math ni fusion FMA. Double conservé pour phases et résonateurs Modal comme Java, float ailleurs.
- L'état de la voix est indépendant par instance (576 octets ABI x86-64 mesurés), aucun malloc dans le render. Le PCM appartient à l'appelant, ses données et références de sample doivent rester valides et immuables pendant le rendu. Le contrat exige les paramètres valides comme dans l'interface donneuse : grain positif, rate positif, PCM non vide, source EAST sur toute la taille du bloc, etc. Validation d'entrée et cas limites invalides non qualifiés ; ne pas exposer en production sans garde. 
- Les fonctions de capture, génération banque PCM, transport, LFO, effets externes, kits / snaps, D Probi et port JNI/FM1 ne sont pas incluses. Le filtre de voix LPG/HPG/BPG et la compression interne sont inclus. L'affichage granular grainLocations n'est pas encore porté. Ce n'est pas un .fwsc. 
- Pour les briques communes, refactoriser les fonctions enveloppe et lecture granulaire en modules autonomes après parité du témoin, pas avant ; préserver identifiants, propriétés et états indépendants. D Probi : donneur Bribri natif à retrouver, pas une nouvelle implementation ici.

## Reproduction du banc (hôte)
Récupérer le bundle à la référence et vérifier blob Git avant clone. Créer un dossier `west0021` avec `git clone WestBlOk-0021-sources.bundle west0021`. À partir de ce dossier de tests, indiquer le chemin absolu du clone.
```sh
j=/chemin/west0021/app/src/main/java/com/flyingzulu/zulutek
mkdir -p classes
java -m jdk.compiler/com.sun.tools.javac.Main -d classes WestParity.java \
  "$j/WestVoice.java" "$j/WestGranular.java" "$j/WestCapture.java" "$j/EnvelopeLego.java"
java -cp classes com.flyingzulu.zulutek.WestParity java.pcm
gcc -std=c99 -O2 -Wall -Wextra -Werror -pedantic -ffp-contract=off \
  west_voice.c west_parity.c -lm -o west-parity
./west-parity c.pcm
python3 compare.py java.pcm c.pcm
sha256sum java.pcm c.pcm
```
Le seul shim Java est GarageAudio.RATE=48000 (valeur lue dans le donneur). Les deux jeux d'entrées sont générés de façon déterministe identique ; sorties PCM brutes s16 little endian (test C exécuté sur hôte x86-64). Le test échoue si écart > 1 LSB ou sortie muette.

## Résultat 16 décembre 2026
Java 21.0.13.1 vs GCC C99 -O2, 12 scénarios, 240 blocs × 256 échantillons chacun = **737 280 échantillons comparés**, 15,36 secondes cumulées à 48 kHz. Tous exactement identiques (0 LSB, erreur RMS 0, taux d'égalité 100 %). SHA256 des deux sorties : 7bfdf3134d33971ab592744d19c8a49c74918050e1957ed9ecfbdb468391a719.
| Scénario | RMS PCM témoin Java | Erreur crête |
|---|---:|---:|
| Fold | 4308.05 | 0 |
| Modal | 1357.34 | 0 |
| FM | 3572.49 | 0 |
| Grain | 962.32 | 0 |
| Fold PCM direct | 3005.04 | 0 |
| Modal PCM | 257.52 | 0 |
| FM porteuse et mod PCM direct | 3349.05 | 0 |
| FM mod Grain reverse | 1836.27 | 0 |
| FM entrée EAST | 3275.49 | 0 |
| Grain reverse | 1047.00 | 0 |
| PCM direct reverse | 2598.36 | 0 |
| Switch de moteurs + Drone | 1349.50 | 0 |

ASan + UBSan -O1, detect_leaks=0 (restriction ptrace de LSan déjà identifiée) : aucun rapport, sortie identique byte à byte au Java. Original Java : git status propre. Les scripts sont des tests de parité du chemin de voix, non une validation auditive ni une recette complète du moteur Android ou FM-1. 

## Étape suivante pour FM-1
1. Retrouver la version WEST 0036 et comparer chaque blob du donneur avec ce témoin. Si différent, remonter les corrections plutôt que les écraser.
2. Sur FM1, FPU simple précision : le build de référence audite l'absence de soft-double en audio. Ce port avec double ne doit pas être chargé tel quel. Mesurer une variante float optimisée distincte, surtout le Modal (six résonateurs récursifs, décroissance, fréquences et réponse aux changements de note), sans changer de coefficients ni de topologie arbitrairement. Comparer spectre, erreur PCM, enveloppe, attaques/release, pics de transition, longues tenues, accords/charge et écoute A/B par Flying Zulu. Aucun changement de timbre n'est accepté sans accord.
3. Étudier fréquence 44,1 kHz du FM1 versus 48 kHz Android : conservation des constantes temporelles, pitch et modulation ; vérifier fréquence des grains, enveloppe, rampes, comparaison à fréquence commune. Le simple remplacement de RATE n'est pas validé.
4. Recette plus large : capture PCM, banques, voix, paramètres extrêmes valides, états multiples, transitions rapides et transport ; intégrer la capsule validée aux ports Bribri/EAST/WEST selon pertinence, puis mesurer SRAM/CPU et compiler deux vrais .fwsc distincts dans la chaîne épinglée. Aucun flash.
5. Le 16/12, outillage JieLi 20260730.1 et SDK pinés récupérés ; rebuild ATEK303 référence 616059 octets, SHA256 3d9a236429467028ec69997abf7e777ab07494f1ae49e61b8439b5d6e3b1edeb ; ce n'est pas un firmware WEST. Téléchargement du binaire fm1-emu vide dans cet environnement ; recette à reprendre via émulateur existant.


## Correction de Flying Zulu — 16 décembre 2026
EAST et WEST n'ont pas la même enveloppe : EAST s'inscrit dans une approche East Coast ; WEST dans une approche additive inspirée Buchla / West Coast, avec sa propre dynamique et son LPG. Ne pas substituer l'EnvelopeLego Java/C de WEST à l'enveloppe EAST. Même langage C et éventuellement utilitaires numériques/ports communs ne signifient ni mêmes courbes, ni mêmes durées, ni même articulation, ni même traitement du gate. Conserver les deux enveloppes distinctes, états indépendants et tests séparés. Une extraction de l'enveloppe WEST ne peut concerner que des consommateurs qui demandent précisément ce comportement, après validation. Aucun changement de code DSP dans cette correction.
