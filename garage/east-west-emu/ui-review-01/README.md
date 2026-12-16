# EAST / WEST — UI REVIEW 01, Garage (16 décembre 2026)

**Banc graphique SILENCIEUX**, pas un firmware musical ni une version flashable.
Les deux apps sont compilées et exécutées par le simulateur hôte officiel fm1-base, source
565fafe3fe2f2ea08fd56d0f0aa1bca60e86dd53 (MPL-2.0). Le rendu C emploie les primitives
RGB565 du SDK, des bandes 240 px (48 + 119 + 73), les glyphes 5×9 PixFont de FZuluTek
audit 07ac397, des bitmaps réduits des vrais logos Bribri. EAST et WEST partagent ce renderer ;
leurs pages VOICE et ENV présentent des contrôles distincts d'après l'archive
WEST 0021/EAST 0186 bdcdda80c76409e88b4e7ea0bba4d4166d82813a, **non** des moteurs
actuels 0195/0036 introuvables. Le port C témoin WEST reste isolé, inchangé.

## Reproduire sur Linux
```sh
sh build-review.sh /chemin/fm1-base
```
Le script fabrique deux apps dans .build avec les noms *-UI-REVIEW et exécute la recette
en utilisant le vrai simulateur hôte; les PNG 240×240 et les logs sont dans .build/{east,west}/shots.
Ne pas invoquer le build device, ne pas distribuer ni flasher un .fwsc de ce banc.
Le nom ID dans fm1.toml appartient au modèle hôte, pas à une identité de firmware approuvée.

SELECT, FX, ENV, GLO, EDIT etc. dans cet adaptateur sont des commandes **de revue**,
et non une nouvelle affectation du panneau. Seuls REC+OCT, octaves sans REC, PRESETS/ZULU
permanent correspondent aux décisions; HOME aller/retour testé comme proposition.
Double shift : pas d'arbitrage inventé. Deck 4x4 initialisé désassigné; pas de routage
vers le moteur. D Probi n'est pas couplé (contrat distinct existant).
TURING et LOOP montrent activations de test et logos, pas des générateurs audio.
BIM 4 pistes, SAMPLE, LOOP, ENV, FX, GRAIN (non représenté séparément), courbes et valeurs
normalisées sont **des scénarios graphiques** : les courbes ne sont pas un analyseur DSP,
les unités exactes, la mutation et les mappings restent à relier au véritable état moteur.
La gamme personnalisée ZULU JAZZ est une donnée de test, pas une gamme enregistrée.
Jauge élastique : stimulus connu de test, unipolaire et bipolaire. En production, lire
les valeurs effectives du moteur, jamais dériver de la phase de cette fixture.
Scanlines très légères sur fond de zone centrale, réglage optionnel à raccorder.
Pictogrammes complets Turing, Loop et Sample intégrés à l'entrée de page en affichage
temporaire (durée provisoire 1 s); les mini-logos Turing et Loop sont liés aux flags
du banc, l'inventaire/stylisation des autres est différé. Logo Brain extrait mais non relié.
Ne pas considérer ces maquettes comme des pages de jeu finales.

## Résultat de test
Deux compilations hôte réussies. 33 assertions par moteur (66 au total), 28 captures par moteur
(56 au total). Vérifiés : quatre contrôles actifs, retrait des accents, bornage, navigation,
HOME, REC+OCT sans modification d'octave, double shift non arbitré, morph persistant par page,
Scale standard/personnalisé/off, flags Turing/Loop, Deck 4 banques. Pas de test audio,
web WASM (emcc absent), émulateur CPU fm1-emu (.fwsc non produit), appareil physique.
Registre et charte conservent les prochaines validations. Ne pas flasher.

Sources logos: Turing-Logo-Complet.png, Turing-Logo-Compact-Negatif.png,
Loop-OOP-Transparent-Blanc.png, Loop-Logo-Etiquette-Negatif.png,
Sample-Logo-Cassette-Pochoir-Negatif.png, Brain-Logo-Compact.png,
dans Zulu System/Bruit!Bruit!/Graphisme. Adaptation bitmap non destructive.


## Référence graphique commune des potentiomètres — décision du 16 décembre 2026

Flying Zulu valide le modèle visuel des Tools et demande son uniformisation avec le Pedalboard, sur EAST et WEST, partout où ce type de potentiomètre circulaire est employé. Une brique graphique paramétrable commune, pas de duplications indépendantes par page.

