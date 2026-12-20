# Zulu Storage / BOOST R11 — endurance et tampons compacts
20 décembre 2026. Parent R10 3afc8bce8aaed8c33a691e35fe2fe1bb897eb047. Candidat Garage uniquement, aucune activation ni modification moteur. Objectif demandé : poursuivre les améliorations, sans régression. R10 demeure le témoin. WEST R29 traitement D ciblé en chantier distinct ; n'appliquer aucune modification de timbre. Bribri MK2 jamais compilée, KIT Morph R05 référence.

## Résultat principal
Deux profils à anneaux puissances de deux en réserve, et une variante compacte :
- 24 Kio par lecteur, REC 48 Kio en quatre pistes (3 également), REC 64 Kio en une/deux pistes. Pool total 144 Kio (147456 B), +48 Kio par rapport à R10, -48 Kio par rapport au grand profil 32/64. Aucun déplacement de données pendant prise; profils de compilation du banc, pas un choix produit.
- Les distances atomiques uint32 restent SPSC et les indices physiques put_off/get_off appartiennent chacun à un seul producteur/consommateur. Addition puis soustraction conditionnelle (pas de modulo/division dans le callback pour ces anneaux non puissance de deux). Réinitialisation à l'arrêt, contrôle de capacité, publication après copie et libération après consommation. Garde nouvelle REC distance > capacité, verrouille, aucun écrasement. Quanta R07 inchangés, ni conversion ni réduction de qualité automatique.
- Sur JIT seul, LCD 16 lignes fractionné en 4 × 4 lignes, même rectangle et même alternance couleur à chaque frame; chaque tranche offre un service borné hors callback. Cadence d'affichage légèrement différente : 3169 vs 3191 rectangles/60s. Priorité au plus petit temps avant vide/plein (stéréo REC vs mono lecture), rotation des égalités, **uniquement** dans le banc RAM. FatFs utilise son arbitre temporel R10 inchangé. Ne pas importer la façade de démonstration ni considérer cette expérience comme une preuve du pilote USB.
- Contrôles mono/stereo R10, layout/refus actif, tours uint32, saturation sticky, PCM exact, profils 16/24/32/48/64 autorisés dans la variante compacte si pool suffisant. Deux threads hôte, 16 MiB par anneau 24/48 Kio, fenêtres producteur/consommateur variables, compteur et curseur physiques traversent indépendamment les limites, 32 MiB exacts par profil O2 et ASan/UBSan. LSan indisponible. Aucune modification du processeur audio.

## JIT réel SDK FM1-live 0.6.0 240 MHz, LCD temporisé
Charge constante : EAST historique + Ring/Multi/Pulse R39, 4 mono + REC stereo 44,1 kHz; stockage synthétique RAM (pas de clé USB). R10 60s pic 4210us, 68% lissé, statiques 139572 B. R11 pic 4210us partout sur ces essais (72,5% bloc), zéro SDK xrun ou starved, **mais** cela ne signifie pas zéro manque PCM (contrôles négatifs).
| Variante | Forçage service | durée | Min lecteur B | Max REC B | vide PCM | hash export |
|---|---:|---:|---:|---:|---:|---|
| R11 contrôle 16/32 sans fractionnement | 110ms | 12s | 0 |31744|13|NON|
| 16/32 LCD 4 lignes | 0 |60s|7680|13312|0|exact|
| 16/32 LCD 4 lignes |110ms|12s|0|30720|7|NON|
| 16/32 LCD 4 lignes, urgence |110ms|12s|0|31744|13|NON|
| 16/32 LCD 2 lignes, urgence |110ms|12s|0|31744|7|NON|
| 32/32 |0|60s|22528|14336|0|exact|
| 32/32 |110ms|60s|11264|31744|0|exact (1024 pending)|
| 32/64 |0|60s|25088|15360|0|exact (2048 pending)|
| 32/64 |180ms|60s|9216|46080|0|exact (1024 pending)|
| **24/48 compact** |0|60s|16896|15360|0|exact|
| **24/48 compact** |110ms|60s|7168|33792|0|exact|
| **24/48 compact** |180ms|60s|1536|45056|0|exact|
Forçage périodique 3s, service interdit à partir de la phase 900ms. Les délais réels de service mesurés sont plus longs (compact : nominal 81,49ms, +110 =184,63ms, +180 =254,20ms). Dans les trois essais 60s compact, 10 460 160 octets drainés FNV1a oracle exact, 0 restant, 0 wrong/pushfail/nonfinite. Pas de preuve de seuil matériel. R11 32/32 saturé à 96,88% avant push sous 110ms, 24/48 à 68,75% et réserve lecture 7168 B. Sous 180ms compact, 91,67% avant push, 1536 B lecture (17,4ms mono) : marge fragile ; grand profil 32/64 conserve 9216 B. RAM statique totale compacte 188764 B (+49192 B vs R10, -49112 B vs 32/64), 32/32 205108 B, 32/64 237876 B. Heap/stack, autres BLOK et appareil non comptés. **Préférer tester 24/48 pour la prochaine recette**, ne pas l'admettre ni l'imposer; R10 conservée.

