# Zulu Storage / BOOST R12 — marge, protection REC, raccordement
20 décembre 2026. Parent R11 bcc6b86fdaf41f1eeb17a363b23e9fae8b9a61b3; R10 référence. Accord pilote « Occupe toi des priorités ». Candidat Garage, aucun changement produit, aucune activation/flash. R30 WEST D2 approuvé et EAST Ring POST R01 distincts, pas de substitution. Bribri MK2 jamais compilée, KIT Morph R05 référence.

## 1. Réserve et essais rejetés
- R11 24/48 Kio en 4 mono + REC stereo : 144 Kio PCM. R12 26/52 Kio = 156 Kio (+12 Kio); 28/56 = 168 (+24 Kio); 64 Kio REC conservés pour 1/2 pistes, allocation statique avant prise. Même curseur SPSC R11 sans division, mêmes quanta R07, aucun déplacement/alloc pendant jeu; formats mono/stereo identiques.
- Testé rafales de service RAM hors ISR, 1→2/4 quanta, tranche LCD 4/2/1 lignes, budget observé entre quanta. Parfois réserve améliore, mais dégrade cadence du LCD : b4 511 vs b1 606 rectangles/12s. Avec urgence adaptation 160/200ms, erreurs lecteur (13/8 vides), mauvais hash et backlog ou 23552 B non drainés en nominal u160normal; **rejeter**. Garder ordonnanceur R11, pas de burst ni politique urgente dans le candidat 26/52. FatFs arbitre R10 inchangé.
- Test pure C pression : 8532 cas + frontières par O2 et ASan/UBSan, 50/20ms FM1 et 100/50ms Bribri uniquement diagnostics (aucun automatisme, aucun nouveau profil produit). Marge en trames complètes *après bloc courant* et validation entrées. SPSC 4×16 MiB exacts sur 26/28/52/56 Kio par profil O2 et ASan/UBSan; tests layout, refus actif, wrap uint32/curseur et saturation sticky exacts. LSan indisponible.

## 2. JIT FM1-live 0.6.0 240 MHz
Stockage synthétique RAM, LCD temporisé, EAST historique + Ring/Multi/Pulse R39, 4 mono + REC stereo 44,1 kHz. Tous profils p* avec mesure pression (hors essais burst). Pic SDK 4208us (~72,5% bloc), CPU lissé 68%, zéro xrun SDK et starved; distinct de manque PCM. Forçage service périodique 3s, phase 900 ou 1337 ms; délais effectifs dépendants de phase et scheduling. Ne pas déduire une garantie USB.
| Profil | Forçage (phase) | Durée | min lecteur B | max REC B | min marge après bloc (frames) | warning/crit (blocs) | PCM |
|---|---|---:|---:|---:|---:|---:|---|
|24/48|180 (900)|60s|1536|45056|512|125/19|exact|
|26/52|0|60s|18944|15360|9216|0/0|exact|
|26/52|180 (900)|60s|3072|46080|1280|41/0|exact|
|26/52|180 (1337)|60s|3072|46080|1280|33/0|exact|
|26/52|210 (1337)|60s|512|51200|0|153/30|exact, marge critique|
|28/56|180 (900)|60s|5120|46080|2304|0/0|exact|
|28/56|210 (1337)|60s|3072|50176|1280|68/0|exact|
|26/52|240 (900)|12s|4096|44032|1792|6/0|exact|
|28/56|240 (900)|12s|6656|43008|3072|0/0|exact|
|26/52|300 (900)|12s|0|52224|0|41/33|REJET, 22 blocs vides, wrong 1622528|
Les positifs ont zéro empty/wrong/pushfail/nonfinite, oracle FNV exact pour octets drainés, backlog final 0–2048 B (frontière 60s, pas finalisation FAT). Forçage 240ms ne signifie pas un gap plus grand que le cas 210ms; phase différente, durée courte. 26/52 sous 180ms max gap 260,32ms, lecture min doublée vs 24/48 (1536→3072 B); marge après bloc de 11,6→29,0 ms et 19→0 blocs critiques. Sous 210ms 26/52 fragile malgré exactitude. 28/56 plus de marge, pas une admission. RAM statique totale 201068 B = 196,4 Kio (173220 pool +24440 .data/.bss +3408 .ramtext) pour 26/52; +12304 B vs R11 compact 188764, -36808 B vs R11 grand profil 237876. 28/56 213356 B. Pas bilan RAM réelle avec autres BLOK/stack/heap. 
**Proposition pour prochaine recette** : 26/52 comme candidat équilibré, 28/56 comme réserve, 24/48 et R10 témoins; ne pas adopter automatiquement. Garde finalisation testée sur hôte séparément (pas intégrée au binaire JIT mesuré).

