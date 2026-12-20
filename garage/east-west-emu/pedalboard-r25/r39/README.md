# R39 — raccords sélectionnés, précision et budget FM-1 (Garage uniquement)

20 décembre 2026. Pilote : « Impec, on garde cette correction. Tu peux continuer sur le raccordement des effets retenus et vérifier la consommation DSP et RAM sur FM1. Pas de régression. » Validation d'écoute du **Tremolo R38** (smoothstep 8 ms retour dent de scie montante) : référence à préserver ; aucun APK ni geste écran ni matériel testé par cette validation. Ne pas étendre automatiquement aux autres formes, ne pas réactiver les anciens floats refusés, ne pas modifier AutoPan P2 ni les masters. Sélection R38 : Ring Mod, Multibande, Bitcrusher, Decimator, Feed, Matière, Pulse uniquement pour ces nouveaux raccords en amont ; POST et exclusivités Bribri intacts.

## 1. Raccords, propriétaire et limites

Contrat Atelier-zulu ff39a233bd3834977045e39b9f69735185c1890f (projets/contrat-ports-patch-zulu.md), décisions R36/R38. Le donneur WEST 0021 `west_params` comporte `captured` (référence vers extrait PCM16 mono; le lecteur module la vitesse) et `eastSource` (flux audio mono, 48k de référence, prioritairement masqué par `fmCapture`). Aucun point d'insertion audio générique avant oscillateur interne, SO1/MO1/MO2 restent des points de sortie/mesure, jamais entrées. Pas de conversion stéréo→mono implicite. `west_link.c/.h` : adaptateur hôte indépendant qui copie les paramètres du propriétaire et ne remplace qu'un des deux pointeurs autorisés ; bypass ne change rien. Mode FM seulement, extrait PCM direct à format/durée identiques, buffers distincts et appartenant à l'appelant, pas de réallocation en callback. MOD exige eastSource existant, fmCapture absent, longueur de bloc suffisante; refuse valeurs hors ±1 ou non finies (borne nominale de ce banc, pas un nouveau contrat physique). Refus atomique sans mutation des paramètres, aucune boucle ni état caché, ne prouve pas une déconnexion en jeu sûre. Le binder sait transférer un **signal préparé**, pas créer un effet de catalogue ni intégrer un owner runtime. Il ne valide ni pointeurs arbitraires ni capacité physique au-delà du contrat d'appel. Le PCM est prétraité HORS LECTURE, immutable pendant le rendu, pas insertion temporelle entre oscillateur et FM. `route_harness.c` utilise le donneur inchangé plus la copie R26 N2 existante, deux voix mono explicitement indépendantes (audition stéréo R37).
- 18 refus atomiques (effet hors liste, mode, PCM source absente, mauvais taux/durée, alias exact, direct off, fmCapture prioritaire, flux absent, NaN, niveau, longueur, double raccord, placement, dry incohérent, alias des paramètres) ; 18 slots sélectionnés R37 (3 variantes Ring + six autres effets x deux trajets) et 7 dry réémis PCM16 bit-identiques, avant/après bind, blocs 37/128; aucun WAV maître réécrit. Témoins historiques utilisés même si kernel float non admissible.
- Avec les C candidates R39, comparer aussi AVANT et APRÈS WEST (seuil historique proposé R34 max 1 et RMS .1 compte PCM16) au NORMAL entendu R37. Ring 24/180/880 exact six slots; Multibande et Pulse passent les deux trajets (max 1 compte PCM16 en sortie, RMS <= .016); Feed et Matière passent *cette* phrase mais échouent aux références plus larges. Crush/Deci échouent sur les deux trajets : ne pas les raccorder en production. Pas de changement des sons de référence; le seuil n'est pas identité bit à bit ni approbation automatique.
- Ne pas activer les liaisons dans un firmware, ne pas créer un ID ou adapter le BLOK sans autorisation. Grain live, OSC interne, entrée générique stéréo, existence d'un runtime musical 44,1k, Propriétaire de buffer/cycle de vie, politique MIDI/transport/rappel, limiteur et STOP restent à authentifier. Placements C/M envisagés par effet; pas d'obligation de deux instances simultanées. Menu GLOBAL prioritaire contextuel inchangé. La version native du moteur complet n'est pas jointe aux essais, donc pas de mesure de chaîne instrument réelle.

## 2. Précision, portage

