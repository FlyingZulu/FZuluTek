# Garage EAST / WEST — CPU et mémoire du lecteur granulaire
17 décembre 2026 · **Banc C hôte, pas de firmware ni mesure CPU FM-1.**

## Périmètre et provenance

Flying Zulu demande de mesurer le coût de la restitution à 48 kHz, particulièrement en grain/polyphonie/FM, dans les trois profils NORMAL, ECO et LO-FI du [banc d'écoute](../pcm-profile-listen/README.md).
48 kHz est la référence de ce banc, pas un changement d'horloge de l'appareil : fm1-base documenté fonctionne à 44,1 kHz. Les sources exactes EAST 0195/WEST 0036 et l'exécution fm1-emu ne sont toujours pas attestées ici. Aucun DSP de production, contrôle, APK, .fwsc, flash ni façade modifié.

Sources vérifiées par empreinte Git (summary.json) : port C historique WEST 0021 et lecteur partagé déjà raccordé en Garage pour EAST et WEST (../pcm-integration). Une seule ligne ajoutée **dans une copie générée** de pcm_source.c : nouveau type de port d'essai USER_MU8, lecture octet signé → LUT PCM16 partagée de la banque compact v1. Le reste (quatre grains triangulaires + dry, interpolation linéaire, bords fondus, wrap, pitch, reverse, mix) est inchangé. west_voice.c compilé sans retouche. Le benchmark teste le lecteur commun et le moteur WEST historique, pas le moteur EAST complet ni l'actuelle version WEST. Les trois payloads de 6 s sont ceux du banc d'écoute précédent, vérifiés SHA256 ; source de test originale 160 BPM avec cycles w8/w13 et drums synthétiques. Cas banque d'usine témoin séparé, w13, 100 ms / 16 kHz, 1600 octets, pas directement comparable à la prise longue. Aucun fichier audio nouveau publié.

## Méthodes

- **direct** : garder la source dans son format de stockage (48 kHz PCM16 / 32 kHz µ8 / 16 kHz µ8), calculer l'index source en fonction du pitch × rate/48000, lire et interpoler directement à la cadence moteur. LUT 512 octets déjà dans la banque ; pas de décodage intégral, pas de float buffer source, aucune copie PCM par voix.
- **native16** (ECO/LO-FI) : décoder une fois le payload en PCM16 à 32/16 kHz, conserver la source compressée. Sortie identique bit pour bit au chemin direct de même profil (assertion pour toutes les frames sources, deux directions sur 96000 frames granulaires chacune et signature des 5 scénarios complets). Pas identique au NORMAL.
- **expand48** : construire une copie PCM16 complète à 48 kHz par interpolation linéaire depuis la source compacte, en conservant la source. Conversion témoin, **pas** le filtre polyphase de haute qualité du banc d'écoute ni une recommandation de conversion. Sortie pas bit-identique à direct (interpolation en deux étapes, index et arrondis différents).
- 1, 4, 8 lecteurs indépendants (4, 16, 32 grains max **plus** voies sèches du donneur) ; 4 voix WEST historiques mode Grain, puis 4 voix WEST FM avec porteuse ET modulateur granulaires (8 lecteurs, 32 grains max + dry). Notes/pitches différents, position et panachage forward/reverse, spread .8, fenêtre .67, grain 30 ms, mix 100 %, mêmes paramètres par format ; source unique partagée. Les 4 voix WEST sont instanciées par le banc, pas une preuve de polyphonie de la machine.
- Fréquence 48000, blocs 128 frames = 2666,67 µs. C GCC -O2 sans fast-math, x86_64 AMD EPYC 9V74. 40 scénarios × 15 répétitions de 1 s = 600 rendus chronométrés (3 rotations d'ordre × 5 répétitions ; 1 chauffe par scénario et rotation). Temps CPU thread par bloc, médiane des médianes de rotation ; min/max des 15 moyennes. Temps mur p95 calculé par essai et résumés par médiane ; max global et nombre de blocs au-delà de 2,667 ms. Le temps inclut reset/mix du bloc et horloges, validation hors du bloc. Pas de callback temps réel ni de mesure des cycles MCU. Variabilité hôte importante ; petites différences de médianes non significatives, ne pas extrapoler les pourcentages au FM-1.
- Mémoire : tailles de payload/cache alloués (cache seul selon stratégie), état et scratch ABI hôte, descripteur unique, LUT commune. Allocations exactes des tableaux, pas de RSS process ; hors allocateur, pile, code, banque complète, index, captures concurrentes, FX et mémoire transitoire de l'encodage. Header 16 octets = coût stockage (pas de copie RAM dans ce banc). Si audio résident en flash, ne pas compter automatiquement son payload comme SRAM ; débits/latences de flash cible à mesurer.

## Mesures — lecture directe
| Charge (mêmes sources et paramètres) | NORMAL CPU | ECO CPU | LO-FI CPU |
|---|---:|---:|---:|
| 1 lecteur, 4 grains | 57.7 ns/frame (0.28 %) | 55.2 ns/frame (0.26 %) | 86.7 ns/frame (0.42 %) |
| 4 lecteurs, 16 grains | 270.1 ns/frame (1.30 %) | 260.4 ns/frame (1.25 %) | 334.1 ns/frame (1.60 %) |
| 8 lecteurs, 32 grains | 497.9 ns/frame (2.39 %) | 494.1 ns/frame (2.37 %) | 541.2 ns/frame (2.60 %) |
| 4 voix WEST Grain | 426.0 ns/frame (2.04 %) | 458.0 ns/frame (2.20 %) | 406.0 ns/frame (1.95 %) |
| 4 voix WEST FM (8 lecteurs) | 761.8 ns/frame (3.66 %) | 738.7 ns/frame (3.55 %) | 773.5 ns/frame (3.71 %) |

Les pourcentages désignent le temps CPU d'un seul cœur hôte par seconde de son, pas la charge du FM-1. ECO direct ne montre pas de surcoût systématique vs NORMAL, LO-FI parfois plus coûteux : réduire les Hz du stockage ne réduit pas le nombre de grains calculés à 48 kHz. Les plages min/max se recouvrent ; les médianes ne départagent pas définitivement les formats. Comparaison à 4 lecteurs :

| Profil | direct | native16 | expand48 |
|---|---:|---:|---:|
| ECO | 260.4 ns/frame | 225.4 ns/frame | 260.9 ns/frame |
| LOFI | 334.1 ns/frame | 241.0 ns/frame | 258.2 ns/frame |

Le décodage natif apporte une diminution médiane dans ce cas, pas un bénéfice garanti sur cible. Le précalcul 48k ne garantit pas de gain CPU par rapport à direct. Aucun décodage intégral au démarrage en direct. Préparation hors audio (CPU hôte médiane, buffer déjà alloué) : ECO natif 260 µs, ECO expand48 1603 µs ; LO-FI natif 130 µs, LO-FI expand48 2234 µs.

### Pointes temporelles
- NORMAL direct WEST FM4 : p95 168.1 µs, maximum 2013.6 µs, 0/5625 blocs hors enveloppe temporelle hôte.
- ECO direct WEST FM4 : p95 179.3 µs, maximum 4127.6 µs, 2/5625 blocs hors enveloppe temporelle hôte.
- LOFI direct WEST FM4 : p95 155.0 µs, maximum 100527.9 µs, 2/5625 blocs hors enveloppe temporelle hôte.
Tous scénarios et stratégies : 89/225000 blocs mesurés dépassent 2666,67 µs. Ne pas annoncer zéro underrun : les délais sont des mesures hôte (scheduler compris), pas des interruptions audio effectivement observées dans un callback. Le pire essai doit être analysé sur cible.

## Mémoire — même prise de 6 secondes, quatre lecteurs

| Stratégie | Source compressée ou PCM | Copie de lecture | Source + copie | Total compté (4 lecteurs) |
|---|---:|---:|---:|---:|
| NORMAL direct | 576 000 o | 0 o | 576 000 o | 576 824 o |
| ECO direct | 192 000 o | 0 o | 192 000 o | 192 824 o |
| ECO native16 | 192 000 o | 384 000 o | 576 000 o | 576 824 o |
| ECO expand48 | 192 000 o | 576 000 o | 768 000 o | 768 824 o |
| LOFI direct | 96 000 o | 0 o | 96 000 o | 96 824 o |
| LOFI native16 | 96 000 o | 192 000 o | 288 000 o | 288 824 o |
| LOFI expand48 | 96 000 o | 576 000 o | 672 000 o | 672 824 o |

Direct : 576/192/96 Ko de source, soit −66,7 % et −83,3 % en ECO/LO-FI, hors en-tête et petits états. Gain réel si la source est conservée et lue dans la réserve RAM, et que ses données restent accessibles en compression. Pour 4 lecteurs : état granulaire 4×72 = 288 octets, scratch float 512, descriptor 24 = 824 o hôte. 8 lecteurs = 1112 o. WEST : 576 octets par voix et 104 octets par jeu de paramètres, état de 2 lecteurs inclus dans la voix, scratch 768, descriptor 24 → 3512 octets pour 4 voix. Sur cible l'ABI est différente ; ne pas compter les voix WEST deux fois. LUT commune existante 512 o, aucun ajout de LUT par voix. Le 6 s PCM16 NORMAL n'est pas forcément stockable intégralement sur le FM-1 ; le gain relatif ne donne pas une capacité réelle.

## Recette et décision proposée
**Conserver la source compacte et la lire directement** via port partagé, sans pré-décompresser à 48 kHz ni recopier par voix ; éventuel petit cache local à mesurer sur cible si la latence flash est trop élevée. La phase de lecture est ajustée au rate source ; moteur à fréquence native existante (48 kHz sur banc, 44,1 kHz cible documentée à vérifier avec SDK et versions exactes). Pas de changement automatique d'horloge. Toute copie décodée complète conserve un coût de mémoire, et la conversion n'ajoute pas les aigus perdus. Baisser le rate de stockage reste indépendant de la dépense CPU de la synthèse, du LO-FI artistique et de l'AUTO COMP. Pas de validation des paliers, des codecs en production ou des profils sonores de lecture. L'ancien banc de coloration Tone/Drive/Comp n'est pas inclus dans cette mesure.

Reproduire dans garage/east-west-emu/pcm-granular :

    python3 ../pcm-profile-listen/build_bench.py --bank ../pcm-compact --out /tmp/zulu-profiles --report /tmp/zulu-profile-summary.json
    python3 run.py --payloads /tmp/zulu-profiles --out /tmp/zulu-grain-bench
    python3 run.py --payloads /tmp/zulu-profiles --out /tmp/zulu-grain-san --sanitize

Payloads d'origine vérifiés strictement : si version des dépendances Python et rééchantillonnage changent les empreintes, retrouver les payloads d'origine plutôt que remplacer silencieusement les sources. run.py vérifie les 6 donneurs/blobs et 3 payloads, génère la seule adaptation dans le répertoire de résultats. L'exécution du banc C nécessite GCC, libm et Python standard. Pas de modification des fichiers de donneur. Les logs et CSV des rotations sont archivés sous results/. ASan/UBSan PASS (LSan désactivé comme banc précédent, environnement ptrace) ; déterminisme, finitude, non-silence, absence d'échantillons hors pleine échelle et égalité direct vs native contrôlés. Les temps sous sanitizer ne sont pas utilisés. Pas de jugement d'écoute subjective du grain.

Prochaine recette : retrouver sources 0195/0036 + chaîne fm1-emu, mesurer à l'horloge réelle 44,1/48 kHz avec cycles cible (profil CPU/maximum callback, capture + FX/BIM/voix, accès flash/cache, SRAM map et pic de transition), vrais audios utilisateur et différents pitchs, tailles/densités de grains, reverse et FM, vérifier aliasing notamment pitch élevé. Valider sur Redmi la lecture et le passage de profil avec un APK identifié (non produit), puis FM-1 réel avec accord utilisateur. Ne pas limiter les voix ni modifier les moteurs sans preuve et validation. Aucun test matériel réalisé.