- Valeur de base : secteur rempli de la couleur stable du module/effet ou du paramètre selon la palette de la page ; secteur restant noir. Toute commande de même module utilise sa couleur, pas de remplissage gris arbitraire. OSC turquoise, ENV ambre, LFO rose dans la maquette de revue.
- Un seul contour très fin, blanc cassé clair, sans bague métallique épaisse ni anneaux superflus. Repère radial blanc bien marqué ; lorsqu'un contrôle est effectivement manipulé, inversion et agrandissement léger sans recouvrement, repère noir légèrement plus épais que le blanc (proportion validée 5 / 5,4 dans la maquette de page principale, à adapter à la taille native).
- Modulation indépendante : arc élastique coloré de la valeur de base à la valeur effective, extensible et rétractable, unipolaire ou bipolaire ; plus épais que le contour. Point lumineux centré et identifiant LCD sous le point, couleur de la source. Une modulation ne déclenche pas l'inversion et ne recolore pas la jauge de base. Exemple : REL d'ENV ambre, arc L2 rose ; PHASE du LFO rose, arc L1 turquoise.
- Même composant et mêmes proportions relatives en miniature, en vue étendue, sur les pages de jeu, le Deck, les outils et pédales qui utilisent ce modèle ; préserver les textures de cadrans déjà validées quand pertinentes et ne pas remplacer les contrôles spécialisés (cadrans des labos, grille Brain, etc.). Pour la parité APK/émulateur/FM-1, vérifier le rendu natif RGB565 240×240, en particulier le contour (cible à tester : 1 pixel natif) et la lisibilité de l'arc. Aucun changement de geste, mapping, ports ni moteur.
- Différence de façades : pédales avec motifs et LCD sous les boutons en miniature ; Tools métal brossé sombre avec LCD au-dessus des boutons, petit bandeau coloré type Dymo embossé, nom des RACK 1/2/3 en LCD numérique intégral, aucun contour extérieur clair. Les 24 propositions de motifs Pedalboard ont reçu un accord visuel pour le moment.
- Recette à exécuter lors de l'intégration : valeurs 0/50/100 %, même module et changements de module/page, modulation positive/négative/unipolaire, plusieurs boutons manipulés simultanément sans collision, absence d'inversion sous modulation seule, comparaison miniature/étendue, 1/2/3 modules, EAST/WEST. Vérifier les vraies valeurs moteur et les dimensions natives ; ne pas déduire une validation matérielle d'une illustration.

**État** : décision de design, pas implémentée dans le renderer de UI REVIEW 01 qui dessine encore l'ancien knob. Ni firmware ni APK ni moteur modifié ; aucune nouvelle recette.


## Pow! — raccourcis validés en conception le 16 décembre 2026

- Depuis le jeu normal, FX ouvre le Pedalboard, SEL le Deck personnalisé, REC+SEL ouvre Pow!, REC+SEQ ouvre les Snapshots (remplace les affectations historiques contradictoires).
- Dans Pow!, les dix boutons FX, SEL, ENV, LFO, EDIT, HOME, SAVE, ARP, SEQ, PLAY/STOP deviennent, dans cet ordre, les dix déclencheurs d'effets Punch-in personnalisables. Le clavier entier reste jouable. REC reste le Shift et ne déclenche aucun Pow!.
- GLO seul = D Probi de Pow! ; prévoir également un D Probi disponible comme module chargeable dans Tools, sans en imposer une instance permanente ni multiplier les déclencheurs. Réutiliser la brique D Probi, respecter le périmètre, bypass et exclusions à définir pour Pow!. Pas de nouvelle implémentation du hasard ici.
- REC maintenu + maintien du bouton FX/SEL/ENV/LFO/EDIT/HOME/SAVE/ARP/SEQ/PLAY-STOP concerné ouvre la vue de réglages de son Pow!, sans le déclencher. Un maintien sans REC doit rester disponible pour jouer l'effet ; ne pas ouvrir les réglages sur ce geste.
- Sortie : REC maintenu + double appui bref sur SEL. Distinguer ce geste de REC+maintien de SEL (édition de Pow! 2). Ne pas déclencher Pow! 2 ni quitter du fait d'une ambiguïté ; seuils temporels et arbitrage à qualifier au banc, pas de durée arbitraire validée. Restaurer les commandes normales en quittant. REC+SEQ ouvre les Snapshots hors Pow!, dans Pow! REC+maintien SEQ édite Pow! 9.
- Les Pow! doivent rester capturables dans les Snapshots et les kits : affectations, réglages et états mémorisables ; vérifier la sémantique précise des effets momentanés/maintenus au rappel et à la sortie avant raccord, préserver les décisions antérieures. Aucun changement de geste de transport/Looper hors Pow!.
- Référence d'usage à étudier : GlitchBud (déclenchement musical, tenue, synchro, sortie propre). Ne pas copier l'interface ni supposer la disponibilité native de tous ses effets. Catalogue exact, déclenchement simultané, verrouillage, routage, D Probi et budget CPU restent à qualifier.
- Recette future : entrée REC+SEL normale, 10 boutons, clavier et polyphonie préservés, aucune activation parasite lors de Shift, appui prolongé de jeu, édition des dix slots dont SEL, double appui de sortie, restauration des raccourcis et capture/rappel kits/snapshots. Ne pas modifier le moteur existant lors de cette revue.

