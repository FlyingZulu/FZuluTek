# EAST • indications pour le responsable Audio Clean après R06

23 décembre 2026 • Recommandations de banc uniquement. Aucune modification du moteur EAST.

## Décision de départ

Conserver C Deep comme maître sonore, H témoin et V comme référence candidate de performance. Rejouer Fused en contre-épreuve indépendante. Dans le long strict R05, Fused gagne 286 ticks au join et 195 sur le callback, mais la réserve passe de 4352 à 4096 trames et le maximum occupé par REC augmente. Un join plus court ne suffit donc pas à valider le changement.

## Actualisation R06 • priorité pour la suite

Les [résultats longs R06](https://github.com/FlyingZulu/Atelier-zulu/blob/59598b904fbae07d7ca3f5ee61d7c19ec77dc820/garage/audio-clean-r06-service/proofs/long.csv) confirment les refus. Réutiliser les 48 essais existants comme historique. Ne relancer la matrice complète que pour un nouveau candidat. Corriger d’abord l’appariement de fin de banc des quatre paires courtes et des quatre paires JIT exclues. Conserver les rapports initiaux.

| Phase à 240 ms | WARN V | WARN Fused | Réserve V → Fused en trames |
|---|---:|---:|---:|
| 900 | 28 | 22 | 1280 → 1792 |
| 1337 | 6 | 11 | 1536 → 1536 |
| 2100 | 24 | 14 | 1280 → 1536 |

Commencer par 1337/240 pour isoler la hausse des alertes à minimum identique, puis 900/180 pour surveiller REC (33792 → 34816 octets). Comparer la durée et le nombre des passages sous garde par flux. Les pics worker augmentent dans les six stricts. La trace de 1008 octets inverse le classement à 900/180. Réduire les sondes à un seul événement par image si nécessaire. Mesurer le retard avant la première tentative de service et le crédit disponible à cet instant avant de modifier le worker. C'est l'hypothèse commune à tester issue de WEST R45. La cause ne se transpose pas automatiquement.

## Protocole pour le prochain candidat dans le Garage EAST

1. Épingler sources, SDK, fréquence, taille du bloc, jeu d'événements et durée en **blocs terminés**. Refuser les paires 1928/1927 de R05 pour les comparaisons exactes. Produire V et Fused avec le même compilateur et les mêmes options, sans fast-math.
2. Croiser 180 et 240 ms avec 900, 1337 et 2100 ms pour chaque variante. Rejouer les témoins identiques au même arrêt. Conserver les fenêtres défavorables. Ne jamais utiliser la phase pour décider quel flux servir.
3. En copie de diagnostic seulement, relever le crédit de chaque lecteur, la place libre REC et la réserve SRC avant coupure puis au premier service. Utiliser les octets par trame et les débits réels d'EAST. Distinguer une tentative sans transfert et la publication du curseur après copie. Chronométrer la première et la dernière publication de chaque reprise. Vérifier également l'intervalle jusqu'à la recharge suivante.
4. Séparer temps écoulé et temps passé dans le rendu audio. Un changement de génération prouve qu'un bloc a avancé, sans chiffrer à lui seul la durée de l'interruption. Relever séparément SRC, LCD, soumission, wait et join. Garder wait, barrières, CRC, délais, gardes, tailles et priorités d'origine. Aucune allocation ou nouvelle attente dans le callback.
5. Pour chaque paire sans sonde vérifier PCM, états, nombre de tâches, lecture, REC, SRC, erreurs et délais. Refuser si WARN, CRIT, perte, anomalie d'identité ou dégradation d'un pic, de la réserve minimale, du niveau maximal REC, de la pile, du verrou ou de la cadence écran et commandes. Rejouer le long 64 s strict et le contrôle JIT sur le même binaire si les courts passent.
6. Préserver Ladder Deep et Paléo en LP, BP, HP et Notch. Comparer les références sonores à paramètres et événements identiques. Ne pas importer les constantes de WEST, son ordonnanceur, FLY R21 ou le gestionnaire DSP pendant cet essai. Après qualification isolée seulement, vérifier les vrais ports, le retour wet, REC, USB, ACK écran et piles des deux cœurs sur FM-1.

## Format de restitution

Une ligne par image et par reprise, avec les unités, les empreintes des sources, les compteurs d'erreur et le motif de refus. Indiquer « inconnu » pour les mesures manquantes. Publier les résultats contradictoires dans le Registre.

- [R05 CPU2](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-22-east-audio-clean-r05-cpu2.md)
- [R06 services](https://github.com/FlyingZulu/Registre/blob/main/interventions/2026-12-22-east-audio-clean-r06-services.md)

## Contrôle prioritaire avant le premier transfert

Sur une image diagnostique WEST distincte, la piste 0 a perdu 44 blocs de 256 trames entre le premier refus et la première possibilité de service observée. Le crédit est passé de 13056 à 1792 trames avant tout transfert. Sur les deux fenêtres complètes précédentes il restait 2304 trames après 42 blocs. Relever sur EAST, par flux, le crédit initial, le premier refus, la fin théorique de coupure, la première tentative de reprise et les blocs réellement consommés. Rapprocher la variation du crédit du nombre de blocs en tenant compte du SRC et des transferts intermédiaires. Si la garde est franchie avant toute possibilité de reprise, isoler les délais de scrutation et la disponibilité média avant de retoucher les quanta. Ne pas déduire une lenteur USB d'un banc mémoire.
