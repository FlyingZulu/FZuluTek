# Garage EAST / WEST — compression PCM et mémoire USER
17 décembre 2026 · étude/banc hôte isolé, sans intégration DSP ni APK/.fwsc.

## Décisions et portée
- Réserve USER commune : première hypothèse 10 slots, 6 secondes cumulées à répartir librement, pas 6 s par slot. Durée, format et quota physique définitifs à mesurer.
- Un PCM usine existant est référencé par ID stable + profil/version et paramètres. Pas de rendu granulaire sauvegardé. Une source importée du looper reste volatile tant que l'utilisateur n'a pas choisi de la conserver. Si sauvegarde explicite, partager son ID entre kit, preset et set, sans duplication. Ne jamais substituer silencieusement une source absente ; signaler et proposer de la récupérer.
- Le stockage externe des samples plus longs et des originaux non compactés sera étudié après firmware/émulateur, via l'APK compagnon EAST/WEST puis Bribri ; transfert audio à qualifier, pas de promesse streaming.
- Brique C commune candidate : source compressée en flash, sélection/chargement hors callback temps réel, cache de PCM16 en RAM (préchargement si nécessaire, bascule atomique au bloc audio, garde de la source en cours jusqu'à disponibilité, aucune recompaction de la flash en lecture). Éviction seulement des buffers sans lecteurs actifs, pinning des sources simultanées, aucune compression/destruction du PCM en cours. Les contrôles, ports et DSP restent inchangés. Suivre la [carte du Garage](https://github.com/FlyingZulu/Atelier-zulu/blob/main/projets/carte-circuit-garage.md), les ports OS1/OS2 et FM1, mesurer MO1/SO1.
- Les formes d'oscillation et modulations FM privilégient la restitution bit-exacte ; toute compression avec pertes doit être explicitement validée à l'écoute. Ne pas appliquer ADPCM à une source de référence déjà dégradée en production.

## Sac à dos — avertissement de réserve audio (décision Flying Zulu)
Le logo KIT existant, ses proportions et son emplacement restent la référence.
- Réserve saine : affichage normal.
- Réserve audio proche de la saturation : légère respiration rouge, douce et périodique, sur le sac lui-même, sans masquage d'autres icônes ou du VU ; pas de flash agressif. Seuil à définir d'après mesure réelle de la capacité en octets, durée disponible et places USER. Ne pas inventer de seuil ou fréquence validés ; seuil avec hystérésis, tenir compte des fragments et des réserves d'écriture.
- Réserve pleine / demande trop grande : empêcher uniquement l'ajout d'audio qui ne tient pas ; conserver enregistrement courant en RAM si possible et les données déjà persistées. Bulle de dialogue globale ivoire, logo contextuel, message bref de mémoire audio insuffisante ; proposer libérer un son (confirmation) ou sauvegarder à l'extérieur lorsque disponible. Aucun effacement ni remplacement automatique.
- Sauvegarde KIT sans audio et SET/preset de réglages toujours possibles si leur espace de stockage indépendant le permet. La petite secousse + agrandissement du sac à la confirmation de sauvegarde restent inchangés ; après confirmation le clignotement de capacité reprend si nécessaire. ZULU et commandes physiques non modifiés.
- Rejouer : approcher le quota, dépasser, annuler, libérer un slot, retour état normal ; ne pas déclencher l'avertissement uniquement parce que la RAM audio temporaire est élevée ; distinguer RAM, flash et réserve USER. Vérifier la lisibilité et l'absence de confusion avec les flashes SNAP/PIKI/ASSIGN/HAND. Pas encore d'implémentation graphique ni de geste nouveau.

## Données et méthode exécutée (hôte)
Entrée exacte : banque Garage [PCM compact v1](../pcm-compact/README.md), 58 IDs x 2 représentations (cycles 256 PCM16 ; grains 1 600 frames à 16 kHz déjà compandés 8 bits), Git blobs C e170af4ca545ff0639c55be16d73e219a16e66d6 et H 440a1fdfc900b4ab3efe3c151be3d7e08188b159. On compare AU COMPACT v1, pas aux WAV maîtres. Le script compile le fichier C original en bibliothèque temporaire et lit le catalogue et les fonctions d'accès ; banque inchangée. Aucun son maître redistribué.
- Témoin : WAV/PCM16 de cycle, codes grain existants et LUT. Lossless = zlib par asset (cycle : comparaison aussi delta+zlib, fallback brut). Grain lossless compare les octets compandés déjà présents ; restitution exacte, pas une récupération du contenu perdu lors de création de v1.
- IMA ADPCM 4 bits : encode/décode hôte avec Python 3.12 audioop (déprécié, non embarqué) en blocs indépendants de 256 frames, prédicteur initial PCM16 exact et index 0 ; entête 4 octets/bloc, tag/longueur/index additionnels à mesurer. Format privé de test, pas WAV IMA ni implémentation C cible. ADPCM peut ajouter une perte sur la source v1 déjà compandée.
- USER : dix signaux synthétiques reproductibles, 6 secondes cumulées à 24 et 48 kHz mono. Ce ne sont ni les enregistrements usuels du looper, ni une validation d'écoute. Tester de vrais USER ensuite.
- Mesures octets, décodage hôte médiane de 30 appels par asset, SNR, RMS erreur, pic erreur. Chronos hôte incomparables à la cible ; delta lossless Python vs audioop C n'isole pas le coût codec équivalent. Aucun benchmark temps réel FM1.
- Dépendances : Python 3.12 + audioop stdlib (absent en 3.13), cc ; pas de lib DSP ni de montage audio.

```sh
cd garage/east-west-emu/pcm-compression
python3.12 bench_pcm.py --bank ../pcm-compact --out /tmp/pcm-compression-results
```

[CSV par asset](results.csv) · [résumé JSON & provenance SHA256](summary.json)

## Premiers résultats
| Groupe | Référence stockée | Sans perte (payload) | ADPCM (incl. headers blocs) | SNR ADPCM médian / pire |
| --- | ---: | ---: | ---: | ---: |
| 58 cycles | 29 696 o | 26 827 o | 7 656 o | 33,8 / 12,6 dB |
| 58 grains compact v1 | 92 800 o | 78 611 o | 48 024 o | 16,3 / 7,2 dB |
| 10 USER synthétiques, 24 kHz | 288 000 o | 143 761 o | 74 272 o | 25,3 / 7,0 dB |
| 10 USER synthétiques, 48 kHz | 576 000 o | 216 794 o | 148 516 o | 33,2 / 9,9 dB |

Ajouter les descripteurs/rates/longueurs/CRC, index et code ; 9 o par entrée est une illustration minimale, pas un format validé. V1 : LUT 512 o non incluse ci-dessus. Lossless sur v1 gagne seulement ~17 Ko de payload (cycles + codes), décode bit-exact. ADPCM économise davantage mais certains sons sont nettement dégradés (tac, U04/U08 carrés synthétiques). Éviter ADPCM sur oscillateurs/FM sauf preuve contraire et éviter la double compression. Le choix du codec n'est pas validé. Tester sur WAV/PCM maîtres avant de choisir un profil Grain et USER.
PASS : 58 IDs dont w0–w19, lecture cycles/grains par API identique aux tableaux, restitution lossless bit exact pour 136 entrées (116 v1, 20 USER), longueur/déterminisme ADPCM, cas blocs 1/2/3/255/256/257/511/512/513 et premier sample correct pour chaque bloc. Aucun remplacement du banc de parité.

## Suite de la recette du Garage
| Étape | Vérification | État |
| --- | --- | --- |
| Compression sans perte | Exactitude de chaque cycle et de chaque code grain, ID/longueur/rate inchangés | hôte PASS, format cible à qualifier |
| Comparaison ADPCM | WAV maîtres + transitoires, modulation FM, bruit, inversion, grains, pas de nivellement | essai hôte v1 + USER synthétique, écoute à faire |
| Raccord aux moteurs | EAST OSC1/OSC2 et FM, WEST carrier/FM/grain, lecture sans modification du mode ref ; lecture simultanée, changement à chaud et sans glitch | [ancien banc historique](../pcm-integration/README.md) non modifié ; nouveaux codecs pas raccordés |
| Mémoire flash/SRAM | Carte exacte, linker map, code/données, stack, pic RAM decode/old+new, fragmentation, cache/pinning, marge synthèse/FX/BIM, endurance/power-loss atomique | FM-1 non mesuré, quota 6 s à confirmer |
| Latence et charge | froid/chaud (P50/P95/max), nombre de samples simultanés, audio underruns, test 44,1 et 48 kHz | tests hôte codec seuls ; fm1-emu puis firmware |
| Persistance | SET/KIT/PRESET avec PCM usine et USER, redémarrage, source manquante, limite 10 slots/6 s, ref partagée, effacement confirmé | à développer ; aucune donnée audio supprimée |
| Sac KIT | respiration rouge légère, retour au normal, confirmation save existante non altérée, stockage des paramètres indépendant | à implémenter après budget vérifié, écoute/visuel utilisateur |
| Redmi | APK future reproduit tests d'écoute A/B, changements de sources, saturation et sauvegarde ; noter version/hash et geste validé | aucun APK livré/testé |

La branche de référence indique sources exactes EAST 0195/WEST 0036 encore non retrouvées et aucun .fwsc issu de ce raccord. Les données mémoire indiquées dans le README principal (slot app 581 KB, .data/.bss 96 KB + pool 336 KB sans WiFi, packed 464 KB partagé) ne sont pas un espace PCM libre. Les 74/149 Ko USER ADPCM et les 288/576 Ko PCM16 décompressés ne tiennent pas forcément avec les moteurs ; calculer le pire cas effectivement actif et vérifier les zones flash avant toute décision. Aucun flash, aucune fusion, aucun changement des moteurs, de leurs enveloppes ou de la DA. Aucune validation utilisateur revendiquée.

## Précisions Looper audio et saturation — 2026-12-17T16:17:57+01:00
Décisions de débrief explicites de Flying Zulu, à prendre en compte après les hypothèses précédentes ; aucune recette appareil exécutée.
- Qualité de sauvegarde USER au choix, conserver 6 s cumulées comme objectif d'étude (plus si possible), sans fixer d'emblée une réduction à 4 s. Comparer PCM 8 bits compandé et PCM 12 bits, sans perte pour les formes d'oscillation si possible ; codec/format final non validé. Temps et budget réel déterminent la capacité, pas un chiffre arbitraire.
- Looper MIDI : 128 pas conservés. Looper audio : l'idée d'un plafond fixe de 64 pas a été discutée puis écartée pour les tempos 160–180 BPM ; jusqu'à 128 pas si durée réelle et budget le permettent. Préserver les paliers automatiques de compression croissante en fonction de la durée réelle, tels que décrits dans [la spec historique](https://github.com/FlyingZulu/Atelier-zulu/blob/main/specs/ZULUTEK-LOOP.md) ; raccord et seuils exacts à retrouver/vérifier, ne pas inventer de valeurs. Le nombre de pas affiché ne doit pas être confondu avec la résolution interne de 1/64 de mesure. Une fois la dernière longueur musicale complète admissible dépassée et la limite d'acquisition atteinte, arrêter automatiquement l'acquisition ; la fenêtre de lecture quantifiée se referme sur la dernière longueur complète (ex. quatre mesures + deux pas -> quatre mesures, sans silence ajouté). Les prises volontairement plus courtes restent possibles.
- Quantification non destructive : tous les échantillons réellement enregistrés jusqu'à la limite restent dans le buffer, y compris la queue éventuellement hors fenêtre quantifiée. Par exemple s'il reste trois secondes après la borne de lecture, l'utilisateur peut les retrouver par déplacement/redimensionnement de la fenêtre dans le PCM conservé. Le comptage mémoire inclut la prise entière, pas la seule fenêtre ; ne jamais promettre de l'audio non enregistré au-delà du plafond.
- **Alerte sac KIT étendue à la réserve de capture audio effective du Looper** : une seule grande boucle, même non sauvegardée, peut épuiser la capacité de faire une autre boucle ; respiration rouge dès que la réserve pertinente devient insuffisante. Distinguer quota de capture effectif, flash USER persistante et RAM de calcul momentanée (une charge RAM sans conséquence sur la réserve ne suffit pas à déclencher l'alerte). Préserver le sac et sa secousse de validation, aucune modification visuelle hors respiration déjà demandée.
- L'utilisateur peut agir sur le réglage de compression/qualité audio existant du Looper après la prise, pour réduire réellement l'empreinte de la boucle et libérer de l'espace pour la suivante. Ne pas confondre avec le paramètre LO-FI appliqué comme effet de lecture ou aux instruments MIDI : un simple effet de dégradation n'allège pas un buffer audio. La compression choisie doit être effective sur les octets occupés, en tenant compte des lecteurs actifs, du pic RAM pendant transition et de la queue conservée ; distinguer compression flash de capacité RAM/capture. Aucun écrasement automatique ou perte supplémentaire sans décision de l'utilisateur. Si réduction irréversible, la signaler dans la bulle ; possibilité de récupération à vérifier selon copie originale/Undo, pas de promesse de restauration impossible. Aucun changement de geste, nom, position de commande ou moteur décidé ici.
- Recette cible : enregistrer longue boucle à 160/180, vérifier arrêt mémoire et lecture quantifiée ; déplacer fenêtre vers la queue conservée ; vérifier respiration sac quand une nouvelle prise ne tient plus ; changer volontairement compression de cette boucle, comparer taille avant/après et qualité, vérifier partage de source sans corruption, reprise sans glitch et retour sac à état normal si réserve libérée ; tenter seconde boucle, sans toucher la première ni les réglages MIDI. Tester paliers automatiques, réduction explicite, sauvegarde de réglages indépendante et annulation. Aucun nouveau résultat de banc, d'APK ou firmware ; à réaliser après qualification mémoire et récupération des sources de référence.