Vue étendue Tools : LCD en haut, quatre knobs alignés en bas, étiquette Dymo sous les knobs, contour noir renforcé autour des lettres ivoire. Miniature inchangée. Validation graphique seulement.



## Mise à jour des décisions de jeu — 16 décembre 2026

Les décisions suivantes remplacent seulement les affectations ou dimensions antérieures incompatibles. Pas de nouveau code ni de test logiciel à ce stade.

### Deck et Pow! superposables (remplace le Deck 4×4 et le raccourci d'édition SEL ci-dessus)
- Deck/widget permanent, SEL bouton active/désactive hors Pow!. Six banques de cinq commandes (encodeur SELECT + K1–K4), soit trente emplacements. ALGORITHM sélectionne la banque, assignations initialement identiques tant qu'elles ne sont pas explicitement changées, valeurs mémorisées par banque. Conserver ZULU permanent.
- Pow! est un mode indépendant : REC+SEL pour entrer ; clavier jouable, les 10 boutons FX, SEL, ENV, LFO, EDIT, HOME, SAVE, ARP, SEQ, PLAY/STOP jouent les dix Pow! dans cet ordre. GLO déclenche D Probi. REC reste le Shift. REC+maintien d'un bouton Pow! ouvre ses paramètres sans déclencher l'effet.
- Arbitrage du slot 2 (SEL) : en mode Pow!, REC+SEL maintenu sans tourner ALGORITHM bascule le Deck au relâchement. Si ALGORITHM tourne pendant cette combinaison, ouvrir l'édition de Pow! 2 sans changer banque ni état du Deck. REC+double appui bref SEL sort de Pow!. Les timings de reconnaissance restent à définir/mesurer. Ne pas déclencher une action avant arbitrage. REC+SEQ ouvre les Snapshots en mode normal ; dans Pow! REC+maintien SEQ édite Pow! 9.
- Les modes restent actifs même si leur vue est masquée : icônes persistantes dédiées dans la barre d'état. Retour contextuel immédiat de la vue Deck quand on manipule ses commandes, Pow! quand on joue un effet ; retour automatique vers dernière page synthé après inactivité, défaut 1,8 s. Pendant tenue/rotation, maintien de la vue ; édition volontaire reste ouverte. GLO menu global : temporisation réglable, y compris 0 (retour au relâchement), 1 s, 1,2 s et 1,8 s ; préférences indépendantes Deck/Pow! proposées. Pas de raccourci de bascule d'affichage supplémentaire.
- Pow! : inspiration fonctionnelle GlitchBud, effets courts, buffer(s) circulaire(s) partagé(s) par source, indépendamment des têtes de lecture. Sélection des sources cumulables par effet : SYNTH, SAMPLE, DRUMS, LOOP, ALL ; préserver le son des autres bus. Assignations/réglages dans kits et Snapshots, vérifier rappel d'états momentanés. Priorité synthèse puis sample puis drums. Mesurer mémoire, charge, transitions sans clic, superposition. Catalogue de dix effets de la maquette seulement proposition. D Probi disponible aussi comme Tool chargeable, pas d'instance obligatoire.

