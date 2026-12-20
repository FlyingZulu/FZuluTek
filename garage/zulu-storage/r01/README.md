# Zulu Storage R01 — banc indépendant
20 décembre 2026 · Feu vert : « Rassemblé tout ce qui est utile et go ». Puis proposition du pilote : mode BOOST EAST/WEST.
**Étude + banc hôte, pas de firmware, pas de port Zulu actif, pas d'APK, pas de flash, aucune validation matérielle.**
Base R39 c81270c2a40345b74423cc855ab919f728b98e5f. Les sons, corrections, refus numériques et ports existants restent intacts.

## Découverte et stratégie
- Premier candidat pour étude de portage : fm1-base / felucca-bsp, API stockage commune USB/m-card, FatFs, lecture/écriture et lecture par blocs. Pas de remplacement de plateforme Zulu avant audit de compatibilité Pi32v2, BSP, USB/radio, SRAM, linker, flash, pilotes LCD/audio, toolchain, licences.
- fm1-usb-stick : alternative lecture seule plus petite, MIT + patches MPL-2.0. Pas de sauvegarde avec cette seule brique.
- Flutter : référence expérimentale pour streaming, ordonnancement par pages, accès inverse, caches, dubs, préservation masters, récupération après retrait. Le firmware GPL-3.0 n'est pas incorporé ; ne pas recopier le moteur. Son enregistrement live est annoncé mais pas livré dans la bêta examinée.
- SAMPLA : validation déclarée de chargement/sauvegarde/streaming, limite 4 flux ; prévoir tests indépendants. SiZhu : preuve rapportée de lecture MIDI. m-card : extension microSD interne CC0, partage du SPI LCD ; vérifier montage et tests avant commande/modification.
- USB host et USB device incompatibles simultanément sur le port unique. Le FM-1 n'alimente pas la clé ; adaptateur OTG alimenté compatible. Retour au mode device au démarrage recommandé pour la récupération. MIDI TRS ou Bluetooth à qualifier en stockage ; aucune promesse de simultanéité. microSD interne pourrait préserver USB device, à valider sur matériel.
- Ne pas modifier automatiquement les masters, ni réduire la cadence, durée ou stéréo ; conserver séparation bibliothèque/prises et profil qualité optimale.

