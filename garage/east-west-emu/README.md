# Garage EAST / WEST — candidats FM-1, reprise du 16 décembre 2026

**Statut : préparation de portage, pas de binaire .fwsc livré.** Branche isolée créée sur l'audit FZuluTek 07ac397cd2580997fceb08be3516864e9d63c723 ; ce socle n'est ni EAST ni WEST. Pas de modification des DSP historiques ni de flash.

## Décisions de Flying Zulu
- Lancer les vrais packages .fwsc dans fm1-emu existant, non une façade Web qui simule le son.
- Synthèse en priorité, puis sample / Bruiiit! / enregistrement / looper audio, rythme BIM! minimal ensuite. Comparer 4, 5 et 6 voix de rythme simultanées ; commencer l'étude à quatre, pas de nombre imposé. Bribri étend les parties lourdes via Zulu Fusion.
- REC = SHIFT global ; dernière touche noire = SHIFT local seulement dans les menus. OCT−/OCT+ restent octave ; REC+OCT− → ZU, REC+OCT+ → LU. PRESETS (potard à côté d'ALGORITHM) → ZULU morph permanent, quelle que soit la page. Aucun changement de geste physique non confirmé.
- Deck : quatre banques K1–K4, 16 paramètres indépendants ; aucune écriture à la navigation, retours rapides à la page précédente et à la page de jeu sans interrompre le jeu. Raccourcis Deck, changement de banque, ASSIGN et PRESETS sauvegarde à arbitrer ; rôle SELECT/ALGORITHM à vérifier dans existant ; combinaison des deux SHIFT non fixée.
- D Probi : remonter les avancées Bribri vers EAST et WEST, en conservant les instances et les ports indépendants.

## Matrice de mutualisation — pas une liste de fonctionnalités intégrées

| BLOK / brique | source / référence | reprise commune | état / validation nécessaire |
| --- | --- | --- | --- |
| D Probi | [décision Bribri du 29 novembre](https://github.com/FlyingZulu/Atelier-zulu/blob/b3fd036ba92580b8d36087f2e624a76785a251c9/projets/bruit-bruit/decisions-fonctionnement-2026-11-29.md#dés-probi-locaux-et-dé-global) | dé local : tirage, réglages cibles/probabilités, armement au relâchement ; global : sélection puis un appel par dé ; bypass local et retrait du global distincts | contrat de routage hôte vérifié ; source de l'algorithme et des paramètres Android à retrouver, gestes FM1 à valider |
| Synthèse EAST / Turbo PCM | EAST 0183 c4bd0612c26aec34a94f9ddabfa37d51e9d21bdf ; Garage EAST 0195 | conserver moteur EAST ; profiter des corrections communes compatibles, pas substituer le moteur PCM Bribri | récupérer source 0195 exacte et comparer |
| Synthèse WEST / CANIF | WEST 0004 557748d16e5a74eb6eb67189c9af6eebcb1b9530 ; Garage WEST 0036 | conserver synthèse WEST et Modal, raccord commun si confirmé | défaut Modal signalé, comparer à réglages identiques |
| FX communs / drive | [fiche anti-clic](https://github.com/FlyingZulu/Bruit-Bruit-/blob/main/bruit-bruit/canif/2026-12-03-reprise-anticlic-drive.md) ; blobs fx.c/fx.h identiques historiquement | capsule de raccord anti-clic indépendante par instance, Delay/Réverb, LFO | anti-clic simulé, pas intégré ; banc natif et écoute requis ; pas de recopie aveugle |
| Bruiiit! / Grain / Sample | [journal Bribri](https://github.com/FlyingZulu/Bruit-Bruit-/blob/main/JOURNAL-INTERVENTIONS.md) Web v29 42bee63 | même contrat de buffer PCM et paramètres indépendants, lecture locale, enregistrement et envoi Zulu Fusion | tests Web 16/16 documentés, pas de port natif confirmé ; mesurer SRAM et flash, ne pas compter sur streaming USB sans preuve |
| Looper / transport | [passation bêta Bribri](https://github.com/FlyingZulu/Bruit-Bruit-/blob/main/bruit-bruit/beta/PASSATION-AUDIT-BETA.md) | horloge commune, play/stop, quantize optionnelle, timing conservé ; distinguer MIDI loop/audio | patch flash loop 0025 non câblé dans audit ; recette à faire ; pas de transposition des gestes tactiles |
| BIM! | même passation, 64 pas / 2×32, P-locks | noyau rythme léger, test 4/5/6 voix, ports sample et voix ; probabilité et P-locks à réserver selon coût | DRUMS audit 6 voix n'est pas BIM! ; mesures à charge synthèse + audio |
| Brain / Zulu Fusion | [contrat des ports](https://github.com/FlyingZulu/Atelier-zulu/blob/main/projets/contrat-ports-patch-zulu.md) | identifiants stables, familles signal audio / note / contrôle, instance indépendante ; contrôle FM-1 dans Bribri | éviter boucles non déclarées ; vrai raccord USB et transfert audio non démontrés |
| Turing / ARP | [carnet de santé](https://github.com/FlyingZulu/Registre/blob/main/CARNET-DE-SANTE.md) | réutiliser seulement après recette STOP / Note OFF et horloge | risque de notes orphelines documenté sur Web, pas de preuve native |
| UI / graphisme | [banque design Zone](https://github.com/FlyingZulu/Bruit-Bruit-/blob/main/bruit-bruit/BANQUE-DESIGN.md), [planche graphique d'origine](https://chatgpt.com/library?file_id=libfile_fde3_f-eb396afbae548191bb7c39d5f410465a_49eb179c2df08191992effac39907316&account_id=personal) | même famille visuelle ; réutiliser actifs validés, ne pas redessiner à l'aveugle | valider lisibilité LCD 240×240, mapping physique réel |

APK = référence moteur ; Web = référence de comportement/graphisme uniquement là où explicitement validé. Aucun transfert automatique Web vers firmware. Les corrections doivent remonter à la source commune avant propagation contrôlée. Consigner donneur, commit, version, interface, dépendances, consommateurs, tests et régressions.

### D Probi : recette de parité

Reprendre les deux variantes graphiques du D du cube de la Zone ; vérifier fichier maître et empreinte avant portage. Proposition visuelle non validée : pictogramme D monochrome, court label PROBI uniquement au menu des cibles ; état actif et bypass lisibles. Un dé par module présent (synthèse, FX, sample Grain, BIM! si présent), un dé global ; aucun raccourci de touche physique décidé ici.
1. Local : cibles configurées, probabilités de 0 et 100 %, aucune cible non choisie modifiée ; vérifier portée FX sélectionné (pas toute la chaîne), Grain seulement slot actif, BIM piste active.
2. Global : sélectionner deux ou trois dés, chacun se déclenche une fois avec ses réglages et son propre état. Retirer Grain de la sélection, il répond toujours au manuel.
3. Bypass : rien ne change dans le module en bypass, y compris au déclenchement automatique ; les autres continuent, le transport ne s'arrête jamais.
4. Appui long : armement au relâchement ; seuil et comportement automatique exact à confirmer avec donneur ; aucune affectation sur FM-1 avant validation.
5. Sauvegarde/restauration des réglages et de la sélection dans la mémoire adaptée ; format existant à retrouver avant choix du stockage.

## Direction graphique LCD (proposition pour revue, pas une façade émulée)
Reprendre les pièces de la Zone : CANIF canevas 03 retenu (04 écarté), Turbo PCM, FX v62, BIM!. Noir/blanc cassé, boutons ivoire chanfreinés, capuchons striés, index précis et accent coloré fonctionnel. Pas de nouvelle identité graphique.
- LCD 240×240 : page de jeu, paramètres des quatre K fixes sous écran d'oscillateur ou granulaire, libellé et valeur lisibles ; D visible dans le contexte où il a une portée.
- Les deux synthèses partagent l'habillage, pas les paramètres. EAST timbre/filtre ; WEST moteurs propres et modulation/grain selon code récupéré. Ne pas dupliquer cutoff s'il existe déjà sous contrôle dédié.
- Page Deck : quatre positions de banque et quatre contrôles identifiés par leurs vraies destinations ; pas de 16 petits potentiomètres simultanés.
- Page FX : FILTER → REVERB → retour FILTER avec valeurs et note tenue préservées. ZULU permanent.
- La planche d'origine et le canevas retenu servent de référentiel ; adaptation d'actifs et captures LCD à produire après récupération des sources. 

## Banc hôte livré
`zulu_controls.h` et `test_controls.c` : contrat de routage autonome, **pas** raccordé à l'application FM1, ne calcule aucun son et ne remplace pas le moteur de tirage de Probi. Les callbacks sont des témoins, aucune affectation réelle de potard. Deck 34 octets sur hôte, deux octets par paire de flags Probi (mesures ABI hôte, pas budget complet cible).
```sh
gcc -std=c99 -Wall -Wextra -Werror -pedantic -fsanitize=undefined test_controls.c -o test && ./test
```
Résultat 3 groupes PASS : octave / REC / conflit SHIFT ; 16 affectations + sélection sans écriture ; Probi local/global/exclusion/bypass. ASan+UBSan PASS avec detect_leaks=0 (LeakSanitizer incompatible ptrace dans cet environnement). Aucun test matériel, DSP ou émulation pour ce nouveau contrat.

## Préparer les deux vrais binaires
1. Retrouver source de la livraison EAST 0195 / WEST 0036 aacd04030ef93e71f135e3059066a29943833ee6, API 422. Clones des dépôts privés historiques refusés faute d'authentification Git HTTPS ; accès aux fichiers historiques via connecteur. Ne pas appeler les anciennes branches « dernières versions ».
2. Rejouer [chaîne de build éprouvée](../../docs/FM1-BUILD-FLASH-CHAIN.md) : pins upstream 8934f53, fm1-base 565fafe, BSP 7b77bfb, SDK d179b44, toolchain JieLi 20260730.1 et émulateur existant. L'audit FZuluTek 07ac397 est un précédent, pas un candidat EAST/WEST.
3. Brancher source moteur exacte et UI / ports ; intégrer les blocs communs un par un et mesurer fit SRAM et coût audio. Isoler les deux builds, produire .fwsc, sha256, map, versions et logs.
4. Dans fm1-emu, démarrage puis note et accord, changements de page, SHIFT, ZU/LU, morph, Deck, D local/global, sample/looper, rythme 4/5/6 en concurrence. WAV + captures LCD + absence de coupure, latence, pics CPU et mémoire ; vérifier les limites de mesure de l'émulation.
5. Ne proposer aucun flash ni test matériel sans accord et sauvegarde. Aucun .fwsc EAST/WEST n'est disponible produit par cette intervention.


## Règle de mutualisation confirmée par Flying Zulu (16 décembre)
BLOK similaires et compatibles : partager le BLOK complet avec états indépendants. BLOK différents : conserver chacun et mutualiser uniquement les briques/Lego réellement compatibles. EAST et WEST gardent leurs enveloppes distinctes ; le port C WEST 0021 est un témoin, pas une enveloppe universelle. Le C commun ne justifie jamais de niveler les caractères sonores. Comparer les recettes à chaque propagation.


## LCD : disposition et loupe confirmées le 16 décembre
Voir [application de la charte LCD EAST/WEST](LCD-CHARTE-EAST-WEST.md). Barre globale haute fixe, page active centrale, infos contextuelles en bas, valeur agrandie selon le pop turquoise existant. Ne pas redéfinir la charte Zulu officielle ni faire passer les cotes proposées pour une validation matérielle.


## Banque PCM commune — étude de mise à jour
Flying Zulu souhaite reprendre dans EAST/WEST la même bibliothèque PCM que Bribri, utilisable en source d'oscillation et dans Grain, ainsi que potentiellement OSC Tools/voix BIM! mélodiques. Catalogue maître retrouvé : `Bruit-Bruit-Catalogue-Turbo-PCM.html` (Library id libfile_fde3_f-b7dbff78d5588191874f2d3c53c3bc2f_49eb179c2df08191992effac39907316, version 3, 29 novembre : 20 sons Garage + 38 WAV + 19 références à retrouver, 6 454 133 octets pour le document HTML complet, pas la taille PCM brute). Les références Caustic et Bontempi ne sont pas toutes des sons prêts à intégrer ; droits de redistribution à vérifier. Conserver identifiants historiques w0–w19 et références de presets, établir manifeste maître stable commun avec format, rate, longueur, note racine, zones/boucles éventuelles, provenance/licence, checksum. Ne pas dupliquer une même donnée par lecteur/grain/OSC : accès partagé en lecture seule et état par instance. Préparer profil compact FM1 : cycles d'onde mono PCM16 (ex. 256 échantillons × 58 = 29 696 octets, illustration, pas extraction validée), courts extraits granulaires sélectionnés selon qualité et budget ; ne jamais remplacer silencieusement le WAV maître par un cycle en mode Grain. Les WAV longs/multisamples restent Bribri avec import à la demande lorsque le transport sera qualifié. `fm1-base` local indique slot app standard 581 KB, `.data/.bss` 96 KB + pool 336 KB sans WiFi ; disposition packed budget partagé 464 KB, non libre pour PCM. Mesurer taille linker réelle, RAM, débits et latence des lectures flash, accès partagés, qualité boucle/pitch/grain ; préserver priorité synthèse, sample, rythme. Ne pas présumer que les 58 sons tiennent tels quels ni que l'import USB audio est opérationnel. Aucun fichier audio ni code portés dans cette étape.


### PCM compact v1 préparée — 16 décembre
[Recette reproductible, API C et tests](pcm-compact/README.md). Catalogue original vérifié, 58 WAV jouables tous conservés sous deux représentations dérivées (256 échantillons PCM16/cycle ; 100 ms / 16 kHz compandé 8 bits par grain), 19 références sans audio listées. Données PCM originales 4 779 490 octets ; banque 123 008 octets (wave/grain/LUT), section .rodata hôte 125 568 octets, .data/.bss à zéro pour l'objet hôte. 43 cycles périodiques estimés, 15 textures dérivées. Tests C UBSan PASS (58, non-silence, IDs w0–w19, bounds, wrap, unicité empreintes). Archive privée `Zulu-PCM-Compact-v1.zip` enregistrée dans la bibliothèque utilisateur, SHA256 b70cb34d97a7df42edfd1b98284529e4533060f7bd80a26cc2641f6d2303f6c7, 169628 octets. Dépôt public : générateur et tests sans audio ; ne pas publier les 20 références Garage avant validation de filiation/licences. Reste intégration/linker/écoute/temps réel FM1, compatibilité des presets via ID, aucun .fwsc ni portage actif à ce stade.


### Publication PCM v1 — décision ultérieure
Flying Zulu autorise la banque publique. Vérification : WestPcm.java du dépôt West-Zulu contient la génération procédurale originale des 20 sons de même liste ; la filiation octet à octet reste non reconstituée. Les 58 données compactes ont été publiées dans `pcm-compact/zulu_pcm.c` avec `manifest.json` public (attributions, licences et modifications d'origine, liens privés retirés, 19 références sans audio). Lecture de retour des deux fichiers identique à leur contenu local. La restriction de publication provisoire précédente est levée sur autorisation du propriétaire du projet ; aucune licence globale CC0 imposée aux sons tiers. Code et tests publics ; intégration aux moteurs et recette FM1 restent à faire.


## Raccord PCM commun – banc C 48 kHz
[Recette, code et résultats par son](pcm-integration/README.md) : 58 × 8 chemins = 464 rendus C non nuls et distincts par chemin, ASan/UBSan PASS, témoins sans banque EAST/WEST identiques. Donneurs historiques uniquement (EAST 0186 / WEST 0021), aucune intégration aux versions 0195/0036 ni exécution fm1-emu. Glock en cycle particulièrement faible, écoute nécessaire ; la banque conserve son format compact. Voir le blocage de l’émulateur et les mesures restantes dans la recette.

## Compression et réserve USER PCM — 17 décembre 2026
[Recette, décisions, code et résultats](pcm-compression/README.md) : comparaison hôte sur les 58 cycles et grains réels de la banque compact v1 (116 entrées) + 10 USER synthétiques sur 6 s à 24/48 kHz. Restitution lossless bit exacte ; ADPCM nettement plus compact mais erreurs de timbre importantes sur certains sons, notamment transitoires. Aucun codec validé pour production ; pas de .fwsc ni nouveau raccord moteur. Hypothèse 10 slots / 6 s cumulées, conservation explicite d'une source looper, ID stable commun aux sets/kits/presets, flash + cache RAM à mesurer. Alerte mémoire : respiration rouge douce du sac KIT lorsque la réserve audio devient insuffisante, sauvegardes de paramètres indépendantes, animation de confirmation inchangée. Seuil à qualifier ; aucune UI modifiée. [Registre](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-pcm-compression.md).


## Profils audio — CPU et mémoire du granulaire — 17 décembre 2026
[Recette C, sources et résultats](pcm-granular/README.md) : lecteur commun historique et WEST 0021 hôte 48 kHz, même source 6 s NORMAL/ECO/LO-FI. 40 scénarios × 15 essais, direct mu8 bit-exact au PCM16 natif de même profil, ASan/UBSan PASS. Lecture directe 576/192/96 Ko de source sans copie complète ; décodage natif et expansion 48k augmentent le besoin mémoire ; coût CPU hôte de même ordre et pointes à qualifier sur cible. Aucun changement de fréquence du moteur réel, aucune modification de DSP production, .fwsc, APK, UI ni flash. Sources 0195/0036 et fm1-emu non établis ; tester horloge native réelle, CPU/RAM/caches, audio/FX/BIM concurrents et écoute physique. [Registre](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-granulaire-cpu-memoire.md).