### Loop devient le séquenceur commun et les drums deviennent quatre voix polyvalentes
- Décision de Flying Zulu : un moteur commun d'événements pour séquencer/looper synthé et drums, plus capture/playback audio, mêmes gestes et outils d'édition compatibles ; ne pas créer un deuxième moteur séquenceur BIM!. Réutiliser les fonctionnalités pertinentes de BIM! (P-locks, timing, vélocités, etc.) en contrôlant leur disponibilité. Audio plus court sur FM1 que sur APK ; capacité réelle à mesurer, pas de promesse de RAM/flash. Quatre voix drums monophoniques indépendantes, pas de DSP par touche.
- Mode mélodique d'une voix et mode multiple : 20 touches = D1 blanches 1–5, D2 blanches 6–10, D3 blanches 11–15, D4 noires 1–5, de gauche à droite. Chaque touche = note libre (octave/intervalle indépendants) + mini-Snapshot local de la voix (source/texture/enveloppe/filtre/drive/etc. selon ports réels). Pas d'état synthé principal, FX global ou tempo dans ce mini-Snapshot. Dernière noire = Shift interne ; Shift noir + touche ouvre l'édition locale, sauvegarde de la variation. Kits mémorisent la table. Pas de duplication de samples ni de moteurs ; transitions sans clic à tester. Enregistrement événementiel des variations réellement jouées à prévoir.
- **Finger Drumming, layout choisi et essayé physiquement par Flying Zulu :** D1 noires 1,2,3 ; D2 noires 4,5,6 ; D3 blanches 1,2,3 ; D4 blanches 4,5,6. Dans chaque trio : Normal, Mutation, Random, dans cet ordre. Normal = son fixe de la voix ; Mutation = timbre variable en s'appuyant sur les mini-Snapshots (conserver note de base), Random = tirage parmi les cinq mini-Snapshots de la voix. Le joueur a testé la disposition de ses doigts sur le clavier réel et la valide pour son écartement/ergonomie. Ce test n'est pas une validation logicielle ni audio. Les autres touches restent libres, Shift noir préservé. Ne pas réintroduire l'ancienne proposition de quatre noires directes + huit blanches alternées.
- Vérifier les règles de monophonie et remplacement, retrigger, transition de source, notes et paramètres capturés, déterminisme du rappel/lecture, D Probi et ergonomie de changement de modes avant tout raccord au moteur. Les durées, capacités et exactitude DSP de la source actuelle restent à établir.



### Correction fondamentale LOOP et HOME — Flying Zulu
- HOME hors Pow! : cycle SYNTH → AUX (nom de travail pour la voix oscillateur/Tools) → BIM! → LOOP → SYNTH ; conserver dernière page et réglages par espace ; aucun arrêt de son/boucles lors d'une navigation. Dans Pow!, HOME reste déclencheur du slot 6.
- BIM! est le nom de l'instrument rythmique. LOOP assure le séquençage et l'enregistrement communs, sans supprimer les fonctions spécifiques de son looper.
- **Correction explicite de Flying Zulu : 8 boucles indépendantes, chacune divisée en 16 tranches (128 au total). Les 16 touches blanches correspondent aux tranches de la boucle sélectionnée en mode LOOP et non à 16 slots.** La maquette à 16 slots et la proposition de remplacer les tranches par 16 pas sont écartées. Le document historique ZULUTEK-LOOP.md du dépôt FZuluTek au commit 07ac397 décrit un modèle à 16 slots ; il ne fait pas foi pour ce projet face à la correction explicite. Rechercher la source exacte du looper 8×16 avant modification.
- Deux modes d'utilisation distincts à préserver : LOOP (manipulation/jeu des 16 tranches) et GATED LOOP (fonction Gate, rapprochée du séquençage). Ne pas confondre l'adressage des tranches avec les pas de grille. Gestes exacts de Gate, relation phase/retrigger, choix des 8 boucles et raccourci de bascule à confirmer avec Flying Zulu et la source existante. Pas d'augmentation arbitraire du nombre de slots ni substitution du moteur.
- Aucune mise en œuvre ni recette audio/émulateur effectuée dans cette revue.


### Décisions suivantes — GATED LOOP : jeu, édition et arrangement des blocs (16 décembre 2026)

