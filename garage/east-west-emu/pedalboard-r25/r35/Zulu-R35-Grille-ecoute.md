# Zulu R35 — grille d'écoute A/B des 23 pédales FM-1
Les trois exclusivités Bruit!Bruit! (Shimmer, Tape Delay et Retour) ne font pas partie de cette sélection.
Chaque fichier commence par 8 s de WEST sans pédale + 1 s de silence. **A = R33 NORMAL (référence historique)** ; **B = R34 C simple précision expérimental (profil FM1)**, ou vrai noyau C R33 FM1 pour Freeverb/ECHO. Tous les réglages de banc sont 60/60/60/60, mode 0, BPM 120. Aucun changement de preset produit.
Les mêmes quatre extraits R25 authentifiés (FM corrigée, Fold N2, Modal F N2, FM profonde sans correction) sont montés et dupliqués en stéréo, résamplés 44,1 kHz. Tous les extraits ont le même gain de lecture. Pas de compression, limiteur, égalisation ni normalisation par pédale; fondu de montage final 25 ms et 1 s de silence. Les mesures sont faites avant ce montage. Réverbérations longues : audition de 8 s, pas test des queues jusqu'à extinction.
Les références NORMAL et FM1 sont bit-identiques pour 22 pédales sur ce seul réglage/phrase; Freeverb diffère par son historique en int16 (FM1). Le C double R34 est fidèle à FM1 sur ce corpus, mais non admissible temps réel dans le SDK. Les variantes B rejetées antérieurement ne doivent pas être activées même si elles paraissent agradables. L'écoute sera le premier tri, pas une validation physique.
## Choix
Pour chaque pédale : garder le caractère A ? B aussi bon ? préférence A/B, ou réserver à Bruit!Bruit! ? Si A est bon mais B non, optimiser plutôt que supprimer automatiquement.
S = variante simple précision candidate R34 sur tous les essais antérieurs et sur cette phrase; R = C R33 testé isolément; X = variante float précédemment refusée, malgré éventuel passage sur cette phrase. ☑ sur cette phrase = écart B vs profil FM1 sous seuil R34 (max 1 unité PCM16, RMS 0,1 unité), pas d'acceptation subjective.

### 01-Saturations
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| Overdrive | 0:09 | 0:18 | X | non | |
| RAT | 0:27 | 0:36 | S | oui | |
| Fuzz | 0:45 | 0:54 | S | oui | |
| MOJO | 1:03 | 1:12 | X | oui | |

### 02-Modulations
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| Chorus | 0:09 | 0:18 | X | non | |
| Flanger | 0:27 | 0:36 | X | non | |
| Tremolo | 0:45 | 0:54 | X | non | |
| Auto-Pan | 1:03 | 1:12 | X | non | |

### 03-Delais
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| BBD | 0:09 | 0:18 | X | non | |
| Tempo Delay | 0:27 | 0:36 | S | oui | |
| Ping-Pong | 0:45 | 0:54 | X | oui | |
| ECHO | 1:03 | 1:12 | R | oui | |

### 04-Reverbes
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| Freeverb | 0:09 | 0:18 | R | oui | |
| Plate | 0:27 | 0:36 | S | oui | |
| Black | 0:45 | 0:54 | S | oui | |
| Gate (réverbération) | 1:03 | 1:12 | X | non | |
| Espace | 1:21 | 1:30 | S | oui | |

### 05-LoFi
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| Bitcrusher | 0:09 | 0:18 | X | non | |
| Decimator | 0:27 | 0:36 | X | non | |

### 06-Textures
| Pédale | A référence | B FM1 | Statut | Seuil phrase | Votre choix |
|---|---:|---:|:---:|:---:|---|
| Feed | 0:09 | 0:18 | X | oui | |
| Matière | 0:27 | 0:36 | X | non | |
| Multibande | 0:45 | 0:54 | X | non | |
| Pulse | 1:03 | 1:12 | S | oui | |

## Limites
Mesures et rendus hôte, pas audio issu du silicium FM-1. Ni automation, ni rappel, STOP, bypass, rack complet, protections ou Redmi exécutés. R34 comporte sept demi-tampons non servis sur le banc global précédent. Les 23 restent candidates. Aucun master ou moteur n'a été changé.