## 3. Hôte réel SDK FatFs : protection et reprise
Délais modélisés 600us commande, 500us/secteur, R28 WEST 48k et EAST historique 44,1k rendus séparément du mix stockage. 26/52 10 min : 105868288 B exact (26467072 frames), zéro dépassement wall-clock observé sur ce run (r08_peak 108304 ticks). Quatre sources intactes; perte forcée, refus relecture avant STOP, CAP1.WAV absent; nouvelle prise CAP2 exacte 543744 B. 4 pistes fragmentées 60s exact 10613760 B et reprise 543744; une/deux pistes REC64 10611712 B chacun et reprises 542720/543744. 28/56 60s capture et reprise exactes, 1 dépassement wall-clock hôte. Signatures checkpoint EAST 665956101 / WEST 632304177 / 2282614 trames WEST identiques R10/R11; pas preuve exhaustive du rendu ni qualif R30. 
- FatFs protocole SDK modèle SD : O2 et ASan/UBSan, 4 scénarios (saturation sticky et refus ancien nom; conflit de nom final préserve fichier « KEEP »; retrait simulé pendant finalisation; manque d'espace réel FAT via préallocation, court write). Dans tous les cas, pas de nouveau WAV final illégitime; ancien WAV exact, nouvelle prise exacte après libération/reconnexion. 
- Correctif supplémentaire **finish_guard.py** : garde de publication failed sticky même si rename/close/sync/finalisation échoue, effacée uniquement par open réussi. Test mêmes 4 scénarios O2 + sanitizer, capture fragmentée hôte 60s + perte/reprise (10613760/543744 B exacts, 0 dépassement), originaux intacts. Pas de modification du comportement audio, ne pas annoncer un mécanisme transactionnel garanti par FAT; perte alimentation physique non testée.

## 4. Bruit!Bruit! et raccordement
R06b relais inchangé, flux authentiques Web R03 issus R10 SHA vérifiés (aucune nouvelle exécution Web). Mesure marge réelle avec slot **partiellement rempli**, 800ms aucun warning ni crit. 44,1k à 1400ms et 48k à 1200ms parcours exacts avec alertes; saturation voulue 1450ms/1300ms, préfixes 327680 /204800 trames exactes. Dernier franchissement warning avant saturation : 4608/4864 trames (104,5/101,3ms); critical 2304/2560 (52,2/53,3ms). Alerte calculée côté producteur, pas délai de livraison UI prouvé. Après chaque scénario, session suivante 1s exacte, stale ACK refusé, fin partielle exacte. Pas de modification recette Android, ni promotion R06b. Voir RACCORDEMENT.md : dernières références R30/EAST Ring POST, cadre FM1 44117,647 physique/44100 API, 48k WEST, architecture et seuils non imposés, APK MK2/owners et vrai port USB toujours à établir.

## Reproduction
REPLAY.sh regroupe commandes exercées, script global non relancé entièrement; tests individuels et logs joints. Placer fichiers dans r12/ avec arborescence exacte des sorties R07–R11 documentées; donneurs/SDK épinglés R10/R11. Résultats wall-clock peuvent varier. Script supprime uniquement images FAT de travail après vérification. Corriger toute divergence avant activation; pas de fusion ni flash. 
