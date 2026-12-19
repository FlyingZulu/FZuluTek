# R34 — Portage C des 24 pédales restantes (Garage, 19 décembre 2026)

**Diagnostic isolé, jamais firmware de livraison.** Reprise explicite demandée après la passation Labos. Donneur : Garage R33 `38457ca4d4b6b5112d09d752c7baa993df68eb6d`, archive Bibliothèque `Zulu-R33-Pedales-Integration-FM1-Garage.zip`, SHA256 `b673c45781cf1e760f6ba2274f4f8dfe349d3ab8bf1f03c3b295ee0cf8ddf9a5`; empreintes des fichiers `host-source` dans donors.sha256. Ni ECHO ni FREEVERB, masters WEST, ports, ABI, paramètres, façade, gestes, ni APK modifiés. Le journal de passation Labos est conservé.

## Réalisation
`pb24.c/.h` : 24 calculs DSP d'origine portés en C, état par instance et pool fourni par l'appelant, sans allocation dans process; 15 chemins continus JS (dont Shimmer) et 9 anciens traitements hors ligne devenus incrémentaux. BBD wet mono conservé. Configurations fixes (ordre des valeurs donneur, pas les identifiants des ports). Refus d'un pool insuffisant sans mutation de l'état. Shimmer legacy/A et noyau B; B exige une trajectoire de ratios du détecteur hors ligne original, **pas** de détecteur temps réel intégré. Pas de substitution sonore. MOJO : licence MIT Airwindows jointe. Certains historiques Tape/Retour/Feed/Espace bornés au plus ancien échantillon lu dans la configuration fixe; aucune réduction de la plage de délai. Une future automation exige une vraie stratégie d'historique et de réallocation hors callback, non un reset silencieux.

## Non-régression mesurée
- Double précision de référence, buffers float32 comme chez le donneur : 144 essais synthétiques, 24 x 3 x 2 fréquences (44,1 et 48 kHz), 26 524 800 valeurs de sortie; 26 524 757 égales bit à bit, les 43 autres à max 2,91038305e-11. Découpage 1/37/128 identique, ASan/UBSan identique (LSan désactivé). Avant/après réduction exacte des pools : mêmes sorties.
- 72 essais WEST R25 48 kHz sur extraits PCM authentifiés par SHA256 (NotchGate FM N2, Fold N2, Modal-EF N2 et FM-Tenue à 6 s), 13 824 000 valeurs toutes exactes. Aucune réécriture des masters ni audition subjective prétendue.
- 52 essais indépendance, in-place et segmentation sur 212 992 trames stéréo, contrôlés aussi ASan/UBSan.
- 52 sondes CPU Pi32v2 r3 (2 taux, 26 modes avec Shimmer legacy/A/B), libm/libc/compiler-rt authentiques : 26 624 valeurs float32 natives identiques au témoin C hôte. Les pas d'instruction dans les CSV ne sont pas des cycles.
- Rejeu R32 : 342 layouts identiques / 354 460 assertions hôte, transitions ECHO/FREEVERB. Garde d'admission R33 : PASS. Catalogue R33 rejoué, 27 lignes finies.

## Diagnostic CPU FM-1 : résultat bloquant
SDK fm1-base et fm1-live 0.6.0, JieLi Pi32v2 r3, modèle 240 MHz, 44,1 kHz. SDK stock refuse les routines double logiciel (jit-stock-rejection.txt). Uniquement pour instrumenter le coût, copie SDK jetable avec ce contrôle transformé en avertissement via R34_DIAGNOSTIC_SOFTDOUBLE=1; interdit pour le firmware réel. 26 modes, huit répétitions de 32 trames wet dans callback de 256 : 23 modes dépassent leur budget isolé de 32 trames, 3 en dessous (MOJO 77,5%, Trem 41,9%, Pan 68,5%). Le run global a 51 demi-tampons non servis; l'initialisation et le rendu font partie du run, pas tous des scopes mesurés. Pas d'acceptation double. 

## Simple précision expérimentale, sans activation
Génération séparée `gen_float.py` : seuil **proposé par l'agent**, par cas, max <= 1 unité PCM16, RMS <= 0,1 unité PCM16. 69/144 essais synthétiques et 35/72 WEST échouent; 16 pédales ne sont pas retenues. Huit passent sur leurs neuf scénarios et les 16 sondes Pi32v2 correspondantes passent le seuil face au témoin float hôte. Pire écart hôte parmi huit : 9,43243504e-6 (0,309 unité PCM16), RMS pire 1,22124261e-6 (0,040 unité). Ce n'est ni une identité bit à bit ni une validation d'écoute.

