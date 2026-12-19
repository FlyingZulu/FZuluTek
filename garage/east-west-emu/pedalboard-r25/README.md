# R25 — Pedalboard K4 / façade commune (19 décembre 2026)
Banc C hôte RGB565, **pas** test CPU fm1-emu, pas DSP. Base R22 1f600a9f0e152e399cdcfeb34932274e6709432c. R20/R21 sources intacts, ajout test uniquement. Le pilote approuve le design R25 des 24 pédales pour EAST, WEST et Bruit!Bruit!, avec quatre commandes ; [décision et maquettes](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-19-pedales-r25-da-commune.md). Pas de transfert automatique entre moteurs ni APK. Les nouveaux paramètres sont documentés dans le Registre ; les huit autres pédales restent inchangées.

## Contrat
Donneur autoritaire fournit révision, identité instance/paramètre, valeur de base/effective, unité, permissions, échantillons de télémétrie et états. Aucun token n'est déduit du nom ou de la façade. K4 absent tant que propriétaire réel non raccordé ; jamais de commande fictive en production. K1–K3 conservent leurs identités, unités et comportements. La trace réelle passe par ui20_frame et ui21_view, même révision. La recette R25 utilise des échantillons fixture, pas une courbe sonore simulée en production. Deux canaux traités distincts (STEREO/WIDTH) et formes LFO demandent une télémétrie spécialisée si le donneur les expose : R21 n'a que référence + sortie. ROOT Shimmer : sémantique à décider par écoute ; ne pas activer un traitement nouveau.

## Exécution hôte
Préparer les dépendances exactes R20/R21/R05 suivant leurs README, chemins R20 et R21 vers répertoires compacts avec headers/assets/fixtures, comme le lot R22.
```sh
cc -std=c99 -DPLAT_HOST -Wall -Wextra -Werror -O2 -I"$R20" -I"$R21" test_r25.c "$R21/ui_r21.c" "$R20/ui_r20.c" "$R20/zulu_ui_common.c" -o test-r25
./test-r25
cc -std=c99 -DPLAT_HOST -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I"$R20" -I"$R21" test_r25.c "$R21/ui_r21.c" "$R20/ui_r20.c" "$R20/zulu_ui_common.c" -o test-r25-san
ASAN_OPTIONS=detect_leaks=0 ./test-r25-san
```
Résultat O2 et ASan/UBSan chacun : 288 configurations (1/2/3 cartes, chaque sélection, étendue/miniature), 2304 gestes K1–K4, 864 images de télémétrie fixture, 0 étiquette K4 manquante, 30 800 971 assertions principalement pixels. Seule zone K4 change à l'ajout ; les huit K4 existants sont identiques ; sans retour autoritaire aucun changement optimiste ; variation des samples dans LCD seulement ; inactif ne trace pas ; refus commande périmée, mauvais token, mauvaise instance, retour refusé et frame périmée. Témoins R20 1 204 086 assertions, R21 3 291 620, R22 garde PASS, RND 16 128 combinaisons PASS. Empreinte test SHA256 62c921d1a5e4a3320a03db78c267e8c19153f7cc88caf7b0c795f0f286588cbd. Source R20 blobs 7a5528d719b5f8085c21eb294e9cd522b886b2ee / ffd3e561e75e34120f754a1cc195fd435f4cfdb6 ; R21 5969c39f0f125e8a26308e3325732709fef90372 / d6fbe012904cf4834534b127333f2885c6b52663 vérifiés.

## Bloqué
Rapport de reprise R22 19/12 : outillage SDK et fm1-emu 0.6.0 authentifiés dans archive séparée, témoin ATEK303 seulement, aucun assemblage EAST/WEST musical. Ne pas utiliser témoin silencieux ni ancien APK. Test CPU, son des K4, retour LCD réel, presets, macros, no-input/limiteur et Redmi restent à qualifier. Nouvelle demande distincte du pilote : actualiser DSP des pédales ; requiert donneurs propriétaires identifiés et tests de compatibilité. Ne pas inventer les unités ou ROOT. Aucun moteur modifié dans R25 UI.
