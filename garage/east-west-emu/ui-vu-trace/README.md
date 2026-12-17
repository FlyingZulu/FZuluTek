# Garage VU LFO/Labos — isolé (17 décembre 2026)
Parent harmonisation R02 `9cabaf84f123a3319422e62bf3633385366aa2c2`. Contrat pilote :
https://github.com/FlyingZulu/Atelier-zulu/blob/main/specs/FM1-BARRE-ETAT-MODULATIONS-20261217.md
Le composant C utilise la surface RGB565 et la conversion de R02 sans toucher à ses fichiers,
ni au firmware, ni au DSP, ni aux gestes, ni à la branche Garage d'harmonisation active.
`zu_vu_trace_sample` reçoit quatre sorties Q15 et leurs bits d'activité, en cohérence côté UI ;
le renderer ne produit aucune oscillation. Le Labos est un témoin violet, gris hors niveau.
Nouveaux échantillons à gauche, historique à droite, trois verts jusqu'au niveau, toutes traces
coupées après le doigt (x=169 sur le témoin natif 240 pixels). Le VU existant fournit lit_end.
Le code ne touche jamais les pixels du VU ou des icônes lorsque le masque protecteur est fourni ;
le caller recompose le fond/bandeau à chaque image. Aucune allocation, scanline ou post-traitement.
Historique RAM 1926 octets mesurés hôte ; masque bande locale 1200 octets à W=240, rayon 2,
réutilisable côté renderer. Aucun tampon plein écran supplémentaire exigé par le composant.
Priorité des pixels qui coïncident (choix d'essai non validé) : anis, menthe, émeraude, Labos.
Pas de décalage inventé pour séparer deux signaux égaux. Une sortie quantifiée à zéro ne peint pas.
Amplitude 2 px ; atténuation en 5 px au doigt. Préciser politique si plus de trois LFO actifs.
Le masque et les coordonnées réelles devront être fournis par la barre commune native.
Aucun port Labos réel identifié ici ; le banc injecte des signaux producteurs synthétiques.

## Reproduire sur hôte
```sh
sh run.sh
python3 preview.py  # Pillow et numpy, uniquement export du GIF issu du tampon RGB565
```
Témoin header_fixture.h : recadrage/redimensionnement 240x23 de la barre LOOP/GATED déjà utilisée
dans le GIF de validation ; ce n'est pas le dernier bandeau natif (FX/POW!/KIT non recettés).
Le test crée 12 corps de page synthétiques distincts dans une surface 240x240 : preuve
d'isolation pixels, pas preuve d'intégration de 12 vraies pages. La mesure Master du test est
une simulation de niveau, pas une mesure audio. LFO sinus, triangle, sinus ; Labos activité simulée.
Seules les images C réellement exportées sont agrandies au plus proche pour la visualisation.

## État
- R02 : 462191 assertions de référence, normal et ASan/UBSan PASS, inchangé.
- VU : voir test.log, 13 041 741 assertions de pixels/états/limites, normal et ASan/UBSan PASS ; 
  tests indépendance des sources, extinction, zéro, déplacement de l'impulsion, violet/gris,
  variantes niveau sur 12 corps synthétiques, pixels protégés et limites. Mesure CPU sur hôte
  seulement (pas un benchmark FM-1).
- VU01/02/03/04/08 : vérifications partielles hôte avec entrées synthétiques, aucune mesure audio.
- VU05/06 : composant sans post-traitement et 12 corps intacts ; vraie navigation, notifications,
  FX/POW!, KIT et suppression des scanlines sur toutes pages NON VÉRIFIÉS.
- VU07 : raster C RGB565 240 pixels inspecté agrandi ; ondes quantifiées/pixellisées à 1–2 px,
  lisibilité et différenciation sur LCD réel à approuver. Aucun fm1-emu exécuté, aucun flash,
  aucune APK, aucun essai Redmi, audio, CPU cible, ni fusion production.
- Étape suivante : comparer le GIF hôte au choix pilote, identifier les ports LFO/Labos et
  mesure Master existants, raccorder à la barre commune dans l'émulateur avec accord et coordination.
  Vérifier la suppression réelle des scanlines dans tous les renderers et transitions.