Banc huit candidates : **garde SDK stock PASS**, une seule pédale à la fois, huit callbacks de 256 trames mesurés par pédale, initialisation déplacée hors callback. Pool de lignes en plus de l'état cible de 496 octets, sans coût global de l'instrument. Maximum temps mesuré sur deadline de 256 frames = 5,805 ms.

| Pédale | Max µs | % délai | Pool octets |
|---|---:|---:|---:|
| RAT | 186,500 | 3,213 | 0 |
| FUZZ | 187,958 | 3,238 | 0 |
| TEMPO | 219,708 | 3,785 | 132320 |
| PLATE | 648,667 | 11,174 | 71576 |
| BLACK | 644,292 | 11,099 | 131656 |
| RETOUR | 503,792 | 8,679 | 220144 |
| ESPACE | 576,292 | 9,928 | 88920 |
| PULSE | 789,167 | 13,595 | 0 |

Mesures = modèle FM-1, réglage nominal 60/60/60/60, pas carte physique ni chaîne EAST/WEST/Bribri. SRAM binaire diagnostic réduit 277044 / 475136 octets (pool partagé entre essais), marge 198092 pour CE diagnostic; réserve SDK incluse. Sept demi-tampons non servis au niveau global malgré compteur plateforme zéro. Pas de validation temps réel de l'instrument. Mesures 32 trames sur les 26 modes float disponibles à titre exploratoire, y compris les variantes refusées. 

## RAM et intégration à résoudre
Historiques float32 nécessaires : Tempo 30 BPM, 4 temps = 8 s, 2 lignes, 2 822 416 octets à 44,1 kHz et 3 072 016 à 48 kHz; incompatibles avec les 475 136 octets SRAM du SDK. Variante test Tempo 529216/576016 octets à 44,1/48; Tape 429752/467752. Ne pas raccourcir un délai ni changer le son pour faire entrer le code. Évaluer stratégie mémoire vs longues durées autorisées par le donneur, conserver admission atomique. R34 ne possède pas encore l'owner temps réel, raccordement des 104 IDs, lifecycle (transitions STOP, bypass, rappel, limiter/no-input), automatisation des réglages, suivi de hauteur temps réel B, chaines complètes ni cible physique. Les huit candidats sont une liste de reprise, non qualification de produits. Les seize autres : optimiser le coût sans altérer références et les retester. Uniquement après autorisation et assemblage musical authentique, essayer sur FM-1 et Redmi : mesures du rack à réglages extrêmes, simultanéité budget CPU/RAM, transitions/STOP, rappel, gestes préexistants, niveaux, écoute A/B. Ne pas activer les variantes avant approbation.

## Reproduction
Depuis ce dossier, avec R33 extrait, `sh run-host.sh /chemin/R33/host-source`; avec les PCM R25 authentifiés et mesures.json `WEST_RAW_DIR=/chemin/r25 sh run-host.sh /chemin/R33/host-source`. `sh run-float.sh ...` et même variable pour WEST (sortie 2 attendue, les échecs restent visibles). `cc -O2 -ffp-contract=off pb24.c test_independence.c -lm -o /tmp/independence && /tmp/independence` (ASan/UBSan en plus). `sh run-native.sh /chemin/jieli-linux-toolchains-20260730.1 /chemin/fm1-emu` (PB_TYPES, PB_RATES facultatifs); `R34_FLOAT=1 PB_TYPES="1 2 9 11 12 18 22 23" sh run-native.sh ...`. Pour diagnostic complet avec toolchain R22 préparée, dossier de sortie neuf: `R34_FLOAT=1 R34_ELIGIBLE_FULL=1 sh run-jit.sh /chemin/toolchain /chemin/sortie`, puis `python3 decode_panel.py /chemin/sortie/panel.ppm eligible`. Sans ELIGIBLE_FULL : scope de 32 trames sur 26 modes. Double instrumenté strictement isolé via R34_DIAGNOSTIC_SOFTDOUBLE=1. Les packages diagnostics ne sont ni publiés ni à flasher. Les logs et scripts de test sont conservés ici, les archives sources/PCM restent à leur emplacement canonique.
