# WEST R34 — garde CPU2 native / accélération CRC / admission
22 décembre 2026 Europe/Paris. Parent Garage R33 `8c19b62ad628e6a6fd87568eadd14125ee8cd807`.
**Exploration diagnostic seulement. NO-GO produit** : vrai WEST 0036 absent, aucun mix/REC wet réel, timeout SDK non borné au bloc; aucune modification des BLOK, ports, paramètres, sons, gestes, SDK, fréquence ou branche produit. Aucun flash/APK. Ne pas fusionner.

## Provenance
R33 avait perdu le SDK coop exact. FLY R12 (Atelier-zulu 61f9abac428a82881d40f4f6d745f79cdea9c643) l'a reconstruit. Copie privée du SDK reconstruit et du runtime; documentation SECOND-CORE.md, binaire R32 long-stall900 reconstruit et fm1-live 0.6.0 ont tous les SHA256 d'origine (proofs/recovered-baseline.sha256). Recette R32 épinglée, même pin DSP (FX-PINS.sha256, vérifié). Les maîtres et les kernels restent intacts. FLY R12 non promu: R09 conservé. Pas d'assimilation au vrai propriétaire WEST.
Témoin R32 long-stall900: CPU0 EAST historique + FLY R09 + SRC synthétique vers 48 kHz, CPU2 Ring/Multi/Pulse à pool nul, quatre lecteurs et REC en RAM, LCD temporisé, observations GLO en boucle main, 240 MHz, callback 256 frames/44117,647 Hz, période 139264 ticks 24 MHz = 5802,667us; 180ms blackout RAM / 3s phase 900; STOP à 10240 blocs. FX non sommés dans le master ou REC; aucune USB réelle ou périphérique physique.

## Garde réellement raccordée au témoin
Le noyau R33 et l'adaptateur natif remplacent uniquement la couche stress.c sur une copie de témoin. État canonique CPU0, copies de travail, CRC32C entrée/état/sortie, génération, cookie, bornes finies, config immuable, pool nul, barrières et join SDK. Pas de repli dans ce témoin: aucun budget de replay certifié, refus sticky et arrêt de la prise diagnostique DRY (recorder.failed=1), drain du fixture, pas de réutilisation si non joint. Ce n'est pas le protocole PART/ACK du véritable REC.
Trois tables réfléchies (4 bits 64 B, 8 bits 1024 B, slicing-by-4 4096 B) produites en RAM statique au démarrage avant CPU2. Deux tentatives initiales ROM refusées par le checker SDK (constantes ressemblant à des adresses); conservées dans proofs; checker intact, prototypes memcpy/memcmp déclarés, comparaison des bornes sans fabsf équivalente. Pas d'allocation dans callback.
Variante borrow: lecture CPU0 de job.l/r après join/validation, exclusivement dans le même callback avant nouvelle soumission; pas de copies L/R supplémentaires de 2048 B. Chargement 32 bits aligné alias-safe par builtin_memcpy, fallback byte unaligned/big-endian. Ne jamais emprunter les sorties au-delà du callback. Table immuable tant que worker actif.
Variante budget: refus AVANT commit si timing restant inférieur à 16000 ticks (666,7us, réserve expérimentale pas WCET); après commit contrôle deadline (un refus après commit invalide toute la prise, phase privée possiblement avancée). Le hash de preuve suit ce contrôle; mesure callback externe l'inclut. Le wait SDK de 8ms reste supérieur à 5,803ms. NE PAS confondre refus de résultat et annulation bornée du worker; pas de timeout matériel sûr ni de repli garanti.

## Mesures
Données JIT/strict séparées. Pics calculés à partir des ticks du callback complet, pas CPU lissé final à STOP. Somme RAM = ram_text + data/bss + pool; pas heap/stack matériel.

| Variante | JIT 64s : pic % / us | RAM B | Strict 4s : pic % | Trous / critiques strict 4s | Strict 64s |
|---|---:|---:|---:|---:|---|
| R32 (R33 strict) sans garde | 49,12% / 2850,21 | 241204 | 79,02% | 0 / 0 | PASS 78,83% |
| nibble | 57,00% / 3307,54 | 244404 | 88,41% | 27 / 54 | NON ADMIS (court) |
| byte | 54,46% / 3160,25 | 245364 | 86,31% | 16 / 33 | NON ADMIS (court) |
| slicing4 | 53,89% / 3127,33 | 248436 | 85,58% | 0 / 0 | PASS 85,58% |
| slicing4 borrow | 53,95% / 3130,79 | 246388 | 84,98% | 0 / 0 | à faire |
| borrow + budget | 53,96% / 3130,83 | 246404 | 85,01% | 0 / 0 | à faire |

