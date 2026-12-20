# Zulu Storage / BOOST — R02
20 décembre 2026 · Feu vert « Commence le projet dès maintenant ».
## Statut
**Première implémentation C isolée, exécutée au Garage avec le véritable pilote USB et FatFs sur un modèle de périphérique.** Ni firmware musical ni portage Pi32v2, ni matériel FM-1 : pas d'admission runtime. Branche dédiée issue de R01 5af1ca75affe609e91203909932cad848d62454d. Aucun moteur, master, APK, port de production, DA, firmware ou autre chantier modifié. Le KIT morph R04 reste Bribri uniquement. Le délestage sampler/looper via Bribri reste la direction validée pour Zulu Fusion ; BOOST est une extension autonome candidate, pas une substitution au workflow.
## Sources réelles
`UPSTREAM.json` épingle les 16 fichiers de charlesvestal/fm1-base à 3a1320992d02fc030cc195558d0dfad0368e1085, vérifiés byte-for-byte par identifiant de blob Git SHA-1 (incluant licence, FatFs, dépendances, pilote usbdisk, routeur drive, test officiel). Donneur non inclus dans le dépôt Zulu : récupérer le commit et vérifier avant compilation. MPL-2.0 pour les fichiers concernés et notices propres FatFs conservées. Aucune source GPL Flutter recopiée.
Le test original exécute SCSI sur un modèle USB, m-card, FAT, reprise, stalls, lecture/écriture et changement de rôle. Il ne teste pas le contrôleur USB0 réel. Les 16 blobs sont intacts. Le modèle FAT32 de 64 Mio est généré séparément : capacité augmentée de 4096 à 131072 secteurs et les deux octets hauts de READ CAPACITY complétés ; aucune modification au pilote. L'essai initial du modèle agrandi avec capacité seule échouait (ancienne réponse READ CAPACITY 16 bits), corrigé uniquement dans la copie de fixture.

## Premier C Zulu
- `boost.c/.h` : lecteur RIFF/WAV PCM16 LE, mono ou stéréo, 44,1/48 kHz exacts, boucle entière et 4 fenêtres de lecture de 16 Kio ; aucun transfert, resampling, downmix, stretch ou réduction implicite. Chargement/validation/seek et accès FatFs en worker uniquement. `render` ne fait que copier du ring SPSC ; `record_push` écrit dans son ring. Pas de malloc dans ce code. 4 Kio communs de staging worker. Le ring a deux indices atomiques 32 bits ; le test exerce wrap, mais le harnais est séquentiel, pas un stress de threads. C11 atomics lock-free constaté x86-64 seulement ; vérifier code machine et barrières Pi32v2.
- Enregistrement PCM16 Master : fichier temporaire CREATE_NEW, deux noms distincts, synchroniser puis fermer et renommer si chaque écriture réussit, refuser écrasement et publier aucun final sur overflow/erreur. L'original de bibliothèque est ouvert FA_READ uniquement. Limite RIFF 32 bits/FAT, pas de garantie d'atomicité ou durabilité si coupure réelle ; pas de récupération automatique des PART. Le test utilise un mélange de mots de fixture, sans moteur musical ni production audio audible.
- `boost_mode.c/.h` : NORMAL → MOUNTING → READY ou ERROR ; retour explicite au rôle USB device via PLAT_DRIVE_MCARD sans montage SD. Refuse basculement si non quiescent ou si des FIL restent ouverts. Le booléen quiescent vient du harnais, pas d'un vrai owner transport. Pas de reprise automatique après retrait ; pas d'overclocking, pas de sous-échantillonnage automatique ; pas d'UI.
- Indépendance : moteur externe n'a aucun appel vers ces fichiers. Aucun identifiant Zulu de production inventé. Worker unique, lifecycle hors jeu, callback sans appel disque. Le manque de données rend un bloc zéro et retourne EMPTY (diagnostic, **pas** de traitement anti-clic, ne pas livrer en jeu avant validation). L'owner doit traiter les erreurs et arrêter proprement les seuls flux touchés, sans toucher aux synthés internes.

## Résultats réels hôte (GCC Debian 14.2.0)
| Banc | Résultat |
|---|---|
| Upstream original -O0/-O2/-O3/-Os | OK (153 commandes, 144 blocs lus, 2 resets) |
| Upstream profilé | OK (155 commandes, 152 blocs lus, 2 resets) |
| Upstream -O1 | **FAIL** ligne 464, sur déconnexion |
| Upstream -O1 -fno-ipa-pure-const | OK (diagnostic, pas correctif) |
| Zulu modèle 2 Mio | 30/30, 3 440 640 trames lues exactes |
| Zulu modèle FAT32 64 Mio | 31/31, 14 960 640 trames lues exactes |
| Zulu modèle 2 Mio ASan/UBSan -O2 | 30/30, aucun signalement sanitizer (leak check neutralisé pour alloc fixture amont) |
| R01 | 972 scénarios rejoués, empreintes existantes exactes |

