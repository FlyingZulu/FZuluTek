# Garage EAST / WEST — écoute NORMAL / ECO / LO-FI
17 décembre 2026 · banc **hôte isolé**, profils candidats : aucune modification des moteurs, du firmware, des gestes ou de la façade. Aucun choix de paramètres production validé.

## Même prise, trois formats
Prise de test originale de 6 s (4 mesures à 160 BPM), mono, référence 48 kHz PCM16. Caisse claire, kick, hats, basse et accord : percussions synthétiques déterministes et cycles w13 / w8 de la banque commune [compact v1](../pcm-compact/README.md), blob C exact e170af4ca545ff0639c55be16d73e219a16e66d6. Pas une prise de Flying Zulu, pas un rendu des versions EAST 0195/WEST 0036 ni une reproduction de moteur. Les trois profils dérivent du même PCM16 (empreinte dans summary.json, normal bit-exact). Il s'agit de formats fixes choisis pour l'écoute comparative, **pas** de simulation des paliers de compression automatiques 6/12 s. Ne pas les déployer tels quels.

| Profil candidat | Débit de stockage | Payload mesuré | Gain vs NORMAL | Buffer PCM16 natif si complètement décompressé |
| --- | --- | ---: | ---: | ---: |
| NORMAL | 48 kHz · PCM16 mono | 576 000 o | 0 % | 576 000 o |
| ECO | 32 kHz · compandé 8 bits mono (μ=255) | 192 000 o | 66,7 % | 384 000 o |
| LO-FI | 16 kHz · compandé 8 bits mono (μ=255) | 96 000 o | 83,3 % | 192 000 o |

Les 3 conteneurs ZPCM du banc ajoutent chacun 16 o (vérifiés, voir hashes du résumé). 6/18/36 s théoriques pour une réserve de **576 000 o de données stockées uniquement** ; ce n'est pas une mesure de capacité du FM-1. Ni le code, ni les index de KIT, ni les FX, ni la RAM de transition de codec ou de cache ne sont comptés. Ne pas confondre octets flash/stockage/capture et RAM de lecture. Les WAV de comparaison à 48 kHz ne sont pas les données stockées des profils.

### Coloration en lecture, indépendante du stockage
- NORMAL : aucun traitement de couleur, PCM de référence.
- ECO : passe-bas 8 kHz mélangé à 19%, drive tanh ×1,25, compresseur dynamique causal 1,5:1 seuil −16 dBFS, attaque 12 ms, relâche 115 ms.
- LO-FI : passe-bas 4,2 kHz mélangé à 27%, drive tanh ×1,9, compresseur 2:1, seuil −17 dBFS, attaque 9 ms, relâche 105 ms.
- Avant réduction de fréquence : filtre polyphase anti-repliement, à qualifier séparément sur cible. Le son retraité ne remplace jamais le payload encodé. Les paramètres ci-dessus sont des choix d'essai, pas des valeurs validées, ni un DSP implanté.
- Aucun FX spatial/reverb/BBD ni synthèse polyphonique en concurrence dans cette première mesure : isoler le stockage et le traitement de lecture, évaluer leur coût séparément ensuite. Comparaison raw à volume égal via gain RMS, désactivable ; RMS n'est pas une mesure perceptuelle complète de loudness. Ne pas attribuer directement les chronos NumPy/hôte au processeur du FM-1.

## Reproduire
Python 3 + NumPy + SciPy. Générateur et lecteur indépendant, aucun fichier de la banque modifié :
```sh
cd garage/east-west-emu/pcm-profile-listen
python3 build_bench.py --bank ../pcm-compact --out /tmp/zulu-profiles --report /tmp/profiles-report.json
cp index.html /tmp/zulu-profiles/
# Ouvrir via un serveur HTTP local de développement autorisé (pas file:// : fetch WebAudio).
```
Le dossier de sortie contient 3 payloads témoins .zpcm, 5 WAV (NORMAL brut, ECO brut/coloré, LO-FI brut/coloré), results.json et le lecteur une fois copié. Tous les WAV mono PCM16 48 kHz et 288000 frames. [Résumé des mesures et SHA256](summary.json). Les 5 crêtes sont < 0,83 FS ; les données sont finies, PCM normal identique. SNR des systèmes de stockage + conversion par rapport à la source : ECO 19,23 dB, LO-FI 15,91 dB (statistique de signal, pas un verdict musical).
Le lecteur WebAudio charge cinq pistes synchronisées, n'en auditionne qu'une avec un court fondu de commutation (~25 ms). Le sélecteur Couleur alterne décodé brut et traitement, et Niveau égalisé applique les gains RMS calculés sans normaliser les payloads. Écoute humaine et appareil physique restent à faire.

## Recette
1. Écouter NORMAL, ECO, LO-FI en cours de lecture au même instant, Niveau égalisé activé ; désactiver Couleur pour isoler l'effet du codec/rate ; réactiver et écouter attaque, kick, basse, accords, hats, bruit, caractère vintage. Noter préférence et défauts ; ne pas corriger le moteur NORMAL pour faire correspondre le banc.
2. Contrôler les durées, octets encodés, mémoire décodée et signal. Mesurer ensuite vrais PCM maîtres, capture looper utilisateur, réverse/grain, FM, notes tenues ; examiner d'autres profils ECO 24/32kHz, LO-FI 16/24kHz et codecs, et comparer avec 12 bits/ADPCM si demandé.
3. Développer une brique C seulement après validation sonore ; mesurer taille code/données, temps codec, CPU, peak RAM (ancienne + nouvelle source, écriture/transition), polyphonie, FX, underruns, budget FM-1. Quantification non destructive, auto-comp 6/12 (NORMAL ON/OFF, ECO forcé, LO-FI à calibrer), sac rouge, durée audio restante, compression manuelle définitive restent les contrats de la [fiche précédente](../pcm-compression/README.md).
4. Recette fm1-emu puis Redmi et appareil physique, identifier versions exactes, pas de flash sans accord.

Vérification hôte : assertions du script (durée, décodage, normal bit-exact, non-silence/non-clipping), relecture tailles, empreintes SHA256 3 payloads et 5 WAV PASS. Lecteur navigateur local testé : lecture/pause, changement NORMAL → ECO → LO-FI sans réinitialiser le transport, bascule de coloration, rendu et mise à jour des tailles. Une superposition CSS des jauges constatée à la première inspection, corrigée et recontrôlée. Pas de validation d'écoute subjective ni d'appareil Redmi/FM-1.

## Écoute mobile
[Lecteur comparatif hébergé](https://zulu-garage-profils-audio.confidentfield16.chatgpt.site) — Site privé utilisateur, commit Site 691996bdc75be2a2098ab606722377b12408bf71. Le banc GitHub conserve les sources reproductibles et les empreintes des rendus, sans recopier les WAV ni les payloads dans le dépôt. Le navigateur produit le rendu d'écoute, pas une simulation FM-1.