- Sources Bribri retrouvées : [préparation séquenceur](https://github.com/FlyingZulu/Bruit-Bruit-/blob/8580a060804c2e28cae0c2400909827510c92cf2/bruit-bruit/looper/preparation-sequenceur.md), [Fold audio](https://github.com/FlyingZulu/Bruit-Bruit-/blob/8580a060804c2e28cae0c2400909827510c92cf2/bruit-bruit/looper/audit-fold-audio.md), [décisions couches et Merge](https://github.com/FlyingZulu/Bruit-Bruit-/blob/8580a060804c2e28cae0c2400909827510c92cf2/projets/bruit-bruit/decisions-fonctionnement-2026-11-29.md#3-looper--couches-et-merge). Fold audio retire le temps des tranches écartées, microfondus, 9 tests Web historiques, pas de validation FM1. Conserver les fonctions originelles (choke/leader, One-shot, mute avec phase selon mode, merge éditable/audio, overdub). BIM! a repris historiquement le séquenceur du Loop, pas l'inverse.
- 8 slots indépendants et hybrides : audio + notes + CC/P-locks de plusieurs destinations coexistants, overdub dans le même slot, chaque événement conserve sa cible, timing, note/durée ou valeur. Édition locale par slot, pas, cible et paramètre ; ne pas imposer des P-locks identiques aux destinations. Enregistrer à la volée puis éditer pas à pas ; quantification optionnelle. P-lock valeur du pas, CC/motion enregistrement continu. UI : notes en lignes horizontales (hauteur/durée), CC en traits continus fins, waveform audio ; couleur de la source, pas du type de données. Affichage adapté au contenu ; replier/déplier les vues du MIX ne doit pas être confondu avec le Fold musical.
- MIX global : navigation matricielle par boucle (ses paramètres) ou par paramètre commun (volume, pan, pitch, mute, choke etc. pour les huit). K1–K4 en deux groupes possibles. P-locks édités localement, jamais via matrice globale. Voir aussi les règles BIM! : Pitch K1, Decay K2, couleurs stables de voix D1 ambre, D2 rose, D3 turquoise, D4 vert.
- **GATED LOOP : jusqu'à 8 blocs de 16 pas stockables dans chaque slot, chacun de longueur indépendante 1–16 pas.** La durée effective est la somme des longueurs des blocs joués, sans silence des pas masqués ; polymètres possibles entre slots. 128 pas stockés maximum par slot, distinguer la durée de la chaîne de lecture avec répétitions (limite à définir). Conserver si possible les pas masqués lors du redimensionnement (proposition non destructive). Le LOOP classique conserve 16 tranches de découpage, pas 128 tranches.
- Vue globale 2 colonnes de 4 blocs (par bloc 16 cellules, disposition 2×8 proposée) et vue détaillée de 16 pas ; bloc sélectionné distinct de celui réellement lu (témoin clignotant). En GATED LOOP : les 8 premières noires adressent les 8 blocs, 16 blanches adressent leurs pas ; dernière noire Shift interne, MONO et POLY les deux autres noires (SDK vérifié 16 blanches / 11 noires). Shift noir + blanche ouvre l'édition P-lock du pas. Les huit slots restent des conteneurs distincts : sélection de slot et sélection de bloc ne doivent pas être confondues.

#### Raccourcis d'arrangement — validés par Flying Zulu
| Geste en mode GATED LOOP | Effet attendu |
| --- | --- |
| MONO maintenu + noire 1–8 | Ouvrir les réglages du bloc ciblé et régler sa longueur exacte 1–16. Potentiomètre précis à confirmer. |
| POLY maintenu + noire 1–8 | Jump instantané vers le début du bloc ciblé, sans attendre la quantification ; le décalage temporel résultant est voulu. |
| Shift noir + POLY maintenus + noire 1–8 | Basculer l'activation du bloc. Les blocs désactivés sont exclus de la chaîne, sans effacement de leur contenu. Exemple : ne lire que blocs 4 et 5. |
| Shift noir + MONO + POLY maintenus, puis taps sur les noires 1–8 | Enregistrer l'ordre de lecture ; chaque appui ajoute le bloc à la nouvelle chaîne, répétitions autorisées (1,1,3,2 par exemple). Appliquer la chaîne au relâchement de la combinaison, pas au fil des taps. |
| MONO + POLY maintenus ensemble 1 seconde, sans Shift | Annuler la dernière manipulation d'arrangement (Undo). Ne pas déclencher cette action lorsque Shift est maintenu ou pendant l'enregistrement de la chaîne. |

Par défaut ordre 1→8. La sélection seule n'interrompt pas la lecture. Chaque geste doit être contextualisé au GATED LOOP et ne pas modifier les autres modes. À préciser avant implémentation : comportement si tous les blocs sont désactivés, si sélection d'un bloc désactivé lors du jump/chaînage, capacité maximale de chaîne avec répétitions, point précis de reprise après jump et portée d'Undo (dernière opération d'arrangement). Priorité des combinaisons à trois touches, une seule transaction par geste ; aucune action parasite sur les combinaisons à deux touches pendant le montage. Vérifier phase, Note Off, CC, déclenchements audio et notes tenues aux sauts, pas de clic ni note bloquée ; lecture des autres slots indépendante. Aucune modification du moteur ni validation technique réalisée lors de cette conception.


