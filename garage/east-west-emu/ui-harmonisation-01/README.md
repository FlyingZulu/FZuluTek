# EAST/WEST — harmonisation graphique commune, étape 01 (17/12/2026)

**Branche isolée Garage, autorisée par Flying Zulu. Aucun changement de la production.**
Base FZuluTek `7d53e2da42758ad689639126f26d897480fdf1cc`; le banc UI-review-01 est silencieux. Le pilote demande une validation écran par écran avant raccord, aucun bloc moteur ni geste à changer. Sources de référence : [audit](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-audit-coherence-design.md), [contrat LOOP/GATED](https://github.com/FlyingZulu/Atelier-zulu/blob/main/specs/FM1-LOOP-GATED-REPRISE-20261217.md), [passation du jour](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-passation-quotidienne.md).

## Ce lot apporte réellement
- Une brique C indépendante, sans allocation ni dépendance au moteur, qui dessine dans un surface RGB565 fournie par le consommateur (ou une tranche LCD avec origine locale). Ne change pas app.c ni les ports. Les fonctions prennent l'état réel du consommateur ; le banc utilise des états fictifs.
- Quatre masques 20×20 **exacts** des PNG validés, polarité inversée sans redessin. Flèche No Input indépendante (composite preuve 32×24 ; seul ce rectangle est dessiné, pas de déplacement de frère). Le fond inversé est une variante de recette à valider. Le témoin ne commande ni ne certifie une protection audio. Intégrer le limiteur sortie Pedalboard et les protections du graphe **avant** autorisation d'un retour réel ; interdit Mixer/Brain.
- Cassette AUDIO seule variante pleine, raster de travail 20×14 préservant les proportions de la source. Une primitive expose mode LOOP/GATED, activité, sélection et couleur de première source séparés. Le gris atténué est une valeur de banc, pas un choix validé. Numéro des slots vides et pictogrammes MIDI/MIXTE ne sont ni remplacés ni dessinés par cette primitive. La couleur n'est pas mémorisée par le widget. Ne pas modifier le logo de page LOOP (recyclage).
- Le pilote rappelle que l'alphabet existe. Reprise exacte du fichier v06 de la revue 13, blob Git `26820634113768d41a89631a204376878993b9eb` : 94 allographes A–Z + 3 autres signes. La géométrie des tracés est intacte et l'atlas d'origine est conservé. Rasters de travail hauteurs 9/12/16 px, épaisseurs proche de la revue 14 positive et négative. Sélection déterministe selon ID de page, ID stable du libellé et occurrence; même mot dans des contextes différents peut varier, jamais à chaque rafraîchissement. Les contextes consécutifs ont des phases distinctes, pas de promesse d'unicité illimitée (nombre fini de formes). Valeurs, nombres, unités et états Casio restent à reprendre du renderer numérique séparé ; les caractères non supportés par v06 sont refusés avant tout rendu, pas remplacés par des glyphes inventés.
- Sélection FX/POW! indépendante de la frappe d'un effet : `zu_fx_badge_for_widget` retourne POW! seulement si activation réelle. Pas encore de dessin dans la case native : maître KIT et POW! sources retrouvées, taille et authentification à approuver sur planche.
- Pas de barre complète native ni de refonte de pages dans ce lot. Maquette Master VU et planches visuelles issues des sources Library, non des simulations de la page entière.

## Reproduire sur hôte
```sh
python3 build_assets.py   # Pillow + Inkscape 1.4
sh run.sh                 # GCC C11, sanitizers ASan+UBSan
python3 verify_pixels.py
```
`out/tiles.ppm` et `out/hand.ppm` sont des **planches de primitives**, 240×240 natives, agrandissement nearest-neighbor pour examen. `manifest.json` donne SHA256 des actifs et des tables. Le test vérifie 460563 assertions élémentaires (majoritairement pixels/limites, pas autant de scénarios), états indépendants, stabilité de lettres, rejet de valeur non prise en charge ; ASan+UBSan passent (détection de fuite désactivée en environnement ptrace, la brique n'alloue pas). 8 masques originaux identiques pixel à pixel et 4 zones d'icône No Input inchangées. Voir `test.log`. Les 45 010 octets de couverture d'atlas + métadonnées sont un coût de banc (3 tailles / 2 poids), **pas** validés sur flash FM-1 ; choisir tailles réellement nécessaires et mesurer budget MCU avant intégration. Les 230464 octets BSS du test correspondent principalement aux 2 framebuffers hôte, pas à une allocation par la brique.

## Point d'arrêt de validation
1. Socle : juger les lettres à taille native (pas de réinvention de l'alphabet), vérifier flèche inverse et miniature cassette, confirmer maîtres KIT/POW! et ancrage de case. Les sources de page restent maîtres, aucun écrasement.
2. LOOP/GATED en premier : quatre vues sur renderer réel, slots/cassette/états/GL01–GL12, comparaison hors masque. Déterminer le socle musical exact EAST 0195/WEST 0036 avant raccord. Aucun test natif de gestes ajouté ici.
3. Bandeau et composants communs (Casio, ZU/LU, knobs, bulle) sur pages de synthèse, Mixer et Macros puis Tools/Pedalboard/LFO/Labos, BIM!, Brain, Sample/Grain, ARP/Turing/D Probi, SNAP/Piki/POW! ; retrouver maîtres manquants et comparer à chaque étape. Préserver la personnalité des pages et les états.
4. Recettes hôte puis LCD/émulateur officiel et firmware cible ; tests Redmi si APK, FM-1 physique. Pas de flash, d'APK ni de moteur modifié.

Les choix réels encore ouverts ne sont pas arbitrés : masters de notification, rendu inverse flèche, couleurs non validées, tailles/police native, cadence/gestes ambigus, protections feedback, source musicale. Demander l'accord du pilote aux étapes critiques. Ne pas présenter les résultats hôte comme des tests du firmware.