## Hôte FatFs et moteurs existants
Même SDK et délais modélisés R10 (600us commande, 500us secteur); R28 véritable WEST 48k et EAST historique 44,1k, deux bus indépendants et stockage 44,1k; pas de routage master de leurs sorties, pas de test WEST N2 complet ni R29 D2. Echantillon checkpoint 8192 blocs: mêmes hashes 31 bits EAST 665956101 / WEST 632304177 et 2282614 trames WEST que R10 dans tous les cas (indicateur, pas preuve exhaustive des timbres). 24/48 : 4 pistes 60s 10613760 B exacts; 1/2 pistes REC64 10611712 /10612736 B exacts; FAT fragmenté 4 pistes 10613760 B exacts; 10 min 105869312 B exacts, quatre sources intactes, perte volontaire suivante finale absente. 10 min cinq dépassements de budget wall-clock hôte (pic 577888 ticks, 24,08ms); 32/64 deux dépassements sur 10 min. Charge nom. 60s 0 dépassement compact et 32/32. Ne pas assimiler hôte à DSP matériel ni conclure à non-régression temporelle intégrale, pas d'APK. Aucun changement de son validé; R10 et R29 intacts.

## Bribri
Rejoué le vrai relais C11 R06b **sans changement** avec les flux PCM authentiques R03 Web enregistrés en R10, SHA256 identiques aux preuves R10 (pas de nouvelle exécution Web). Retards répétés toutes les 3s, ACK séquence/session et exactitude de chaque float. 44,1k : 1200 et 1400ms complets; 1450/1500ms saturation explicite, préfixes respectivement 327680/65536 trames exactes. 48k : 1100/1200ms complets; 1300/1350/1400ms saturation explicite, préfixes 204800/204800/65536 trames exactes. Effet de phase des paquets et reste partiel : 8 ×8192 frames ne garantissent pas la durée nominale pleine lors de reprises. Recommander alerte avant saturation, ne pas augmenter automatiquement le pool. Nominal R10 800ms conservé; pas une garantie Android. R05 KIT Morph reste référence. Aucun transfert Web vers APK ni admission R06b.

## Reproduction et intégration
R11 scripts : à placer dans un nouveau r11/ du même espace de travail organisé avec les sorties vérifiées R07/R08/R09/R10, SDK et donneurs épinglés R10; R10 hwest32/fixture.c et hfrag/fixture.c. REPLAY.sh assemble les commandes exercées, non relancé entièrement en tant que script; variantes individuelles exécutées. Le garde host-only du script replay évite de compiler la fixture hôte as native; sans effet sous PLAT_HOST. La durée wall-clock et le nombre de frames simulées peuvent varier. RESULTATS.txt conserve les contrôles négatifs, erreurs d'hypothèse Bribri, erreur de fixture unitaire corrigée, et interruption disque temporaire suivie de reruns. Les 512MiB images FAT de travail sont recréées, ne pas conserver les fixtures inutiles. Ne jamais présenter ces preuves comme appareil testé.
- Pour FM1 : qualifier la RAM totale, port concret USB physique, lecture/écriture simultanées FAT fragmentée, déconnexion/Stop/recapture, protection REC, vrais propriétaires; réutiliser seulement après tests.
- WEST : native R28/R29 avec cadence explicite et N2, pas de substitution au rendu validé; EAST : pas de changement de synthèse.
- Bruit!Bruit! : vraie première APK MK2 Redmi API29, writer asynchrone, seuil d'alerte par marge et mesures avec Looper/FX/Scratch/Grain/KIT Morph et REC, préfixe exact et refus publication partielle. Ne pas imposer de politique audio.
- Rejouer règles de non-régression et obtenir feu vert de Flying Zulu avant fusion, intégration ou changement des profils. 
