# EAST/WEST — TOOLS de signature · proposition pour recette firmware
16 décembre 2026 · conception v0.1 · Flying Zulu / ChatGPT

## Décision et périmètre
Flying Zulu valide la direction : conserver le socle TOOLS commun, ajouter des outils réellement exclusifs au catalogue local EAST ou WEST, complémentaires par patch lorsque les machines sont reliées. EAST sculpte, WEST construit. Ne modifier aucun moteur principal, enveloppe propre, timbre, geste, mapping ou kit validé. Les huit concepts sont acceptés comme direction ; les paramètres, plages, ports, valeurs initiales et algorithmes ci-dessous sont **candidats à valider**, pas des comportements déjà implémentés. Ne pas annoncer de firmware opérationnel avant preuve.

Références : [archive ZULU BLOK](https://github.com/FlyingZulu/FZuluTek/blob/main/docs/ZULU-BLOK-ARCHIVE-2026-11-23.md) (12 Tools conceptuels : ENV1 ADSR, ENV2/3 AD/AR, EF1/2, LOG, SLEW, CMP, QUANT, ATT1–3 ; 4 LFO, 4 LABO, AUX voix distincte), [charte UI](ui-review-01/CHARTE-RECETTE-02.md), [contrat des ports](https://github.com/FlyingZulu/Atelier-zulu/blob/main/projets/contrat-ports-patch-zulu.md), [intervention émulation](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-16-east-west-emulation.md). D Probi chargeable, pas d'instance permanente. L'inventaire exact des binaires EAST 0195/WEST 0036 reste à vérifier : ne pas considérer l'archive comme preuve d'implémentation.

## EAST — 4 modules exclusifs
### E.TRACK — KEY TRACK
Transforme note MIDI/notes_gate en pseudo-CV assignable. Note de référence donne zéro. Pour n=note, r=ROOT et s=SLOPE normalisé, x=clamp((n-r)/48,-1,1) ; sortie cible s*sign(x)*abs(x)^p, puis lissage. p varie de 0,5 à 2 (1 linéaire). Le lissage réutilise SLEW si compatible. Note prioritaire : dernière note maintenue, retour vers précédente après relâchement ; sans note, cible zéro. Ce n'est pas le key tracking interne du filtre.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | ROOT | MIDI 0–127, affichage note | C4/MIDI 60 |
| K2 | SLOPE | –100…+100 %, centre 0 | +100 % |
| K3 | CURVE | expo 0,5…2, centre 1 | LIN |
| K4 | LAG | 0…1000 ms, log au-dessus de 0 | 0 ms |
Ports proposés : NOTE IN notes_gate, MOD OUT [-1,+1]. Exemple : NOTE→TRACK→cutoff d'EAST ou Fold WEST. Test root=60 → 0, octave supérieure à 72 → +0,25 en LIN ; pente -100 % → -0,25 ; lag zéro immédiat et autres réglages bornés ; Note Off, notes multiples, disconnect.

### E.CARVE — SPECTRAL CARVER
Processeur audio indépendant : trois creux paramétriques (pas trois nouveaux filtres moteur). Centres f0·2^-spread, f0, f0·2^spread, bornés et fusionnés si confondus, jamais boost. Bande nominale limitée en fonction de Fs (f < 0,45 Fs). Utiliser briques de filtres stables existantes si compatibles, états séparés. À DEPTH 0, bypass audio exact hors transition. Réduire profondeur en douceur lors des changements, interpolation stable des paramètres, aucune allocation dans callback. Ne pas dupliquer EQ/Pedalboard : filtre multi-encoches pilotable comme Tool ; si le Pedalboard possède déjà exactement cette fonction, proposer réutilisation plutôt que nouveau DSP.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | FREQ | 80–8000 Hz log, borne Fs | 1000 Hz |
| K2 | SPREAD | 0,25–2 octaves | 1 octave |
| K3 | WIDTH | 0,1–1 octave | 0,35 octave |
| K4 | DEPTH | 0 à 24 dB d'atténuation par creux | 0 dB |
Ports : AUDIO IN/OUT (mono initial, stéréo uniquement si profil existant), MOD IN vers paramètres si ASSIGN compatible. Si le rack ne dispose pas de trajet audio, bloquer ce raccord ; ne pas supposer un port. Test bruit et sinus : atténuation aux fréquences centrales (500/1000/2000 Hz à défaut typique, profondeur >0), pas de gain hors bandes involontaire, DEPTH 0 identité, modulation/bypass sans clic ni instabilité. Exemple : AUX WEST→CARVE→bus autorisé si transport audio compatible.

### E.CONTOUR — DYNAMIC CONTOUR
Convertit vélocité normalisée v en enveloppe de modulation : cible = clamp(sens·v^p,-1,1), suivi attaque/relâchement. Pas de re-trigger arbitraire du moteur ni duplicata Accent ; Note Off fait revenir à zéro. Dernière note maintenue prioritaire (retour à précédente). Réutiliser ENV/SLEW si compatible, préserver profils d'enveloppe des moteurs.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | SENS | –100…+100 % | +100 % |
| K2 | CURVE | 0,5…2, centre LIN | LIN |
| K3 | ATTACK | 0–2000 ms | 10 ms |
| K4 | RELEASE | 0–5000 ms | 150 ms |
Ports NOTE IN notes_gate, MOD OUT [-1,+1]. Test vélocités 0/64/127 (0=vrai Note Off sur MIDI conventionnel), attaque/relâchement, polarité, retour note précédente et STOP. Exemple : vélocité→CONTOUR→résonance, FM ou LPG.

### E.MIX — MOD MIX
4 entrées de modulation, poids bipolaires indépendants, somme bornée [-1,+1] en sortie ; pas de mélange audio. Sans câble, entrée 0. Réutiliser ATT pour gains et éventuelle brique de somme LOG/LINK si comportement identique ; pas de suppression des ATT, ni nouveau DSP redondant.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | IN 1 | –100…+100 %, centre 0 | 0 |
| K2 | IN 2 | idem | 0 |
| K3 | IN 3 | idem | 0 |
| K4 | IN 4 | idem | 0 |
Ports MOD IN1–4, MOD OUT. Test +0,5 à IN1 gain 100% et +0,2 à IN2 gain -100% → +0,3 ; limites et entrée débranchée. Exemple LFO - enveloppe + hasard WEST → cutoff.

## WEST — 4 modules exclusifs
### W.HARM — HARMONICS
Générateur audio additif autonome (pas le paramètre harmonics de WEST existant). À intégrer comme source sélectionnable d'AUX si compatible, sans remplacer ses formes ni créer une voix permanente. Somme de partiels sinusoïdaux : f_k = f0·k·sqrt(1+B·k²)/sqrt(1+B), niveau décroît en puissance k^(-p) et pondération pair/impair ; fondamentale toujours présente, normaliser par somme des amplitudes. Rejeter/fondre partiels au-dessus de 0,45 Fs, transition sans clic sur changements de coefficients. Réutiliser oscillateur/table sine communs si disponibles ; démarrer à plafond 16 partiels puis mesurer CPU cible avant confirmer. GATE et niveau suivent AUX existant, KEY/DRONE conservés mais pas de nouveau geste validé. Pas de modification de la synthèse principale.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | PARTIALS | 1–16 harmoniques | 4 |
| K2 | TILT | décroissance spectrale p=0…3 (plat→sombre) | 1 |
| K3 | ODD/EVEN | -100 % impairs, 0 mix, +100 % pairs + fondamentale | 0 |
| K4 | SPREAD | inharmonicité B=0…0,01 | 0 |
Ports NOTE/GATE IN via AUX, MOD assignable si support, AUDIO OUT via MIX/PEDALBOARD déclaré. Test fondamentale seule, spectre 4 harmoniques, parité, fréquences étirées, note aiguë sans alias audible (mesure FFT), normalisation, phases/transition, silence gate fermé après release. Coût CPU et SRAM cible obligatoires.

### W.UNCERT — UNCERTAINTY
Générateur aléatoire modulant en continu, distinct de D Probi (action ponctuelle) et LFO S&H/DRUNK (source périodique ou marche simple). À chaque tick libre ou horloge externe, u uniforme [-1,1] ; cible y=memory·y_prev+(1-memory)·u, sortie range·y lissée suivant GLIDE. Pas d'appel au hasard global / ne pas consommer l'état de D Probi. Réutiliser PRNG local qualifié si disponible ; état par instance, graine pour répéter un patch selon conventions de kit à vérifier.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | RATE | 0,05–20 Hz log (horloge interne) | 1 Hz |
| K2 | RANGE | 0–100 % | 50 % |
| K3 | MEMORY | 0–99 % corrélation | 35 % |
| K4 | GLIDE | 0–100 % de l'intervalle de ticks | 30 % |
Ports CLOCK IN optionnel (priorité externe; RATE interne inactif si connecté), MOD OUT [-1,+1]. Test graine fixe reproductible, RANGE 0 sortie 0, autocorrélation accrue avec MEMORY sur série longue, GLIDE 0 échelons et 100 interpolation, instances indépendantes, horloge/STOP. Exemple modulation organique de CARVE ou pitch via QUANT.

### W.PULSE — PULSER
Chaque trigger IN lance N impulsions d'une rafale ; espace nominal 1/RATE, écart progressif selon CURVE, largeur en fraction du plus petit intervalle local. CURVE positif accélère, négatif ralentit ; intervalles bornés par tick de contrôle. Première impulsion immédiate, retrigger relance proprement (gate bas au tick préalable ou événement distinct), STOP solde les gates. Si pas de trigger connecté, pas de rafale par défaut ; utiliser horloge/LFO/transport existants comme sources. Pas de nouveau séquenceur ou horloge maîtresse.
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | RATE | 0,5–40 Hz | 8 Hz |
| K2 | COUNT | 1–16 impulsions | 4 |
| K3 | CURVE | –100…+100 % (lentissant→accélérant), 0 régulier | 0 |
| K4 | WIDTH | 5–95 % de l'intervalle local | 25 % |
Ports TRIG IN événement, GATE/TRIG OUT (profils à relever), EOB OUT fin de rafale. Test count 1/4/16, intervalle 125 ms à RATE8/CURVE0, largeur ~31,25 ms, monotonicité, retrigger sans gate bloqué, STOP. Exemple PULSER→FUNCTION→timbre.

### W.FUNC — FUNCTION
Générateur de fonctions montant/descendant, déclenchable et bouclable, avec sorties auxiliaires de fin de montée (EOR) et de fin de cycle (EOC) pour chaînage. Réutiliser ENV2/3/SLEW si elles offrent déjà cette fonction ; **pas de deuxième copie d'enveloppe**. Valeur unipolaire [0,1]. TRIG : un cycle ; GATE : montée, maintien au sommet tant que gate actif puis chute ; LOOP : cycles enchaînés lorsque module chargé/activé, STOP met fin au cycle et réinitialise proprement. En cas de redéclenchement repartir de la valeur courante (pas de saut).
| Knob | LCD | Plage candidate | Initial |
|---|---|---|---|
| K1 | RISE | 1 ms–10 s, log | 100 ms |
| K2 | FALL | 1 ms–10 s, log | 300 ms |
| K3 | SHAPE | 0,5…2, centre linéaire | LIN |
| K4 | MODE | TRIG / GATE / LOOP | TRIG |
Ports TRIG/GATE IN, MOD OUT [0,1], EOR/EOC OUT événements, STOP via transport selon contrat. Test cycles 100+300 ms, EOR/EOC un par phase, gate hold/release, retrigger, boucle et STOP, courbes et limites. Si ENV commune possède exactement toutes ces sorties, proposer profil exclusif de la brique commune plutôt qu'une duplication.

## Contrat commun / intégration
- Catalogue EAST = socle + E.TRACK/CARVE/CONTOUR/MIX ; WEST = socle + W.HARM/UNCERT/PULSE/FUNC. Type exclusif local, aucun clone du module dans l'autre catalogue ; routage distant seulement par ports exposés et liaison démontrée. Identifiants ci-dessus proposés, contrôler collisions, enregistrer type et ID instance stables. Aucun numéro de port effectif inventé.
- Rack Tools validé : LCD au-dessus, K1–K4, étiquette Dymo et brique graphique commune ; pas de nouveaux gestes, pas de modifications aux commandes moteur. Afficher unités, valeur zéro centrale, modes discrets. Paramètres enregistrés par instance dans kit/snapshot si contrat le permet. Vérifier P-lock, Undo/Redo, rappel et restauration sans câble ; pas de disparition des anciens types ni migration silencieuse.
- Port d'entrée/source compatible et profil selon contrat v0.1 ; un seul type par lien, aucune conversion tacite ; audio distinct de modulation/notes/gate. États et limites explicites. Payload, cadence, formats et latence du transport inter-machines à recenser, pas d'hypothèse de câble audio/MIDI universel. Refuser boucle non déclarée et lien incomplet, solder gates au disconnect, pas de clipping non documenté. Trouver les symboles existants et tests avant raccord effectif.
- C pour briques compatibles, états indépendants ; ne jamais remplacer courbes propres EAST/WEST. Hôte : C99, warnings erreurs, sanitizer si disponible, test valeurs min/max, inputs invalides, NaN, STOP et reset ; pas d'allocation dans callback audio ; désactivation non destructive, témoin moteur legacy audio identique lorsque Tool absent/inactif. Tests 44,1 et 48 kHz si supportés, fréquence modulation cible à relever, antirepliement, anti-clic, reset/phase. Compiler et mesurer CPU, heap/stack/SRAM/flash et underruns sur cible avec rack plein et autres fonctions ; établir plafonds à partir du firmware réel, pas de seuil inventé.
- Identifier version source et SHA exacts EAST/WEST 0195/0036 avant branchement ; tester candidat isolé et conserver donneurs historiques, pas de substitution. Une fois détails validés et feu vert implémentation : prototypes par Tool → banc hôte → interface partagée → patch local → build deux .fwsc → fm1-emu si disponible → FM-1 physique avec accord distinct ; Android APK recette distincte, pas de flash/publication automatique.
- Recette croisée 1 : WEST UNCERTAINTY → EAST TRACK? Non : TRACK exige notes_gate. Destination valable : MOD MIX ou port assignable du CARVER. EAST MOD MIX reçoit WEST UNCERTAINTY et LFO local → cutoff. Recette 2 : WEST PULSER → WEST FUNCTION → EAST cutoff, si transport de modulation supporté. Recette 3 : EAST KEY TRACK → WEST fold ou filtre si port exposé compatible. Recette 4 : WEST HARMONICS → EAST CARVER si vrai flux audio, pas une liaison MIDI seule. Recette 5 : lien refusé au type incompatible, déconnexion en jeu et reprise sans notes bloquées ni clics. 
- Contrôler 8 × 4 paramètres sur LCD 240×240 RGB565 (ordre, limites, valeur, lissage, pas de collision), tester catalogue exclusif, présence socle, deux copies indépendantes, sauvegarde/recharge, absence régression gestes, D Probi et alias des ports. Documenter ligne schéma → port ID réel → fichier:symbole au SHA → test → résultat. Consigner build, empreinte, version, conditions et preuves.
- Statut initial : document seulement. Aucun code, aucun test firmware ou DSP effectué dans cette intervention. Sources exactes et accès émulateur restent à rétablir. Le détail des knobs est proposition soumise à Flying Zulu ; ne pas déployer sur machine avant ses décisions et recettes.

## Relais pour les équipes
Ton rôle dans cette tâche est de préparer puis éprouver les huit Tools comme briques indépendantes, pas de réécrire EAST/WEST. Agent Garage : inventaire effectif, matrice des doublons, bancs & témoins. Agent firmware : ports, coût et compilation des candidats après feu vert ; Agent UI : composants validés et quatre knobs sans changement de geste ; Vigie : contrôler versions, catalogue, indépendance et cohérence sans réaliser l'audit ; synchronisation : miroir Notion du Registre, aucune fusion ou modification automatique du DSP.