R35/R37 et les références R34 furent générés à partir des sources R33 authentiques. `gen_stable.py` travaille sur une COPIE générée R34 float et reformule seulement la récurrence de Matière/Multibande en position + différence première : z' = z + d', d'=x*(1-r)+[2r cos(w)-1-r²]*z+r²*d. Coefficient de rappel stable = -((1-r)²+4r*sin²(w/2)). `gen_compensated.py` précise le coefficient d'amortissement (1-r²)=loss*(2-loss) et compense les deux accumulations avec état d'erreur float supplémentaire; aucun changement de résonances, enveloppes, tanh, mix, réglages ou référence intentionnel. Première variante stable : 7/18 échecs (1 Multi, 6 Matière); variante compensée : 2/18 (Matière), 9/9 Multi passent, max écart 6,43916428e-6 (~0,211 unité PCM16), RMS pire 1,72947178e-6 (~0,057 unité). R35 phrase et 2 trajets R37 Multi passent également. Matière s'améliore, 2/9 encore refusés, ne pas substituer. `gen_pulse_opt.py` sort du callback seulement les quatre coefficients fixes de Pulse modes 0 et 2, mode1 garde calcul enveloppe dynamique; 9/9 essais et hashes identiques à float R34. R34 float Crush, Deci, Feed inchangés (36/36 hashes de Crush/Deci/Feed/Pulse inchangés ensemble sur anciens 2 taux + WEST). Aucun changement à R34 original ni ABI catalogue.

54 scénarios existants (6 effets ×9, 10 087 200 valeurs) : 30 passent seuil, 24 refus (Crush 9, Deci 8, Feed 5, Matière 2). Blocs 128/37 et ASan/UBSan 37 résultats identiques, LSan désactivé ; les refus restent visibles. Tests autres fréquences et positions temporelles, transitions et qualités réelles de la voix restent nécessaires. `route-results.json` et `host-results.txt` détaillent source et sortie, avec ancienne version double en témoin. 
## 3. Cible FM-1 : mesures de coût séparées

SDK Pi32v2 r3, fm1-live 0.6.0 modèle 240MHz, 44,1k, huit mesures de 256 trames par cas, scope du noyau stéréo, init hors callback, fixture déterministe; la durée du buffer à 44,1k est 5,805ms. Cas stress Multi mode1, Feed a=0 mode1 (pool max pour le profil à 44,1k), Pulse mode1. Chaînes 3 et 7 = effets en série, pas 2 placements ni moteur musical. Le cas 7 contient quatre noyaux REFUSÉS (exploration de coût uniquement); aucune promotion. Aucun appel de double logiciel, garde SDK stock PASS, zéro demi-tampon non servi sur les deux runs d'émulateur et compteur plateforme 0. Pas un résultat sur silicium/ampli/DAC, ni une garantie sur instrument complet. Scope inclut sélection simple des états, exclut génération fixture, I/O, moteur, mixeur, séquenceur, écran et limiteur.

| Effet | Max µs / 256 | % période | État cible B | Pool nominal B | Fidélité |
|---|---:|---:|---:|---:|---|
| Ring (180 Hz) | 42.750 | 0.736 | 32 | 0 | référence R36/R37 |
| Multibande compensé | 1091.792 | 18.808 | 560 | 0 | 9/9 + R35/R37 |
| Bitcrusher | 329.292 | 5.673 | 560 | 0 | refus |
| Decimator | 341.542 | 5.884 | 560 | 0 | refus |
| Feed | 552.292 | 9.514 | 560 | 968 | refus multi-cas |
| Matière compensée | 1119.375 | 19.283 | 560 | 0 | refus multi-cas |
| Pulse fixe optimisé | 312.250 | 5.379 | 560 | 0 | 9/9 + R35/R37, mêmes hashes |
| Chaîne Ring/Multi/Pulse | 1442.292 | 24.846 | 1152 | 0 | coût seul, pas recette sonore cumulée |
| Chaîne 7 (non admissible) | 3782.042 | 65.152 | 3392 | 968 | coût seul |

Stress : Multi mode1 max 1201.333µs 20.695%; Feed pool 6424B max nominal sur plage de fréquence (48k: 6992 B théorique de ceil(48000/55)+1 par 2 ×4, vérifier allocation), 564.333µs 9.722%; Pulse mode1 791.458µs 13.634%. Premier run Pulse fixe 791.542µs → 312.250µs (60,5% moins), chaîne 3 33,136→24,846% ; aucun compromis de qualité. RAM diagnostic total 65716/475136 B (code RAM 5100, data+bss 30764, pool SDK 29844), marge du seul diagnostic 409420 B selon SDK, qui ne constitue PAS la marge d'EAST/WEST complet. États génériques de 560 B par pb24 incluant union et 2 canaux, non minimum pour un mono. Stock pool statique du banc 6800B, tous états réservés ; valeurs colonne = besoin d'instance/cas. Chaîne 7 nominale 4360 B, à Feed pool max 9816 B (hors buffers de routage). En plus : staging extrait PCM16 séparé 2 octets × trames × voies. La source longue 6 s à 48k utilisée pour l'écoute demanderait 576000 B supplémentaires pour UNE voie; ne rentre pas en SRAM FM-1 et ne doit pas être raccourcie arbitrairement ni compressée; vrais slots/banque compacte ou Bribri externe à qualifier. Bloc MOD float 256 ×4 = 1024 B / voie de staging distinct, plus états/owner; stéréo double la taille du staging. Ne pas confondre coût des noyaux et staging ou durée des sources.