Les 5 longs JIT (64s, 10240 blocs chacun) et le strict long slicing4 (288,51s mur) : 61440 jobs acceptés, 60 Mio REC au total, chaque fois 10485760 B drainés FNV484013653, FX FNV3739238391 (5242880 floats), 2621440 Q23 produits/consommés SRC FNV694287259, FLY/EAST dry/wet/control exactement identiques à R32, 0 trou/critique/xrun/starvation/repli/attente finale. Comparaison empreintes et compteurs, non preuve exhaustive mot-à-mot du signal natif. Strict slicing4 : pic 119176 ticks = 4965,67us, réserve mesurée 837us (14,42%, non WCET). Surcoût vs R33 strict +391,25us, +6,75 points de période. Borrow gagne 2048 B vs slicing4; +5184 B vs R32 (budget +5200 B). Aucun gain de voix revendiqué.
Strict 4s: 529 blocs. R32 short référence 541696 B drainés; nibble 63488, byte 166912 (FX empreinte différente car trous lecteur), slicing4 523264, borrow & budget 522240. Ce sont des prises en cours (pas de STOP/drain), backlog inféré 18432/19456 B pour les trois dernières; empreinte FX 3958971600 identique à R32 strict court. Ni nibble ni byte ne sont admis même si zéro xrun SDK. Borrow/budget : restent à tester longs strict et différents blackouts.

### Défauts natifs
Budget-0 (contrôle sain) : 548 blocs acceptés à 4s JIT, aucun refus; budget-1 bit de sortie inversé, budget-2 cookie manquant, budget-3 état modifié après sceau : chacun 97 jobs soumis, 96 acceptés, 1 refus sticky, STOP diagnostique. Budget-4 résultat valide mais volontairement tardif (CPU2 attend 132000 ticks au job 97) : 96 acceptés, 1 refus, late=1, quarantaine=1, pic callback 137584 ticks/24 = 5732,67us (98,79%). Pas de nouveau job après refus, 99328 B DRY drainés dans chaque essai (prise invalide, pas un succès REC). Aucune garantie pour un retard arbitraire ou corruption cohérente.
### Hôte
8 configurations O2/SAN × 4 variantes; toutes 10240 blocs / 5242880 floats bit à bit égaux au chemin série direct avec état ABI complet; CRC vecteur canonique et 16388 couples taille/alignment par build vs oracle polynomial indépendant, 8192 altérations d'un bit détectées par build, 7 replays exacts/9 refus/2 corruptions finies avec sceau recalculé volontairement acceptées/5 contrôles admission par build. ASan+UBSan (LSan désactivé). Le test hôte standard appelle le chemin copie; l'usage sans copie est couvert par le témoin natif. Aucun coût Linux assimilé au temps réel FM1.

## Reproduction
1. Reconstruire le témoin R32 long-stall900 via README R32, en utilisant le SDK coop exact retrouvé par FLY R12 (pas un SDK substitut); vérifier preuves de base (binaire, doc, émulateur). Donneurs non redistribués. Vérifier FX-PINS.sha256.
2. Dossiers neufs. `bash run-native.sh <SDK copie> <runtime R15> <witness R32 long-stall900> <out> base 0 12000 0`. Modes nibble, byte, slice4, slice4-borrow, slice4-borrow-budget. 64000 pour longs, strict dernier argument 1. Pour injection fault 1..4 utiliser -budget, durée 4000 JIT. Les répertoires déjà construits doivent correspondre à la variante; sinon repartir en neuf. Les builds ne modifient que le témoin de sortie. Aucun binaire distribué.
3. `python3 measure.py <out> proofs/reference-r32-long.json` (comparaison long uniquement; short non équivalent par construction). `bash run-host.sh <donneurs R32 witness/dsp> <out racine>` après construction des quatre dossiers nibble-ram, byte-ram, slice4-ram, borrow. Logs et JSON dans proofs. Voir CODEX.md.
