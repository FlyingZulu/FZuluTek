# EAST/WEST — revue R03, 17/12/2026

**Sur la branche Garage isolée**, après R02 `9cabaf84f123a3319422e62bf3633385366aa2c2`. R01/R02 et tous les maîtres conservés. Référence : [R02 au Registre](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-ui-harmonisation-etape02.md). Aucune modification du firmware principal/production, APK, moteur, son ou gestes.

## Validations visuelles du pilote
- Équilibre d'ensemble des six logos R02 accepté ; POW! rehaussé et ses polarités, quatre familles et leur géométrie restent inchangés. Seule la miniature KIT demande une correction de lisibilité, notamment le cercle de la poêle.
- No Input : position rapprochée et flèche orange conservées. Mieux distinguer sur blanc ; pas de changement sur noir.
- Variantes de Zulu Hand R02 appréciées, ajout demandé pour A : sommet carré et/ou boucle. Ne supprimer aucune forme précédente.
- **Fonds validés** : noir uni par défaut, un seul logo d'origine EAST/WEST en grand, à 10 % du blanc max (RGB 26/255), très atténué, derrière le contenu et uniquement sur certaines pages de synthé. Retenir la planche R02 telle quelle ; liste précise des pages synthés à identifier avec le pilote. Pas de motif répétitif, pas de scanlines partout ; conserver éléments graphiques fonctionnels (VU, courbes, jauges, surfaces validées). Le VU réactif LFO/Labos validé séparément reste la référence.
- Numéros LOOP agrandis R02 appréciés ; règle transversale : **privilégier la plus grande taille native lisible disponible pour chaque nombre ou libellé**, dans son espace validé, sans recouvrir, couper, déplacer les voisins ni réduire les marges utiles. Valeurs et numéros continuent d'utiliser l'atlas Casio, texte Zulu Hand. Si espace insuffisant, relever l'écart et faire valider un changement de layout, pas de déplacement implicite.

## 3 corrections proposées en R03
1. KIT 20 × 20 px, polarités exactes, miniature pixel-hintée d'après la silhouette maître (poignée supérieure, matelas roulé, sangle, rabat, poêle). Cercle 9 × 9 px avec poignée et reflet ; mot KIT non reproduit à cette taille afin de préserver la lisibilité. Le dessin maître et son négatif n'ont pas bougé. Le script hint_kit.py documente chaque trait. Les autres miniatures, y compris POW!, sont identiques à R02.
2. Flèche orange sur blanc : RGB #C65300 avant quantification RGB565, même masque alpha, dimensions, ancrage et clip ; noyau opaque comparatif sur blanc ~1,80 → 4,49 (contraste technique, ne pas confondre avec un contrôle de lisibilité matérielle). Le noir reste strictement pixel-identique.
3. Deux A ajoutés dans v08 séparé, v06/v07 inchangées. A 4→6 ; 118 lettres A–Z, 121 formes avec signes. Sommet plat et boucle manuscrite. Toutes les 119 formes anciennes identiques en bits dans 6 combinaisons taille/polarité. Atlas couverture 57 240 octets hôte, contre 56 182 R02. Budget FM1 à mesurer. Ajout du helper `zu_hand_fit_height`: choisit 16/12/9 px, vérifie largeur et hauteur en tenant compte des paddings, renvoie 0 si aucun rendu ne tient. Ne change aucun écran automatiquement ; le consommateur dessine à x+1,y+2 de la boîte existante. Valeurs numériques non raccordées à ce helper.

## Reproduire / tester sur hôte
```sh
python3 hint_kit.py
python3 build_assets.py
sh run.sh
python3 verify_pixels.py
python3 verify_notifications.py
# Construire et exécuter run.sh dans le dossier R02 avant le test suivant :
python3 verify_r03.py ../ui-harmonisation-02
python3 make_planche.py ../ui-harmonisation-02
```
Le banc C, ASan/UBSan, recette pixels et tests de taille ont passé (8 229 011 assertions élémentaires, surtout pixels/limites, pas autant de scénarios). Seules les flèches actives sur fond blanc ont changé dans la sortie C de comparaison ; 4 familles exactes, fond noir identique ; toutes les sources R02 hors deux PNG KIT inchangées (v08 est un ajout). Le test inverse KIT/POW passe. Planche de révision à valider par le pilote.

## Reste à faire
Revue de la miniature KIT, flèche inverse et deux nouveaux A sur le visuel puis LCD 240×240 et Redmi. Validation écran par écran avant raccord aux véritables pages ; case FX/POW! et rail global de bulle, masters complets des vues Labos/effets à authentifier, socle musical commun exact à identifier. Rien n'est intégré au firmware réel ici. Pas de geste testé/approuvé dans un APK durant cette retouche ; grille des gestes inchangée. No Input audio reste bloqué tant que protections/limiteurs adéquats n'ont pas passé la recette. Miroir Notion non vérifié.