#### Rectification reset et sauvegarde des arrangements — Flying Zulu
- Remplace le sens historique « Undo de la dernière opération » de MONO+POLY : maintien 1 s des deux touches sans Shift = restaurer l'ordre naturel 1→8, conserver le masque actif/muté. Les blocs mutés ne sont pas réactivés.
- Shift noir+MONO+POLY maintenus sans aucun tap de bloc = réinitialiser l'ordre naturel ET réactiver tous les blocs ; pas d'effacement du contenu musical ni changement arbitraire de longueur. La combinaison avec taps conserve sa fonction de programmation de chaîne répétable ; arbitrer au relâchement pour éviter un reset involontaire. Durée exacte de maintien à qualifier.
- Dans LOOP/GATED LOOP, Shift noir + SEQ maintenus en appui long ouvre la sauvegarde de la configuration d'arrangement du slot. SELECT choisit sauvegarder/écraser une configuration existante ou créer une nouvelle. ALGORITHM sert à la confirmation Oui/Non. Ne pas écraser sans confirmation. Le preset d'arrangement conserve ordre, masque, longueurs et répétitions ; rappel, nombre de presets et périmètre exact de stockage à préciser. Ne pas confondre avec REC+SEQ (Snapshots globaux). Le geste n'est pas implémenté.


