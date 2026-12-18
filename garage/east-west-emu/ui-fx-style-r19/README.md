# Garage EAST / WEST — FX style R19 (2026-12-18)
Banc de primitives graphiques candidat, **non intégré au firmware**, aucun nouveau geste, aucun son ni port modifiés.

## Contrat
- Une seule référence Zulu Hand R05 (v06 + ajouts), graisse renforcée pour lisibilité via variante couverture lourde ; Casio numérique séparé. Aucun repli sur une police étrangère. Les lettres, chiffres et unités doivent être placés dans les rectangles déjà validés. Les libellés mixtes nécessitent un appel de chaque primitive; ne pas déplacer les commandes.
- Potard cercle ou losange (préserver distinctions Labos), contour fin, aiguille courte à bouts plats, secteur de couleur optionnel inchangé dans son sens (valeur de base 0–100), sélection négative, arc de modulation calculé à partir de la valeur effective fournie, dot/identifiant L1–L4 si place. Zéro animation fictive. Ne pas remplacer un fader par un knob. LFO 4 slots possibles ne signifie pas 4 traces VU : la barre commune est hors périmètre, trois traces sans violet.
- Cette primitive n'est pas le renderer d'une page. Ne pas considérer les maquettes LFO et Labos comme retrouvées. Sur Bribri les références v62 contiennent faders et XY validés ; ils restent tels quels. Catalogue 24 pédales R19 est étude vectorielle graphique, signaux et valeurs de démonstration hérités, non moteur. Aucune modification du catalogue original.

## Reproduction hôte
Source font et surface : Garage R05, commit `e85b5eaa85f32f25c5cd7db9fde3db57cb3edd45`, dossier `garage/east-west-emu/ui-harmonisation-05`. Dans un clone où ce dossier est accessible, depuis le dossier R19, exécuter :
```sh
R05=../ui-harmonisation-05
cc -DPLAT_HOST -Wall -Wextra -Werror -O2 -I"$R05" test_fx_style.c "$R05/zulu_ui_common.c" -o /tmp/test-fx
/tmp/test-fx
cc -DPLAT_HOST -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -I"$R05" test_fx_style.c "$R05/zulu_ui_common.c" -o /tmp/test-fx-asan
ASAN_OPTIONS=detect_leaks=0 /tmp/test-fx-asan
```
Résultat : 137 235 584 assertions élémentaires chacune PASS, avant et après ajout des repères modulation L1–L4; LeakSanitizer indisponible dans cet exécuteur (pas d'allocation dans la primitive). Vérifications : valeurs 0–100, cercle/losange, tailles 5–30, négatif, hors-masque, état stable répété, dot actif, sentinelles, valeurs invalides, glyphes, rectangle insuffisant. Pas de test CPU FM-1 ni intégration dans le renderer de l'émulateur. Ni benchmark DSP ni mesure de consommation.
## Suite et recette
- Faire relire l'étude R19, adapter seulement le renderer des modules authentifiés; garder la référence graphiques et données, éviter de redessiner des écrans manquants.
- Sur Garage : activer/sélectionner, tourner K1–K4, modulation L1–L4, passage 1–3 pédales et 1–4 Labos, vista étendue, retour, REC+LFO et REC+K1–K4, transitions ZU/LU; vérifier contours, labels et états réels, no input séparé. Sur Redmi et FM-1 : lisibilité native, gestes et perf avec audio, aucun son modifié.
