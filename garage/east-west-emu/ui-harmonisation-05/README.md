# EAST/WEST — revue R05, 17/12/2026

**Garage isolé**, parent R04 `ad6a5e8c103c20dd5748d51034d00e77799445e3`. Historique R01–R04 intact. Références et photos originales : [Registre R04](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-17-east-west-ui-harmonisation-etape04.md). Aucun changement moteur, geste, son, APK ou firmware principal.

## Retour de Flying Zulu
- Les nouvelles lettres R04 sont bien accueillies sauf R et retouches spécifiques : retirer A très oblique, proposer R avec boucle pointue (interprétation : comme P triangulaire), ajouter un D triangulaire plus marqué (interprétation de la dictée « l'aider » en contexte), dernier W descendant jusqu'à la même ligne de pied que les autres.
- Tools marteau/faucille bonne idée mais manche du marteau trop court ; équilibrer les deux manches. S'inspirer librement, ne pas refaire exactement le symbole historique.
- Le reste R04 est conservé. A cerclé rare reste proposition non active (pas de décision explicite nouvelle).

## Retouches R05
- `v10-retouches-candidat.json` appliqué au-dessus des sources v06/v07/v08/v09 intactes : retrait du A R04 #6 (index 5, très oblique/MIRAGE), remplacement du dernier R #6 par un R au ventre pointu et jambe libre, ajout d'un D #6 plus triangulaire sans retirer les précédents, dernier W #5 allongé vers le bas sans changer sa largeur ni sa nature courbe. Total inchangé : 129 formes A–Z, 132 avec signes. 129 anciennes formes retenues exactement identiques pour les six combinaisons taille/polarité. Pour W à 16 px : ligne de pied raster seuil 7/15 = 15 → 17, les quatre autres W = 17. Atlas de couverture hôte 63 266 octets, proche du plafond actuel des offsets sur 16 bits ; budget FM-1 non qualifié.
- Tools : manche marteau prolongé jusqu'à y=19,65 sur le repère 20×20 (avant extrémité y=17,9), manche de faucille légèrement remonté et aminci et courbe basse légèrement remontée, pour deux extrémités visibles et équilibre. Un SVG maître, deux PNG exactement inverses et mini 20×20, même cadre et même ancrage. Grande vue et miniature soumises à validation ; ancienne proposition R04 conservée dans son dossier. No Input orange R03 inchangé, seules quatre tuiles Tools varient dans la comparaison renderer. Aucun autre logo touché.
- Fonds noir/EAST-WEST validés, règle de maximisation de lisibilité, barre VU travaillée séparément restent références. Ni modification du graphe audio ni autorisation de feedback sans limiteur.

## Tests hôte
```sh
python3 make_tools.py
python3 build_assets.py
sh run.sh
python3 verify_pixels.py
python3 verify_notifications.py
# Construire et exécuter run.sh dans le dossier R04 avant :
python3 verify_r05.py ../ui-harmonisation-04
python3 make_planches.py ../ui-harmonisation-04
```
C + ASan/UBSan PASS (8 001 531 assertions élémentaires, essentiellement pixels/bornes), comparaison des tuiles et de l'atlas R04 PASS, W aligné objectivement. Planches sauvegardées dans ressources graphiques EAST-WEST/03 - Essais et stickers, candidates. Pas de nouvelle validation de geste ni d'APK, grille des gestes inchangée. À faire : validation visuelle des 5 retouches, écran par écran, sur LCD/FM-1 et Redmi ; raccord véritable, FX/POW rail global bulle et masters pages manquantes. Notion miroir non vérifié.