Sondes Pi32v2 supplémentaires, 14 cas nominaux 7 effets × 44,1/48k, 256 trames/sonde : sorties natives vs hôte mêmes nouvelles candidates au seuil toutes PASS, 6503/7168 valeurs float32 exactes, max écart 2,98023224e-8 (0,000977 compte PCM16). Cela vérifie l'arithmétique cible, pas la fidélité des quatre variantes refusées par rapport à NORMAL. `native-results.csv` indique pas d'instructions, pas cycles. Les mesures de temps complètes ci-dessus sont indépendantes.

## 4. Reproduction

Sources antérieures inchangées. Depuis racine de test contenant r34/r36/r26/donor/r35-work/r37-work/r37-delivery et refs R34, et dossier toolchain R22 préparé:
```sh
mkdir -p r39-work
python3 r34/gen_float.py r34/pb24.c r39-work/float.c
python3 r39/gen_stable.py r39-work/float.c r39-work/stable.c
python3 r39/gen_compensated.py r39-work/stable.c r39-work/comp.c r34/pb24.h r39-work/pb24.h
python3 r39/gen_pulse_opt.py r39-work/comp.c r39-work/opt.c
cp r34/test_host.c r39-work/test_host.c
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -DPB_REAL=float -I r39-work r39-work/opt.c r39-work/test_host.c -lm -o r39-work/testopt
# sorties 2 attendues pour l'ensemble (refus); blocs 37/128 comparer fichiers
r39-work/testopt 128 r34-source/refs/*-{crush,deci,feed,matiere,multi,pulse}-*.bin r34-source/west-refs/*-{crush,deci,feed,matiere,multi,pulse}-*.bin
python3 r26/prepare.py donor/west_voice.c r39-work/voice.c
cc -std=c99 -O2 -Wall -Wextra -Werror -ffp-contract=off -fPIC -shared -I donor -I r26 -I r39 r39/west_link.c r39/route_harness.c r39-work/voice.c donor/west_voice.c -lm -o r39-work/route.so
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -fPIC -shared -DPB_REAL=float -I r39-work -I r36 r39/fx_probe.c r39-work/opt.c r36/modfx.c -lm -o r39-work/fx-float.so
cc -std=c11 -O2 -Wall -Wextra -Werror -ffp-contract=off -fPIC -shared -I r34 -I r36 r39/fx_probe.c r34/pb24.c r36/modfx.c -lm -o r39-work/fx-double.so
python3 r39/test_routes.py . r39-work
mkdir -p r39-work/jit-neuf
sh r39/run-jit.sh r26-reprise/toolchain r39-work/jit-neuf .
python3 r39/decode_panel.py r39-work/jit-neuf/panel.ppm
sh r39/run-native.sh r26-reprise/toolchain/jieli-linux-toolchains-20260730.1 r26-reprise/toolchain/fm1-emu-0.6.0-linux-x86_64/fm1-emu .
```
Première compilation diagnostic a échoué par faute de clé TOML (no2 au lieu de o2), corrigée dans copie seule; log conservé. Ne jamais flasher le binaire de diagnostic. 
## 5. Suite

Admission au raccord de banc pour Ring/Multi/Pulse (candidats, aucune activation produit) ; autres 4 refus de fidélité à résoudre. Continuer fidélité des horloges/arrondis et des résonances, verifier sur vrais profils et réglages; ensuite identifier owner runtime 44,1k et politique de mono/stéréo, mettre route en place sans perdre état en transitions; si cela nécessite un changement du BLOK, expliquer avant intervention. Rejouer notes/gate, bypass, PLAY/STOP, FREE/SYNC, RESTART, rappel KIT/SNAP, protections du Pedalboard/No Input et geste Redmi — non exécutés sur APK. Aucun APK ni firmware produit modifié, aucun flash, aucune nouvelle validation matérielle. Tremolo R38 approuvé à l'écoute, pas encore portage natif qualifié.
