# Carnet WEST R42 — 22/12/2026
## Récupération
R40 p900/240 ms recompilé ELF/FWSC bit-identiques ; rapport strict identique sauf temps hôte (90 champs). Les 48 fichiers de chaque témoin R37/R38/R39, sources SDK et outils authentifiés. Archive BSP codeload absente : garde archive inchangée, route cache indépendante documentée. Voir PROVENANCE. Le cache privé accélère les reprises mais ne contient aucun firmware à flasher.
## R41 exécuté
Strict 12 s 240 MHz, 1800 blocs, p900/240 :
| Cas | WARN | Réserve min trames | Pic ticks | RAM B | LCD / poll accepté |
|---|---:|---:|---:|---:|---:|
| R40 reproduit |2|2048|111784|262456|524 / 525|
| snapshot |2|2048|111903|262456|539 / 551|
| rearm |3|1792|111909|262456|533 / 535|
| trace seule |2|2048|111806|262508|538 / 560|
Trace : firstwarn valid, bloc 1072, phase 1145 (index lecteur 3), après fin premier blackout 1140. Quatre fenêtres/quatre reprises, aucune manquée/invalide, plus grand délai premier service positif 4ms ; minima crédit brut départ 13056 lecteur et REC (pas nécessairement même fenêtre). Instrumentation +52 B, changements d'agencement : preuve de localisation, pas candidat timing.
## R42 service
Ordonnancement seulement, même maximum de 8 opérations média / 4 SRC ; au moins 2 opportunités SRC ; max média 2048 octets ; garde WARN 2205 trames intacte. Aucune temporisation basée sur phase du blackout. Urgency bit 0 du résultat (quantum secteur multiple), utilisé seulement dans batch ; priming/drain ignorent la valeur. Urgence sur < ou = 2205+512 trames de réserve normalisée, prélevée du snapshot déjà existant, non changement de seuil WARN. Mode urgent8 avance le service média et conserve opportunités SRC (host O2 et UBSan 39 366 chemins chacun, maximum et ordre sans urgence, aucun média après refus). Les autres modes restent indépendants ou explicitement composés dans prepare.py, aucun cumul inter-projet.
| Strict 12 s p900/240 | WARN | Réserve | Pic ticks |
|---|---:|---:|---:|
| front3 / front4 / front5 |1/1/1|2048/2048/2048|111856/111880/111867|
| balanced |15|1792|111858|
| prestrip |3|1792|111835|
| slice1 / slice4 |1/3|2048/2048|111831/111827|
| urgent5 / urgent6 |1/2|2048/1792|111658/111623|
| urgent8 |0|2304|111688|
| urgent8eq256 |3|1792|111775|
| urgent8eq512 |0|2304|111889 (hausse)|
| tie-reader / urgent8tie |1/0|2048/2304|111924/111636|
### Contre-épreuve urgent8 (strict 240 MHz)
| Durée, phase / blackout ms | WARN R40→R42 | Trames min R40→R42 | Pic ticks R40→R42 | LCD / poll R42 | Verdict |
|---|---:|---:|---:|---:|---:|---|
| 12s 900/240 |2→0|2048→2304|111784→111688|541 / 559|PASS local |
| 12s 1337/240 |0→0|2304→2560|111830→111693|539 / 567|PASS local |
| 12s 2100/240 |0→2|2304→1792|111836→111749|547 / 567|REFUS |
| 12s 900/180 |0→0|4864→4352|111817→111650|544 / 556|REFUS réserve |
| 64s 900/240 (nouveau R40 même R39 exact) |17→0|1536→2304|111847→111688|3061 / 3194|PASS local |
| 64s 2100/240 |0→4|2304→1792|111871→111749|3073 / 3208|REFUS |
| 64s 900/180 |0→0|4864→4352|111846→111773|3081 / 3169|REFUS réserve |
RAM statique 262456 B partout hors trace. Budget pic strict 139264 ticks ; 111688 = 80,20 %, marge 27576 ticks. Cela concerne le témoin natif, pas le DSP de WEST propriétaire. RAM ne couvre pas pic heap/réserves matérielles. Les quatre paires strict/JIT longues ont ELF/FWSC et empreintes audio/état identiques ; JIT zero WARN sur les 4 (y compris les deux scénarios strict refusés p2100). Ne jamais prendre JIT comme garde de cadence.
Les essais supplémentaires p2100 : eq256 0 WARN, 2560 trames, 111748 ticks mais régression p900 ; eq512 1 WARN 2048, 111878 ticks ; tie-reader 4 WARN 1536 ; urgent8tie 3 WARN 1792. Aucun candidat commun ne réussit tous les cas testés. Ne faire ni profil par phase ni assemblage opportuniste.
## Non-régression
Rapports : 1800/10240 blocs selon durée, 1024 octets drainés/bloc, 256 SRC consommées/bloc, 279 échantillons FLY/bloc, empreintes FNV r09/r32/r13 dry et audio/r13 position/r14 SRC/r37 audio et état égales aux références indépendantes R37/R38 et R40 correspondants. Aucun bloc vide, mauvais propriétaire, sous-alimentation SRC, erreur garde, erreur/replay job, starvedHalves, ni deadline entière dépassée. Les WARN de réserve restent des échecs même sans hachage divergent. LCD/polls sont comptages, pas ACK visibles ni validation UX. Les empreintes démontrent l'identité des flux instrumentés, pas le vrai mix wet DAC ou une écoute utilisateur. Les modes validés N2, FM profonde sans correction aliasing, FM corrigée, D/E/F et effets retenus restent intacts.
## Suite
1. Garder R40/R38, ne promouvoir ni urgence8 ni eq256 ; comparer au cycle de service d'un propriétaire exact WEST0036 ; profiler l'écart de réserve à chaque batch et la distribution mono/REC stéréo sans altérer la garde audio.
2. Prioriser un arbitrage invariant par phase, préserver réserve >= parent, vérifier 12s tous cas puis 64s strict+JIT sur 900/1337/2100, avant transfert. Instrumenter uniquement sur branche diagnostic, vérifier build non instrumenté séparément.
3. Ne pas cumuler FLY R21 (repli strict refusé), EAST V (locales régressions), ni Bribri REC. Obtenir propriétaire réel, ACK LCD, mesure pile CPU0, USB/SD physique, true wet et tests FM-1.
4. Aucun essai Redmi dans ce banc FM-1 ; MK2 APK toujours non compilée selon derniers travaux, aucun résultat Android extrapolé. Pas de flash.
