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
