# Zulu Storage / BOOST R08 — charge simultanée et raccordement
20/12/2026 — Garage isolé, parent R07 `89a783d3960186103191b758f8a82a37c91268d9`. **Aucun flash, aucune promotion.** Respect du Registre, des priorités Vigie, des contrats de ports, des références sonores. Aucun moteur de production ni façade modifié.

## Résultat expérimental
R07 boundary témoin SDK authentique, quatre lecteurs mono PCM16 44,1 kHz + enregistrement stéréo PCM16 44,1 kHz, secteur logique 4K aligné, délai USB simulé 600 µs commande + 500 µs secteur. Comparaison témoin seul vs témoin + calcul diagnostic RING R36, MULTI compensé et PULSE optimisé R39 (chaîne sur bus isolé), une voix EAST historique C à 44,1 kHz et une voix WEST FM historique C à 48 kHz. WEST utilise son débit natif, 278/279 frames par callback 256 frames 44,1 kHz, sans rééchantillonnage et sans mixage. Aucune approximation du moteur final. Le bus de diagnostic ne modifie ni master ni capture.

| Mesure hôte | Profil 0 | Profil 3 |
|---|---:|---:|
| Callbacks avant STOP | 10350 | 10350 |
| PCM enregistré (octets exacts) | 10613760 | 10613760 |
| Lectures vides / erreur de valeur / push raté avant STOP | 0 / 0 / 0 | 0 / 0 / 0 |
| Pic mesuré hôte (tick 24 MHz converti) | 117,083 µs | 2883,667 µs |
| Part moyenne wall CPU du rendu | 0,0 % arrondi | 2,3 % |
| Non-fini FX/owner / dépassement instrumenté | 0 / 0 / 0 | 0 / 0 / 0 |

Quatre fichiers originaux intacts; retrait sticky éprouvé, reprise automatique interdite, dernier CAP1 absent, CAP0 publié et exact. 34 blocs vides attendus dans l'essai de retrait volontaire, pas dans la prise. La durée réalisée est 2653440 frames (60,168 s). Aucun test audio musical d'EAST/WEST ou de Bruit réel ici; la non-régression démontrée est **celle du trajet PCM témoin**. Le précédent test R07 de 10 min/fragmentation n'est pas réexécuté à charge DSP R08. FX et propriétaires hôte réservés dans les deux profils: 3328 + 3236 octets (pas de mesure de la mémoire complète produit). Ne pas additionner les pics FX et synthés sur des instants distincts.

## Cible FM-1 : compilation réussie, JIT non qualifié
Même toolchain et SDK R07; adaptation de link libm/libc/libcompiler-rt selon R39, uniquement copie locale. Pas de soft-double, contraintes RAM code/registres SDK intactes. Les owners hôte ne sont PAS compilés sur cible. Le JIT n'émule pas le disque USB : données périodiques injectées dans les vrais anneaux par une fixture RAM. Deux variantes, toutes deux NOK cadence audio JIT, y compris témoin sans FX. Totaux statiques = .data+.bss + .ram_text + pool, pas stack dynamique ni mémoire du système entier.

| Mesure native | Essai 1 | Essai 2 |
|---|---:|---:|
| Flash image | 95272 B | 95320 B |
| .data+.bss / limite 98304 | 22352 B | 24400 B |
| RAM code / limite 32768 | 3408 B | 3408 B |
| pool / limite 344064 | 95316 B | 95316 B |
| RAM statique totale | 121076 B | 123124 B |
| Delta vs R07 117904 B | +3172 B | +5220 B |
| Demi-buffers starved, profil 0 / profil 3 | 1293 / 1280 | 1343 / 1342 |
| Erreurs anneaux vides, profil 0 / 3 | 45 / 55 | 0 / 0 |
| Erreurs PCM / push, profil 0 / 3 | 252 / 1 ; 252 / 1 | 0 / 0 ; 0 / 0 |

Essai 2 : refill mémoire déplacé et accéléré, exclusivement dans le callback (hors chronométrage instrumenté); anneaux corrects, mais cadence JIT toujours NOK. FX état et 2 buffers : 3200 B cible. Pics partiels essai 2 profil 0 3661 ticks (152,54 µs), profil 3 39082 ticks (1628,42 µs), FX 35464 (1477,67 µs); **ne pas interpréter comme budget DSP disponible**, car hors feeder et starved. La cause du signal starved native n'est pas établie. Profil natif 1 n'a pas le chargement EAST/WEST. Vérifier arbitre ISR / DAC demi-buffers sur même base R07 et sur matériel avant toute décision. Pas de mesure physique, pas de plafond polyphonie/FX.

## Filiation et reproduction
- SDK et toolchain identiques R07, voir ../r07/README.md et son REPLAY.sh.
- FZuluTek R39 commit `c81270c2a40345b74423cc855ab919f728b98e5f` : donneurs R34/R36/R39 vérifiés par blob et manifest, génération float → stable → compensé → pulse optimisé. Traitements retenus comme charge de référence R39 et non présumés être les derniers traitements intégrés au produit. REPLAY valide SHA256 des fichiers réellement compilés.
- Archive R22 du 19/12, donneur WEST-0021, `bancs-sources/WestBlOk-0021-sources.bundle`, checkout `bdcdda80c76409e88b4e7ea0bba4d4166d82813a`, fsck OK. EAST `app/src/main/cpp/east_bench/east/atek_voice.c/h` et shim libm Android `app/src/main/cpp/east/fastmath.h`. WEST `blocs-c/garage/east-west-emu/west-c-parity/west_voice.c/h`, concordance manifest R39. Références historiques authentifiées mais pas runtime actuel.
- REPLAY.sh exige SDK authentifié, dossier donneurs r34/,r36/,r39/ issu des commits ci-dessus et archive R22. Exécuter avec sh dans un dossier de sortie neuf. `R08_NATIVE=1` ajoute les deux essais JIT négatifs. Patches appliqués à blanc, script contrôlé syntaxiquement; logs de la sortie réelle initiale dans RESULTATS.txt. Aucun binaire distribué.
- Décisions de banc: profil 0 vs 3, quatre pistes + REC, une voix par référence, trois traitements au nominal. Ne constituent pas des limites de produit. Contrat de raccordement distinct dans RACCORDEMENT.md.
