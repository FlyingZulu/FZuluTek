# Zulu Storage BOOST R06 — quantum candidat et stress de planification
Base R05 2b977d849124e2a1e1b99be25118e45bcbef65fb (R04 natif a67a9355). 20 décembre 2026. **Exécuteur toujours offline (502), aucune compilation C ni test FatFs, USB, DSP ou appareil.** Le code C est candidat isolé, non raccordé; modèle JavaScript distinct réellement exécuté en outil de calcul, pas mesure de performance. Aucun changement de R04/R05, propriétaires audio, UI, APK ou firmware.
## Code préparé
quantum.h : planification bornée, 4K max, géométrie certifiée par futur appelant, taille/offset alignés pour variant reader, writer attend quantum complet et refuse dernier secteur partiel avant STOP; refuse tailles invalides/somme débordante, aucune E/S, allocation, mutex. 0 signifie pas de quantum aligné admissible, pas choix automatique de profil ni silence. Ancien WAV 44 octets et taille non multiple secteur restent sur chemin historique qualifié séparément, sans conversion. Ne pas appeler avec géométrie supposée ou écrire FIL. test_quantum.c : 1524 cas grille + 12 ciblés prévus (non exécutés). Rejeu à venir: cc -std=c99 -Wall -Wextra -Werror -O2 test_quantum.c -o test_quantum && ./test_quantum, puis Os/sanitizers et natif. Aucun code C n'a été testé ici.
## Modèle de planification
model.mjs, results.json. R04 : 4K staging et rings 16KiB par flux (inchangés), 44,1k, callbacks 256 frames, mono source bouclée 70144B, capture stéréo, région data +512. Préremplissage idéal (hors coût), arbitre temps restant avant vide/plein, égalités tournantes, accès sérialisés, read publié et record consommé seulement après opération, callback s'exécute pendant E/S. Fixe poursuit la même page au retour boucle, frontière s'arrête puis réarbitre. Cas alignés exclusivement. Coût synthétique data 600us/commande+500us/secteur (R04, pas mesure réelle) + surcharge arbitraire par opération 0–4ms ; pics synthétiques 30/90ms tous les 100 jobs. Arrêt au premier fault (sticky), aucune reprise ni publication simulée. Ne simule pas PCM, FAT, sync/close, seek, disque fragmenté, IRQ, CPU, écran, ordonnanceur réel, coûts des callbacks, perte média ou démarrage réel. Le scénario R04 réel modélisé upstream à 4 pistes a échoué et n'est PAS reproduit par ce modèle à surcharge zéro. Pas de calibration pour inventer les timings réels.
1576 assertions JS (1524 cas grille, 4 ciblés, 48 invariants scénarios), 48 scénarios 41 PASS / 7 FAIL attendus de stress. Correction du simulateur avant résultats conservés : réarbitrer immédiatement après fin E/S, ne pas sauter directement au prochain callback; pas prétendre avoir testé C. 
| Mode | Surcoût synthétique ms/job | Statut 4 mono + REC 60s | Min lecteur B | Max REC B |
|---|---:|---|---:|---:|
| fixed | 0 | PASS | 10240 | 5120 |
| fixed | 0.5 | PASS | 9216 | 5120 |
| fixed | 1 | PASS | 9216 | 5120 |
| fixed | 2 | PASS | 8704 | 6144 |
| fixed | 3 | FAIL overflow | 512 | 16384 |
| fixed | 4 | FAIL overflow | 0 | 16384 |
| boundary | 0 | PASS | 10752 | 5632 |
| boundary | 0.5 | PASS | 10240 | 5632 |
| boundary | 1 | PASS | 10240 | 5632 |
| boundary | 2 | PASS | 9216 | 5632 |
| boundary | 3 | PASS | 7168 | 6656 |
| boundary | 4 | FAIL empty | 0 | 15872 |
À 3ms/job fixe overflow après 2,188s, frontière atteint les 60s sans fault modèle. À 4ms les deux échouent. 500us + pic 30ms tous les 100 jobs : 4 mono deux profils passent, min lecteur 6144/6656B, max REC 11264/10752B. Pic 90ms : 2 et 4 mono échouent tous, même frontière. 10min à 500us 2/4 mono et deux profils passent **modèle seulement**. Quantums, volume et taux audio inchangés ; aucune garantie de temps réel. Stress supérieur = test négatif à préserver, pas motif pour baisser automatiquement qualité ou couper FX.
## Raccord témoin suivant, sans nouvelle RAM PCM
Après retour exécuteur et lecture SDK exact, vérifier cluster par API FatFs/version et établir secteur physique, refuser si inconnu. Implémenter choix compile-time candidat OFF par défaut dans dossier neuf, start() préremplit en octets, plan quantum complet au worker, read_exact puis ring_write, drain idem ring_copy avant f_write puis consomme uniquement en succès; rollback/loss sticky si read/write/seek échoue. Fin avant retour boucle : vérifier offset, f_lseek hors ISR, ne jamais publier une page partielle en erreur. STOP écrit tail puis header/sync/close/rename selon R04; variante préallocation B séparée après validation. Conserver références au bit près, comparaison 1/2/4 mono R04 timing actif, 60s puis 10min, fragmentation et retrait/full. Mesurer max tick, marges de tampons, xrun, CPU/IRQ, RAM sections, charge écran, preuves PCM. 
## Budget par BLOK — préparation, aucun plafond chiffré produit imposé
Les quotas doivent être établis sur assemblage réel et simultané, pas addition de p99 hôte ou pourcentages de microbancs. Ressources séparées : cycles max callback par cadence/bloc, SRAM ramtext/data+bss/pool et réserves, stockage temps de service et plus long blocage, capacité locale/quota fichier, nombre de voix/FX/streams, pics de transport, queues. Réserver marge système/IRQ/UI et espace pour transitions sans allocation pendant rendu. Mesurer charge des combinaisons pires (WEST + Tools + Pedalboard + POW! + Looper + BOOST), deux scènes Bribri si morph; pas de propagation des profils des autres moteurs. Définitions owner/port inconnues = non admissibles; R04 115KiB témoin n'établit pas RAM disponible de WEST.
| BLOK | Limites à mesurer sur propriétaire réel, non fixées ici |
|---|---|
| EAST/WEST | voix, modulations, synthèse et lecteurs, cycles max, état et buffers, note/transport |
| Tools | traitements actifs, cadence LFO et calcul, états, modulations combinées |
| Pedalboard | effets simultanés validés, RAM delay, retour/queues, transitions, limiteur auto intact |
| POW! | instances/voix réelles, pics de déclenchement simultanés, état; propriétaire à retrouver |
| Looper | pistes mono/stéréo, débit lecture/écriture, ring, resampling, sends et cues |
| BOOST | débit/service maximal par fenêtre et marge de plus long blocage, staging+ring, fichiers partiels; ne pas mélanger RAM et DSP |
| Bribri MK2 | caps distincts selon Redmi réel, Looper/Sample/Vinyle/Grain, prefetch A/B, queues, stockage interne/SAF, callback max, chauffe et xruns |
Politique proposée à valider : admission avant activation/recall, réservations en dehors rendu, ne pas accepter nouvelle charge si limites inconnues ou insuffisantes; maintenir session déjà audible et signaler refus, aucune réduction automatique. Défaut média en cours : protection R04 sticky, pas de publication de WAV incomplète. Aucun choix de valeur ou de répartition de quotas finale. Bribri doit garder Direct In 4s/FIR/Grain R02 historique, KIT morph exclusif, cache fenêtre/halo distinct du ring séquentiel. APK réelle non retrouvée, pas de substitution Web.