Les 24 combinaisons par modèle : 1/2/4 flux mono/stéréo, 44,1/48k, avec/sans REC 2 canaux, 61440 trames/flux ; boucles de tailles distinctes, wraps, vérification de chaque mot PCM et relecture intégrale des masters, aucun CBW dans render/push. FAT32 ajoute **60 secondes, 4 fichiers mono à 48k, plus une prise stéréo de 11 520 000 octets PCM**, avec lecture et capture exactes ; les sources individuelles avoisinent 5,76 Mo (hors RAM du candidat). Les 6 tests supplémentaires : refus format/fichier et wrap de compteur, saturation ring, retrait/remontage (présence/taille du master), RIFF invalide, volume réellement plein, contrôleur de mode. La suite ordonne worker et callback en alternance, sans horloge temps réel. Les 4 stéréo passent uniquement l'intégrité, **pas** la capacité en débit du R01 (refus sur profil rapide 4 Kio). Aucun débit réel ni p99 IRQ déduit du modèle. La prise stéréo est comparée à chaque mot après réouverture ; la présence du master après retrait ne prouve pas l'atomicité FAT.
Défaut amont -O1 : reproduit avec et sans ASan/UBSan. Instrumentation d'une copie du test : r=-9, ud.state=-1, api_state=-1, api_usb=1 malgré session=0 observée dans une instrumentation séparée. -fno-ipa-pure-const et -fno-inline passent ; -fno-tree-fre et -fno-tree-dce ne changent pas le résultat. Cause non démontrée (compilateur/fixture/UB à isoler). Ne pas masquer le FAIL, examiner sur toolchain réelle, pas de patch upstream.
## RAM / coût
`sizeof(zb_storage)=86656` B x86-64 (84,625 Kio), dont 5 payloads de 16384 B =81920 B, staging 4096, reste 640 B structures/fil/atomics/alignements. Les 4 readers et le recorder sont statiquement réservés, même inactifs dans ce banc ; intégration devra décider stratégie d'allocation hors callback. Ne pas additionner taille de l'image modèle 64 Mio (hôte seulement) à la RAM cible. Les coûts FatFs/USB/DMA/piles/audio/moteur/écran et réserves communes ne sont pas inclus. Chronos hôte de la section copie/mélange/push dans logs, pas des coûts DSP cible ; aucune échéance imposée, aucune mesure de latence stockage physique. R39 65716/475136 B diagnostic seulement, R40/FX sans modification.
## Reproduire
Sur Linux, GCC et Python 3, depuis ce dossier :
```sh
git clone https://github.com/charlesvestal/fm1-base.git upstream
git -C upstream checkout --detach 3a1320992d02fc030cc195558d0dfad0368e1085
python3 verify_upstream.py
sh run.sh
```
Le script conserve les codes de sortie upstream par niveau et échoue si un scénario Zulu ne passe pas ; O1 historique est consigné et non présenté comme validé. En cas d'anomalie GCC/SDK ne pas forcer une adoption. `RESULTATS.txt` est le journal de l'exécution hôte, non déterministe pour les durées. Aucune partition du système réel n'est formatée : f_mkfs est exclusivement sur les images RAM du modèle.
## Prochain raccord (contrat Atelier v0.1)
| Source | Destination/owner à retrouver | Contrat candidat | Statut |
|---|---|---|---|
| fichier WAV support | ring lecteur BOOST → Looper | extrait PCM16 LE → blocs audio 1/2 canaux à cadence identique, 256 trames de test | banc hôte, ports réels non identifiés |
| sortie Master réelle | ring recorder BOOST | flux audio à convertir explicitement si format différent (pas de conversion implicite) | à vérifier ; SO1 point mesure, pas entrée |
| banque PCM | Bruiiit!/BIM! | extrait, référence immuable et cycle de vie, chargement hors callback | non implémenté |
| KIT/SNAP | gestionnaire d'état et chemins | commande et références stables, refus si média absent | non implémenté |
| transport | contrôleur de mode | commande quiescent / STOP, aucune perte de gate | harnais seulement |
Le port USB unique est hôte **ou** périphérique ; Bluetooth/TRS à vérifier, pas de promesse de simultanéité. Le support m-card éventuel conserve USB device mais n'a pas été testé sur appareil. Aucun changement de geste, nom ou placement validé.
## Admission R03
1. Authentifier base musicale, BSP exact et ABI ; tests amont sur Pi32v2 et émulateur FM1, résoudre échec -O1, contrôler atomics lock-free, linker et flash. Toolchain Pi32v2 non disponible dans ce workspace.
2. Préparer worker borné/mesuré, arbitre de lecture/écriture, caches/fragmentation, mode adverse (stalls/removal) avec sources figées et sans I/O callback ; stress concurrent, latence, preuve anti-clic et tests de power-loss.
3. Diagnostic cible indépendant avec consentement avant tout flash. Vérifier supports réels, différents OTG, charge CPU/IRQ p99/max, underruns, budgets RAM totaux, longues prises, FAT32/fichier plein/éjection. Pas de promesse exFAT, pitch-lock, reverse, overdub ou Grain.
4. Raccord seul/raccordé/seul aux owners authentifiés EAST puis WEST ; préserver sons, transport, modes normal et qualité, limiteur, STOP, KIT/SNAP, et références validées. Demander feu vert distinct avant activation runtime.