## 2026-12-16T09:56:27+01:00 — P-locks, Snapshots, FLY et priorité des commandes (revue de conception)
### LED et édition P-lock
- Charte commune : active = fixe, inactive = sombre/éteinte ; sélection/édition = respiration (variation progressive), avec plateau périodique fixe ou éteint révélant l'état actif/muté ; lecture = bref flash superposé, puis retour à l'état antérieur. Distinguer visuellement slot, bloc, pas sélectionnés et réellement lus. PWM matériel à qualifier.
- Shift noir + blanche du pas ouvre l'édition P-lock locale. Afficher en permanence le slot de boucle, bloc, pas et emblème édition. Naviguer directement vers le vrai instrument/module/pédale/labo pour modifier/ajouter ses paramètres, sans modifier le réglage de jeu global. Indiquer sur le knob la valeur d'origine enregistrée et une lueur/contour au passage par cette valeur (détail graphique exact à qualifier). Plusieurs destinations par pas/slot, overdubs préservés.
- Logo P-lock validé : triangle équilatéral orange, coins légèrement arrondis, épaisse bordure noire, tournevis de précision vertical manche fuselé jouant le trait du point d'exclamation, petite tête de vis cruciforme à 45° comme point. Vue étendue, icône barre d'état et miniature près du knob (indépendante du voyant central/arc élastique de modulation). Remplace le X. Maquette conversationnelle validée, pas encore asset intégré au firmware.
- Sortie normale : retourner au Looper et refermer le pas (Shift noir + même pas). Sortie rapide validée : **Shift noir maintenu + REC deux appuis**, rester sur la page courante et revenir au jeu, conserver les modifications et la lecture. Entrée inverse : **REC maintenu + Shift noir deux appuis**, retrouver les P-locks de la dernière boucle où l'instance concernée a été enregistrée (chaque instrument, module, pédale, labo distinct, même type répété). Dernier bloc/pas par instance proposé ; si aucun contexte proposer choix du slot, détails à confirmer. Arbitrage double-tap/Shift et Pow!/Deck à tester, aucune commande parasite.
### Snapshots, kits et sets
- Snapshot = capture instantanée des paramètres choisis, distincte du mouvement CC et de l'événement P-lock temporel. Inspiration Scenes Octatrack, design Zulu propre. Kit regroupe réglages, Snapshots et autres contenus ; Set = morceau complet, comprend le(s) kit(s) et les ressources nécessaires à sa restitution. Périmètres exacts des captures globales/sets à préciser.
- Procédure sélective : ouvrir capture, choisir le côté ZU ou LU puis la banque de destination AVANT édition. Naviguer entre instances réelles, sélectionner un paramètre, régler en silence, confirmer le paramètre, répéter, terminer la capture. Afficher destination en permanence. Donneur WEST 0021 récupéré (MainActivity.java startSnap/confirmSnapParameter/saveSnapSide) confirme réglage en silence et confirmation par paramètre ; son rangement historique intervenait après capture, correction actuelle impérative. Ancienne procédure globale REC+PLAY (flash caméra puis choix pad) distincte, non réattribuée ici.
- 16 emplacements par kit, 8 rangés ZU et 8 LU ; chacun assignable à l'un ou l'autre côté du morphing, sans déplacer le fichier ni copier les données. Un même Snapshot ne peut pas être affecté aux deux côtés : sélection de celui qui respire (actif opposé) transfère l'affectation. LED vide éteinte, disponible fixe atténuée, côté courant fixe lumineux, côté opposé respiration. Remplacer le contenu d'un Snapshot affecté modifie ce qui est rappelé.
- Appui bref = sélection/affectation ; maintien 1,5 s à 2 s = gestion individuelle EDIT/COPY/ERASE (choix proposés conformes aux demandes) ; >2 s = gestion collective avec ERASE ALL / SWAP ZU-LU. Arbitrage au relâchement, confirmation obligatoire avant effacement/remplacement/copie destructive/échange collectif ; SELECT choix, ALGORITHM confirmation, défaut NON proposé. Copier : choisir destination parmi 16, confirmer, original intact. Portée exacte ERASE ALL (groupe de rangement vs affectation) et SWAP (échange des groupes 8×8 proposé) restent à faire confirmer, ne rien effacer/supplanter sur cette ambiguïté.
- **Dernière décision : seules les combinaisons REC+OCT− (ZU) et REC+OCT+ (LU) ouvrent la vue de sélection Snapshots.** Même combinaison referme, autre côté bascule directement ; retour page de jeu précédente, affectations et morphing intacts. OCT−/OCT+ sans REC gardent les octaves. Ce choix remplace REC+SEQ comme accès supplémentaire aux Snapshots ; nouvelle fonction de REC+SEQ non définie. Shift noir+SEQ long pour sauvegarde arrangement reste inchangé.
- Au rappel d'un Snapshot, ne jamais réinitialiser ZULU. À 100 % d'un côté, changement de Snapshot de ce côté = transformation directe de type punch-in ; à position intermédiaire recalcul du morphing à position constante, continuité de lecture et raccord anti-clic à éprouver.
### Mixeur Snapshot, priorité Deck et FLY
- Vue Snapshots ouverte = prioritaire, interface bascule sur Snapshots ; Deck/widgets temporairement suspendus s'ils étaient actifs, ni désassignés ni effacés ; restitution de leur état à la fermeture. Pas de double action sur les commandes. K1 volume SYNTH, K2 AUX, K3 BIM!, K4 FLY. Les volumes restent des commandes directes du mixeur ; pas de modification par rappel sauf explicitement capturés dans le Snapshot. ZULU demeure permanent.
- FLY règle la courbe de morphing ZU/LU (correction explicite de Flying Zulu, ne pas confondre avec ancien whammy/pitch). Dernier tiers (à partir de 66,7 %) = Stutter progressif agissant sur les mouvements de ZULU **et** le son, synchronisés ; ne pas le réduire au simple Stutter Pow!/Pedalboard. Vérifier courbes et divisions du donneur avant portage. Source historique Android app/src/main/java/com/zulu/ZuluControls.kt et audio_engine.cpp/.h : ancien seuil 75 %, tampon 96000 float = 375 Kio, fenêtres 250→50 ms à 120 BPM. Ancien seuil remplacé ; la double action exacte n'a pas été vérifiée dans ce code. Ne pas porter ce tampon directement sur FM1.
- Budget calculé (pas mesuré) : PCM16 44,1 kHz 250 ms ≈21,5 Kio mono / 43,1 Kio stéréo, 750 ms ≈64,6 /129,2 Kio ; historique 40 BPM minimum et fenêtre 0,5 temps. Objectif indicatif FLY complet <3 % CPU et historique contrôle ZULU <1 Kio, non garanti. Qualifier la mémoire réelle, continuité stéréo, charge même au tempo bas, anti-clic et rendu des deux composantes avec Pow!/Looper et moteurs ; partage tampon uniquement si sources compatibles et têtes indépendantes. Pas de test audio ou matériel exécuté.
- Recette à préparer : état LED lisible, aucun conflit double Shift/REC, routage instance stable, capture sélective silencieuse, rappel uniquement paramètres capturés, bascule 2 côtés et transfert sans duplication, opérations destructives confirmées, conservation ZULU, Deck suspendu/restauré, volumes directs, courbe/dernier tiers FLY. Pas de changement code lors de cette revue, pas de validation logiciel ou appareil. Miroir Notion en attente.


