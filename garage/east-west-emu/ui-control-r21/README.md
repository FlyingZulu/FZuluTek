# Garage R21 — renderers Pedalboard / Tools, UI commune
18/12/2026. Lot UI/contrôle isolé, base R20 commit dc52fde2809a29dcf924686db6977927fb3278e5.
**Banc hôte RGB565 natif, pas firmware, ni APK, ni émulateur CPU intégré.**

## Sources
- Catalogue R19 exact [HTML](https://chatgpt.com/library?file_id=libfile_fde3_f-e2eba8147a90819199d49c72134b7fcd_49eb179c2df08191992effac39907316&account_id=personal) : 24 motifs, couleurs et noms, quatre- ou trois-commandes existantes, LCD sous knobs, nom vertical en vue étendue. Les tiles natifs sont extraits des SVG originaux, période ajustée à 20 px pour éviter la couture de .7×28 ; zèbre MOJO rendu pleine surface et masque 1 bit, sans retoucher le SVG d'origine.
- [Pedalboard 2 R18](https://chatgpt.com/library?file_id=libfile_fde3_f-6e47601c55e08191b839f5a338690135_49eb179c2df08191992effac39907316&account_id=personal), [Tools 3 racks R18](https://chatgpt.com/library?file_id=libfile_fde3_f-1ac4d00c666481919d6c684adcb4a766_49eb179c2df08191992effac39907316&account_id=personal), [ENV1/SLEW étendues R18](https://chatgpt.com/library?file_id=libfile_fde3_f-2270109428a08191af111062467e48f4_49eb179c2df08191992effac39907316&account_id=personal). Les textures Tools sont échantillonnées sur des bandes latérales propres du maître et mises en tiles ; elles ne sont pas un raster intégral de la façade. Disposition 3 racks ×3, LCD au-dessus, potards, étiquettes colorées, détail graphe + valeur + quatre knobs. Pas de contour blanc autour des effets. Proposition de dispositions 1–3 adaptatives à recetter visuellement. Les noms mixtes utilisent Zulu R05 + chiffres Casio, MATIÈRE translittéré MATIERE dans l'atlas natif existant.
- Le cas particulier MOJO/PLATE, les trois racks Tools, les vues étendues ENV1/SLEW et 24 pédales ont été exercés. Les traces de recette PB proviennent des 24 signaux illustratifs R19 échantillonnés à 32 points ; Tools : courbes de banc approximant les motifs R18. Elles sont exclusivement dans test_ui_r21.c / pb_fixture.h, PAS dans le renderer utilisé en production. La planche n'est pas la preuve du comportement sonore.

## Frontière de raccord
Le routeur historique garde les gestes, mapping, aléas, sélection et retour. Ne jamais associer par numéro de façade à un paramètre moteur. L'assembleur fournit le même `ui20_frame` (identité instance, identités des K, révision, valeurs et télémétrie). Il fournit en plus un `ui21_view` de même révision, un `ui21_visual` associé à chaque instance du frame : indice de façade **graphique** R19/R18, état négatif des knobs, signal de référence optionnel, paramètre focus, chaîne de valeur déjà formatée dans sa vraie unité. 0 token K = absent, aucun knob dessiné. Slot inactif = aucune trace rendue. Aucune valeur simulée ni conversion d'unité dans le renderer. L'identité de détail vient de la gestuelle de donneur existante et doit correspondre à la sélection. Aucun nouveau geste défini ; la garde R20 demeure propriétaire de la transmission à l'adaptateur.

Intégration : le propriétaire du bandeau dessine y0..45 (autonome ou compacte Miroir), puis appelle `ui21_render_page` ; délégation exacte à R20 pour Labos/LFO et R21 pour Pedalboard/Tools. Pas de changement du bandeau, de Filter, LOOP/GATED, macros, moteurs, ports ni sons. LCD polyline reçoit la télémétrie normalisée du donneur, 32 points max par trace ; compléter les fournisseurs spécialisés si l'animation exige d'autres primitives (enveloppe segmentée, FFT, marqueurs réels). Pas d'imitation temporelle ni statique de la sortie réelle.

## Recette reproductible
Dépendances R20 `../ui-control-r20`, R19 `../ui-fx-style-r19`, R05 épinglé (identique aux blobs de R20).
```sh
R05=$(mktemp -d)
git archive e85b5eaa85f32f25c5cd7db9fde3db57cb3edd45 garage/east-west-emu/ui-harmonisation-05 | tar -x -C "$R05" --strip-components=3
cc -std=c99 -DPLAT_HOST -Wall -Wextra -Werror -O2 -I../ui-control-r20 -I../ui-fx-style-r19 -I"$R05" ui_r21.c ../ui-control-r20/ui_r20.c "$R05/zulu_ui_common.c" test_ui_r21.c -o /tmp/ui21test
/tmp/ui21test
cc -std=c99 -DPLAT_HOST -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -I../ui-control-r20 -I../ui-fx-style-r19 -I"$R05" ui_r21.c ../ui-control-r20/ui_r20.c "$R05/zulu_ui_common.c" test_ui_r21.c -o /tmp/ui21asan
ASAN_OPTIONS=detect_leaks=0 /tmp/ui21asan
```
PASS 3 291 620 assertions O2 et ASan/UBSan chacune : 24 PB +9 Tools en dispositions 1–3, détail, inactif (les signaux ne changent plus le rendu), refus snapshots révision/face/instance détail incohérents sans mutation, répétabilité, conservation y0..45 (11 040 pixels), sentinelles framebuffer, et point d'entrée commun conservant R20 bit à bit. R20 réexécuté (1 204 086 assertions, 41 appels stub). Les chiffres comptent surtout les pixels comparés, pas autant de scénarios.
Les captures .ppm sont de vrais framebuffers hôte, planches avec bandeau raster R18 de contexte. Les sources du bandeau et données de démonstration sont distinctes du renderer. Le CPU fm1-emu/SDK n'était pas disponible dans l'environnement de ce lot (recherche locale). Pas de recette appareil, pas de flash ni d'APK. Ne pas marquer les gestes validés sur appareil.

## Suite
Brancher le vrai mapping de l'assemblage (tokens, valeurs aux unités originales, télémétrie et sélection) ; intégrer le point d'entrée au renderer du Garage FM-1 CPU et valider sur deux cibles, puis tester Redmi et FM-1 : rack/effet, K1–K4, sélection négative, modulation réelle, retour, autonome/Miroir, absence de traces inactives et sans régression.
