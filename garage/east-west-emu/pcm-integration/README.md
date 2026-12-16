# Garage — raccord PCM EAST / WEST, 16 décembre 2026

**Statut : raccord C de comparaison sur sources historiques, 48 kHz hôte.**
Ni firmware de production, ni CPU FM1 émulé. Ne pas flasher.

## Provenance et périmètre

- Banque commune v1 : `../pcm-compact` (58 IDs stables, w0–w19 inclus ;
  19 références sans audio exclues). Une seule banque const, aucun WAV chargé
  en RAM, deux représentations par son (cycle et extrait granulaire).
- EAST : source C inchangée de l'archive WEST 0021 bdcdda80c76409e88b4e7ea0bba4d4166d82813a,
  sous app/src/main/cpp/east_bench/east. Référence historique EAST 0186.
  `atek_voice.c` SHA256 a64137eeb2fe6a1bdc8804485fe4be947ae9345ffd0eab5342749d405eba7887,
  `atek_voice.h` 27144b71e6871646ae77a8e9f6a4b35d0f91145b1cb085ed48a7b42572e0ff5e ;
  fastmath.h Android 7a9162c51bb8533fa280dc304d32a8c7883439810cd5e8c90eb4c39f1728376f.
- WEST : port de comparaison C 0021 existant dans ../west-c-parity ;
  pas de remplacement de l'APK ni de l'enveloppe WEST. Les fonctions de
  lecture du WestGranular C ont été sorties à l'identique pour captures
  classiques ; nouveau chemin cycle périodique uniquement pour la banque.
- `pcm_source` : sélection ID stable, descripteurs const, lecture sur demande
  PCM16 / compandé 8 bits, pas de copie des données. Deux états indépendants
  pour les sources. C4 = 261,625565 Hz, interpolation linéaire et cycle
  périodique ; AMP/filtre/LPG/FM/enveloppes d'origine. Le mode grain conserve
  le lecteur 4 grains historique et la durée de l'extrait (100 ms).
- `east_pcm` : adaptateur des deux ports at_render_sources (entrée 1,
  entrée 2 ; modulation FM possible via le port du donneur) ; aucun changement
  du DSP EAST. Le témoin teste les deux sources en solo, pas l'intégralité
  du routage historique dans l'APK ni les assignations graphiques.
- `west_voice` : version Garage, raccord aux ports carrier et fmCapture.
  La taille de west_sample change : recompiler tous consommateurs, ne pas
  remplacer un binaire existant via ABI. Pas de modification des algorithmes
  Fold, Modal, FM, enveloppe, LPG/compression.

## Recette reproductible

Placer le donateur exact dans EAST_SOURCE_DIR et EAST_FASTMATH_DIR.
Utiliser WEST_REFERENCE_DIR=../west-c-parity depuis ce dossier dans le repo ;
le script est aussi compatible avec les chemins du Garage local. Compilateur
GCC, libm, 48 kHz. `./run.sh` (ou `sh run.sh`), puis
`SANITIZE='-fsanitize=undefined,address -fno-omit-frame-pointer' ASAN_OPTIONS=detect_leaks=0 sh run.sh`.
Sources et paramètres du témoin : test_routes.c et test_legacy.c.
Le premier test rend 80 blocs note on + 16 blocs note off de 128 frames
par scénario. RMS et unicité de hash vérifiés sur les blocs 8 à 79.
Le second compare 737280 échantillons WEST au même témoin C pré-raccord.
LSan désactivé (environnement ptrace).

## Résultats

- 58 × 8 = 464 sorties finies, non nulles, signatures distinctes dans chaque chemin.
  EAST : OSC1 cycle, OSC2 cycle, OSC1 grain, OSC2 grain. WEST : porteuse cycle,
  modulateur FM cycle (solo), porteuse grain, modulateur FM grain (solo).
- Lecture de chaque frame des deux formats vérifiée ; ID inconnu rejeté ;
  états des lecteurs indépendants (20 000 frames). EAST sans PCM identique
  bit à bit à at_render (12 288 échantillons). WEST sans banque : 737 280
  échantillons strictement identiques au témoin antérieur, hash
  7bfdf3134d33971ab592744d19c8a49c74918050e1957ed9ecfbdb468391a719.
- `route-rms.csv` détail des 58 sons, `run.log` et `sanitize.log` preuves.
  Niveau minimum très faible pour glock en cycle (EAST OSC2 RMS 0,00019884,
  environ -74 dBFS si 1=FS), également bongo/spray ; w17 plus faible en Grain.
  Non-silence mesuré ≠ audibilité pratique ou validation musicale ; ne pas
  normaliser arbitrairement ou altérer le timbre sans validation d'écoute.
- Données 123008 octets partagées, hors index/code ; état hôte EAST 1144,
  WEST 576 octets, pas une mesure RAM FM1. Les 58 descripteurs par mode
  sont const. Aucun temps CPU cible ni budget complet mesuré.

## Reste bloqué, ne pas confondre

Les sources exactes EAST 0195/WEST 0036 ne figurent pas dans les branches
accessibles contrôlées (EAST main/reprise 0183, WEST main/bench 0003/0004).
Le CPU fm1-emu ne peut pas être exécuté ici : archive précédente vide,
nouvelle tentative Git HTTPS erreur de certificat, Cargo absent ; le
Cargo.toml de la branche par défaut est lisible via connecteur mais le pin
8934f53 n'est pas résolu par ce même connecteur. Le build antérieur ATEK303
de référence n'est pas un build EAST/WEST. Pas de .fwsc issu de ce raccord.
Les appels audio 48 kHz sont distincts du simulateur fm1-base 44,1 kHz.
Pour le vrai portage : récupérer les sources exactes et l'émulateur ; qualifier
44,1 kHz, math cible, .rodata et RAM linker, UI / IDs de presets, écoute et
changement de son à chaud, puis tester les 58 dans le vrai .fwsc sur fm1-emu.
Aucune fusion sur main et aucun flash.