## 2026-12-16T10:24:07+01:00 — Clavier multicible, indicateurs, Sets/Kits et historique (décisions Flying Zulu)
- Clavier distinct des commandes de l'instrument affiché : REC maintenu + simple appui Shift noir ouvre une fenêtre de 1,2 s. Les 6 premières touches noires affectent respectivement SYNTH, AUX, BIM! D1, D2, D3, D4 ; septième = AUTO (clavier suit instrument courant). Sélection multiple permise, jusqu'aux six destinations ; relayer les notes aux moteurs existants, limites de polyphonie préservées, Note Off cohérents lors des changements. LEDs des destinations sélectionnées respirent, consulter sans modification. Ne pas déclencher cette vue et les P-locks en parallèle : REC+double Shift noir garde son sens. Modalité exacte d'ajout/retrait multiple à qualifier.
- Indicateur clavier validé : petit rond de couleur de la cible avec note noire, tige verticale épaisse ; rond à plusieurs couleurs pour multicible. Aucun pictogramme en AUTO. Vérifier ressources graphiques originales et rendu natif, maquettes conversationnelles seulement.
- Indicateur Deck validé : petit knob, six positions horaires du trait et six couleurs de banque, suit ALGORITHM. Palette proposée non définitive. Modes momentanément suspendus mais enclenchés : icône rejoint pile de petites cartes latérale et reste illuminée (garde couleur/position) ; modes actifs hors pile, désactivés absents. Préserver lisibilité barre haute. Ne pas griser l'icône au point de faire croire à désactivation ; emplacement dans pile exprime suspension. Généraliser si pertinent.
- Set = uniquement ensemble sauvegardé de 16 Kits (aucun séquenceur ou moteur supplémentaire). Chaque Kit possède ses propres 8 boucles et 16 Snapshots, plus sa configuration. Potentiel 128 boucles et 256 Snapshots par Set, pas de chargement intégral en RAM. Gestion Set exclusivement GLO > SET, première entrée Global : charger, sauvegarder sur Set actuel, sauvegarder nouveau, effacer ; confirmation avant écrasement/effacement, gestion SELECT/ALGORITHM selon convention. Raccourcis Kit historiques REC+SAVE, 16 blanches, SAVE-choix-SAVE, DIRECT/BARRE à vérifier avant raccord.
- **Historique global : 16 niveaux partagés Undo/Redo** ; une transaction = un geste musical ou d'édition, même déplacement partiel ou simultané de plusieurs knobs. Restaurer les valeurs de départ de tous en un Undo et valeurs finales en un Redo. Ne pas enregistrer chaque tick, ni jeu simple ; nouvelle édition après Undo invalide le futur Redo. D Probi comme opération groupée. Délai d'agrégation des rotations proposé 400 ms, à tester. Audio nécessite stratégie de versions/buffers distincte ; périmètre des opérations lourdes à confirmer, ne pas promettre 16 copies audio.
- **REC+GLO+OCT− / OCT+ ouvre respectivement la surface UNDO / REDO** (ne plus exécuter directement un pas au raccourci). Pas d'action parasite de Snapshot, octave, Global ou D Probi. Les 16 touches blanches choisissent la profondeur disponible dans la direction courante : UNDO 1 = la plus à droite, 2 immédiatement à gauche jusqu'à 16 à l'extrême gauche ; REDO 1 = la plus à gauche, monte vers la droite. Saut direct de N transactions, touches indisponibles éteintes ; conserver lecture musicale. Vue ouverte 1,2 s après dernière interaction, reste ouverte tant que REC+GLO sont maintenus, retour au jeu ensuite. Passer UNDO/REDO avec octave sous les mêmes modificateurs. Afficher l'historique et ses niveaux disponibles, arbitrer avec Deck/Pow!/clavier multicible ; sens relatif au curseur courant et restauration sans action partielle à tester.
- Donneur historique app-zulutek/src/main/cpp/ztek_engine.cpp : ztek_state_t, undo_st[3]/redo_st[3], 3 niveaux historiques. Compilation hôte du type extrait avec ses vrais headers : sizeof 972 octets, six états 5832 octets (5,7 Kio), ne contient pas contenu audio ni nouveaux P-locks. Ne pas reprendre aveuglément ztek_redo, logique d'écrasement de redo_n/undo_n à auditer et tester. Proposition future : journal de diffs avant/après, 8 Kio cible/16 Kio plafond indicatifs, 16 entrées validées en ergonomie mais budget exact et disponibilité pour les gros événements à mesurer et définir. Aucun test de firmware, audio, ou code de nouveau moteur réalisé.


## Revue 02 — consolidation des décisions et recette transversale (16 décembre 2026)
Voir [CHARTE-RECETTE-02.md](CHARTE-RECETTE-02.md) : dernières décisions postérieures à 10:24, mixer final (EAST/WEST, MODS, BIM!, LOOP), brique commune graphique et gestes, inventaire de recette. Flying Zulu demande maintenant une uniformisation réelle sur toutes les pages. Police manuscrite maître à confirmer : ne pas réutiliser les approximations des croquis comme référence validée. Les 66 assertions hôte anciennes ne couvrent pas les nouvelles décisions. Aucun code ni firmware modifié dans ce point de consolidation.
