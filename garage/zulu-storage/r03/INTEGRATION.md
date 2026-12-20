# Préparation admission EAST/WEST — non active
Propriétaires runtime réels à authentifier. Le Registre EW-R22-REPRISE-20261219 rapporte récupération SDK fm1-base 565fafe3fe2f2ea08fd56d0f0aa1bca60e86dd53/BSP 7b77bfbce8e0d185461a79d164c893551492ded1 et JieLi 20260730.1, fm1-live 0.6.0 6aa022580b3f264b58ff60a73896436c0775c5e8, preuve ATEK303 seulement. Aucune base musicale EAST/WEST authentifiée ; ne pas assimiler au SDK plus récent du pilote USB. Vérifier la compatibilité des pins et les changements ABI avant réutilisation, puis compiler le témoin USB isolé. Outils absents de ce workspace, pas de build ni test natif exécuté R03.

## Contrat candidat — pas de faux port
| Rôle | Propriétaire à retrouver | Frontière |
|---|---|---|
| Looper / PCM / Bruiiit! / BIM! | propriétaire audio lecteur et phase | PCM16 LE, mono/stéréo et fréquence explicites ; lecteur séquentiel boucle entière uniquement aujourd'hui. Grain/reverse/seek/pitch-lock/overdub non fournis. |
| Capture Master | vrai propriétaire du bus Master et limiteur | observer le bus audio réel par branche indépendante, conversion explicite si requise ; pas de connexion SO1 de mesure ni mix de fixture. |
| Transport | propriétaire Play/Stop/gates | changement NORMAL/BOOST uniquement quiescent ; STOP ferme capture et lecteurs via main loop et conserve les Note OFF. Politique de rattrapage phase après underrun à choisir avec pilote (R03 pause position source, pas phase maître). |
| USB/media | main loop, état de drive | polling/session + événement vérifié, latch perte, fermeture hors callback, remount explicitement armé. Pas d'I/O en app_render/app_tick/second core. |
| KIT/SNAP | propriétaire persistance et identités | chemin stable + identité/version support à définir ; pas d'activation ou d'édition d'un patch réel. Rappel atomique R22 et K01–X03 à authentifier avant raccord. |
| Mémoire | allocateur/pool linker réel | réserver hors callback, placement DMA main SRAM ; pas de nouvelles allocations au jeu, pas de raccourcis qualité ou durée. |

## Débit utile nécessaire (hors USB/FAT, métadonnées et pertes)
| Profil PCM16 | 44,1 kHz | 48 kHz |
|---|---:|---:|
| 1 mono + REC stéréo | 264600 B/s | 288000 B/s |
| 2 mono + REC stéréo | 352800 B/s | 384000 B/s |
| 4 mono + REC stéréo | 529200 B/s | 576000 B/s |
| 4 stéréo + REC stéréo | 882000 B/s | 960000 B/s |

Ring 16 Kio : mono 185,8/170,7 ms, stéréo 92,9/85,3 ms à 44,1/48k, s'il est plein. Préfill 4 Kio : mono 46,4/42,7 ms ; stéréo 23,2/21,3 ms. Valeurs théoriques, non garanties. Le banc R01 refusait le profil 4 stéréo sur modèle rapide 4K. Ne pas annoncer 4 stéréo physique ; mesurer profils, segmentation, écran et concurrence ; ne pas convertir ni couper automatiquement la qualité. Si ressources insuffisantes, présenter au pilote les options et demander arbitrage.

## Batterie de qualification ordre proposé
1. Authentifier branche/SDK/BSP USB, config et outil Pi32v2 compatibles ; reproduire test amont O1 et expliquer écart.
2. Build témoin indépendant, map/section de SRAM, atomics assembleur et barrières/IRQ, pas de flash sans accord.
3. Rejouer simulateur authentique (usbdrive image/out), rôle NORMAL, perte/reconnexion, refus basculement actif ; garder la distinction host vs CPU JIT vs matériel.
4. Appareil : support FAT32 de test sauvegardé, powered OTG, vérification présence/alimentation, pas de formatage automatique.
5. Mesurer lecture/écriture isolées puis alternées : 44,1/48, mono/stéréo, 1/2/4 pistes ; p50/p99/max des pages, stats stalls, IRQ, bus, échéances audio, RAM complète et durée.
6. Tester sources longues/fragmentées, WAV RIFF avec chunks, cache/CLMT et préallocation si autorisée, volume presque plein.
7. Forcer stall transitoire, retrait en lecture/REC, nouveau média, PART et originals relus, intégrité, sécurité alimentation. Jamais d'écriture sur master d'origine.
8. Écouter candidat fondu vs référence, sur source tonale et transitoire, boucles et capture ; établir politique musicale avant admission (FREE/SYNC, rattrapage/stop).
9. Raccord isolé au vrai Master et Looper/PCM, hors mode identité à l'échantillon avec moteurs et FX autorisés, protection du limiteur, pas de régression notes, transport, écran.
10. Rappels KIT/SNAP/STOP, Undo/Redo et démarrage/repli NORMAL ; perte média pendant jeu et note tenue, aucun faux rappel. Contrôles K01–X03 seulement avec assemblage musical authentique.
11. Comparer ressources EAST et WEST à charge réelle max et vérifier consommation/batterie. Faire valider chaque profil admissible.
12. Décision pilote avant intégration runtime ; mise à jour registre/référence et passation, pas de propagation automatique vers Bribri.
