# EAST/WEST — revue R04, 17/12/2026

**Garage isolé**, parent R03 `c3333eeb8fee25b050368da79d22f74b5ac34d20`. R01–R03 conservés. Aucun geste, son, moteur, firmware principal, APK ni flash modifié.

## Retours du pilote
- R03 : retouches des logos validées visuellement (KIT 20 px poêle, flèche No Input sur blanc plus contrastée ; toutes les autres géométries conservées). Nouvelle demande explicite : remplacer le tournevis du logo Tools par **une faucille**, en grand ET en miniature, sans changer l'identité des autres familles ; conserver le noir/blanc inverse et la flèche No Input orange indépendante.
- A bouclé de R03 non compris, le pilote demande de repartir des photos authentiques de son écriture. M/N/T/R à diversifier, autres lettres intéressantes à reprendre si distinctes. Dernier T R02 peu apprécié. A cerclé type anarchie, clin d'œil occasionnel envisagé (proposition rare à confirmer au rendu). Pas de changement permanent de lettre ni du choix stable au rafraîchissement.
- Fonds noir uni et EAST/WEST discret R02, règle de maximisation des chiffres/textes R03 et Master VU réactif validé séparément préservés.

## Sources photographiques retrouvées et effectivement examinées
Photos originales envoyées le 16/12/2026 à 13:04 UTC, dans la discussion de l'alphabet manuscrit :
- [1796145072109-01(2).webp](https://chatgpt.com/library?file_id=libfile_fde3_f-0bbdd08e62c08191a07d5b71d958db98_49eb179c2df08191992effac39907316&account_id=personal), feuille quadrillée d'effets — SHA256 0c5cb29b9d017f1a468dcaf3e371074dd83dffa20833566a8755c4204c59db03.
- [IMG_20261113_100835.webp](https://chatgpt.com/library?file_id=libfile_fde3_f-25c80d046bdc819198933050fa1e3115_49eb179c2df08191992effac39907316&account_id=personal), carnet/tags — SHA256 7781766ce144394fdef8b918994685d0b0df992d607a5c1755efc88ab70f06a6.
- [IMG_20261009_015824.webp](https://chatgpt.com/library?file_id=libfile_fde3_f-a7b1fb0588848191a27cd7d63bc31608_49eb179c2df08191992effac39907316&account_id=personal), graffiti — SHA256 8b856cb10151003f99cd0c53a6b9bc3358e7e7da223ef7bee0fdd50e1c78b1f9.
Les trois originaux restent dans les ressources utilisateur ; ne pas remplacer ni redessiner ces photos.

## Candidats réalisés
**Tools** : un SVG maître de travail (600×600 pour les PNG, même silhouette dessinée) et deux polarités exactement inverses. Mini 20×20 issue du même maître par rasterisation et seuil, noire/blanche ; quatre états du renderer C (normal/inverse × No Input OFF/ON) ; autres tuiles strictement identiques à R03. Aucun tournevis dans la nouvelle variante ; les anciens fichiers sont conservés dans l'historique R03 et les ressources validées, ne pas les écraser avant feu vert sur R04. L'orange renforcé sur blanc R03 et la position de la flèche sont identiques.

**Typo** : 13 formes proposées, tracées manuellement à partir de la *feuille d'effets* réelle, pas segmentation/extraction automatique ni copie exacte des pixels de l'écriture. La planche juxtapose les mots sources et les glyphes candidats, natifs 16/9 px.
- A (2) : MIRAGE, CASCADE, boucle du corps de lettre/trait transversal, pas anneau au sommet. Le A plat R03 et les quatre A v06 conservés.
- M (2) : MIX gauche/droite, creux arrondi asymétrique et M penché.
- N (2) : TUNE et RESOLUTION, inclinaisons et retour arrondi.
- T (2) : TUNE et FILTER, traverses asymétriques.
- R (2) : CRUSH et DRY, boucle du R et jambe plus libre.
- D, W, S (1 chacun) : SPREAD et LOW PASS, D triangulaire, W souple et S étiré.
- Deux candidats antérieurs non approuvés sont retirés de la sélection R04 uniquement : A v08 index 5 (boucle au sommet) et dernier T v07 index 6. Les fichiers v06/v07/v08 restent intacts pour historique. Total 129 formes A–Z, 132 avec signes (121 précédentes -2 +13). Les 119 formes anciennes conservées sont bit-identiques pour les 6 combinaisons taille/polarité. Atlas de couverture 63 266 octets hôte (proche du plafond 65 535 des offsets actuellement 16 bits, pas un budget MCU validé ; avant ajouts ultérieurs il faut revoir l'atlas/budget, ne pas dégrader les maîtres).
- **A cerclé** séparé SVG/proposition de forme, non inclus dans l'atlas ni le tirage. Concept : occurrence rare pour les grands textes, stable par libellé et page, jamais valeurs/pictogrammes critiques, pas de variation à chaque rafraîchissement. Fréquence précise et rendu à valider avant activation. Mini 16 px limite ; privilégier taille plus haute si possible.

## Reproduire sur hôte
```sh
python3 make_tools.py
python3 build_assets.py
sh run.sh
python3 verify_pixels.py
python3 verify_notifications.py
# Construire et exécuter run.sh dans le dossier R03 avant :
python3 verify_r04.py ../ui-harmonisation-03
python3 make_planches.py "/chemin/aux/trois-photos"
```
Pillow/Inkscape ; tests C + ASan/UBSan PASS (8 001 531 assertions élémentaires, surtout pixels/limites), comparaison native de tuiles et d'atlas R03. La planche source est une preuve de design, pas un écran firmware réel.

## Suite
Validation visuelle des nouveaux glyphes et du Tools en grand/petit ; A cerclé à choisir et paramétrer si retenu. Puis recette LCD/Redmi et intégration écran par écran (case FX/POW, rail de bulle, masters complets des vues Labos/effets à authentifier, socle musical commun exact à identifier). Aucune validation de geste/son/APK nouvelle, grille des gestes non modifiée. No Input audio reste bloqué tant que protections/limiteurs adéquats n'ont pas passé la recette. Miroir Notion non vérifié.