## BOOST — proposition du pilote, conception à confirmer
Mode NORMAL sans stockage et sans modification comportementale des références. Mode BOOST = ressources de stockage étendu sur support monté et qualifié, pas d'overclocking, pas de RAM magique. Même moteur, qualité, identifiants, rappel KIT/SNAP.
Candidats : lecture de longues boucles et pistes backing ; chargement à la demande de banques PCM, BIM!, bibliothèque commune ; enregistrement Master vers nouveau WAV ; séquences MIDI depuis support ; resampling hors callback ; Grain uniquement avec cache aléatoire testé, pas promesse d'un streaming naïf.
États proposés (pas d'UI/ports créés) : NORMAL, montage/test BOOST, BOOST disponible, support manquant/erreur, retour NORMAL explicite. Admission à la demande, pas de dégradation silencieuse ; avertir avant dépassement ; perte du support arrête/fade les flux concernés sans stopper les synthés internes si vérifié ; jamais écriture sur masters. Sauvetage partiel et récupération à développer ; aucune promesse d'atomicité FAT.
Deux usages à préserver : autonome clé USB ; Fusion via USB device (stockage téléphone). Option m-card interne à qualifier pour Fusion + stockage local. Pas de choix de menu/potard ni de nouveau geste décidé. Pas de substitution automatique au Looper de Bruit!Bruit!.

## Banc reproductible (Python 3 standard)
`python3 bench.py` produit measurements.csv et summary.json. Modèle à événements déterministe : PCM16, blocs 256 trames à 44,1/48k, commandes 4 Kio sérialisées, cache prérempli, lecture en vitesse 1, 1/2/4 flux mono/stéréo, écriture 0/1/2 canaux, trois profondeurs 8/16/32 Kio, 3 profils, blocage périodique 0/40/100ms, 10 s par cas. Débit effectif Flutter stage1 (440/437 Kio/s) et stage2 (686/717 Kio/s) rapportés sur UN support ; profil lent arbitraire (200/180) pour stress. Ces valeurs ne sont pas mesurées par Zulu. Bus idéal et ordonnanceur abstrait, pas USB/FAT réel. Aucun test de qualité sonore, ni coût DSP/CPU mesuré, ni allocation cible, ni latence de seek/reverse, charge écran, MIDI, FS, flush, fragmentation ou contention IRQ modélisée. Les tampons sont un minimum de payload, hors overhead FAT, DMA, SDK, moteurs, piles, mixer. Le dernier backlog non perdu n'est pas une preuve de finalisation durable.
Résultats : 972 cas, 393 PASS_MODEL / 579 FAIL_MODEL = pas de manque de données/perte dans le modèle fini ou manque/perte observé, **pas d'admission physique**. 48k, 16 Kio/flux, stage2 :
| Flux | Enreg. | Charge bus idéale | Cache | Blocage 40ms | Résultat |
|---|---|---:|---:|---:|---|
| 4 mono | aucun | 54,66% | 64 Kio | 0 underrun | PASS_MODEL |
| 4 mono | stéréo | 80,82% | 80 Kio | 0 underrun, 0 octet perdu | PASS_MODEL |
| 4 stéréo | aucun | 109,33% | 64 Kio | 846 blocs manquants | FAIL_MODEL |
| 4 stéréo | stéréo | 135,48% | 80 Kio | 1925 blocs manquants, 748544 octets perdus | FAIL_MODEL |
PAS de réduction de qualité automatique en cas d'échec. Ne pas additionner naïvement les pourcentages DSP R39 et de bus : ressources distinctes, interruptions à mesurer. R39 65716/475136 B diagnostic seulement ; staging d'un extrait PCM16 mono 6s à 48k nécessite 576000 B.
Test réel sur système de fichiers POSIX : WAV mono PCM16 288137 trames générées, copie en 2048 trames bit-identique, source inchangée, 2 refus d'écrasement, interruption simulée conserve .partial et n'expose pas de WAV final. Ce test n'est ni un driver ni une garantie FAT/USB. Les fichiers sont des fixtures temporaires synthétiques, pas des masters.

## Recette R02 (à réaliser après qualification du socle)
1. Identifier révisions FM-1, références firmware, backup et voie retour USB device ; n'effectuer aucun flash sans feu vert distinct.
2. Exécuter tests C authentiques upstream avec toolchain vérifiée ; consigner provenance, licences, ABI et coûts statiques, version BSP épinglée, RAM DMA et flash.
3. Émulateur : monter image FAT32, lire noms longs et dossiers, refuser formats incompatibles, vérifier contenu par SHA256. Pas d'USB réel supposé.
4. Appareil : clé FAT32 sacrifiable + OTG Y alimenté ; multi-clés, lecteur SD, démarrage device, montage/éjection, comparaison CRC/hash.
5. Mesurer débit et distribution de latence lecture/écriture 512B/4K/16K, stalls extrêmes, IRQ/audio deadlines, mémoire réellement disponible, charge écran.
6. Rejouer 1/2/4 flux puis capture stéréo, avec moteur réel EAST puis WEST et FX sélectionnés dans R39 ; identique en NORMAL, aucun abandon automatique des correctifs.
7. Transport PLAY/STOP, rappel KIT/SNAP, changement, nudge et loop/gated, seek, reverse, overdub, Grain ; fichiers courts/longs/fragmentés ; aucune nouvelle affectation tant que ports réels non authentifiés.
8. STOP/rappel/retrait clé en lecture/écriture, disque plein, coupure, restauration ; vérifier synthé continue, sortie anti-clic, source immuable, écritures partielles récupérables, retour mode USB device. Ne pas faire ces tests sur une clé contenant les originaux.
9. Fusion USB et mode autonome, MIDI TRS puis BLE ; stockage interne m-card et USB device à qualifier séparément.
10. Recette Redmi/FM-1 et écoutes A/B ; consigner résultats et appliquer feu vert avant tout raccord au firmware.
Les ressources externes sont référencées dans SOURCES.json, non vendored ; le banc est original. 
