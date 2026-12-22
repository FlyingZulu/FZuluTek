# Carnet Codex WEST R45 • 23 décembre 2026

## Ce que les traces distinguent

La coupure est synthétique. Le temps de disponibilité physique reste inconnu. Sur la quatrième fenêtre de trace-gap, la première observation bloquée a lieu à la phase 900 et la reprise à 1156 au lieu de 1140. Sur 6149719 ticks (256,238 ms), 44 blocs sont passés. Le lecteur 0 passe de 13056 à 1792 trames avant le premier transfert. Le seuil de 2205 était déjà franchi. Les deux reprises précédentes à la phase 1144 laissaient 2304 trames. Les quatre résidus de crédit sont nuls. La première fenêtre commence tard à 929. Ne pas en faire une coupure complète.

Sur trace-render, les fenêtres 1 et 3 traversent un rendu de 110912 et 111062 ticks. La dernière publication arrive à 141792 et 140927 ticks. En dehors de la durée mesurée du rendu il reste respectivement 30880 et 29865 ticks. Les fenêtres 2 et 4 sans rendu traversé prennent 28667 et 29777 ticks. Aucun appel LCD compté entre reprise et dernière publication sur ces huit observations wall et render. La période avant reprise reste à étudier. Les mesures changent sous instrumentation, jusqu'à 1536 trames dès la reprise 4 de trace-render. Les sondes ne qualifient jamais un candidat.

## Variantes

Le témoin reprend les deux alertes historiques et les mêmes compteurs contrôlés par l'audit R44. credit utilise des quanta d'un bloc près de la garde. group et pair réordonnent en plus la conversion SRC. rescue reporte temporairement la conversion sous pression sur un des cinq flux, avec rattrapage dans le lot. rescue-small réduit aussi les quanta. selected et selected-five signalent la pression dans le bit faible du retour interne d'un transfert aligné, seulement pour le flux servi. Ce codage est limité au témoin où les appelants externes au lot ignorent la valeur ou testent si elle est non nulle. Ne pas le porter sur une API d'octets.

Hôte O2 et ASan/UBSan, 20000 états et 6561 chemins par mode et par compilation. Sur émulateur FM-1 strict, images 12 secondes p900/240. Tous les candidats conservent le callback, les empreintes contrôlées et les gardes. Les chiffres de mémoire liés ne couvrent pas la pile CPU0, qui reste inconnue. Voir proofs/matrix.csv, proofs/windows.csv et proofs/gap.csv.

## Décision et suite R46

Sept refus. rescue supprime les WARN et gagne 256 trames au minimum, mais affiche 522 dessins contre 524 et accepte 521 commandes contre 525. Le pic SRC augmente également de 124492 à 124783 ticks. rescue-small perd aussi du terrain sur le verrou. selected conserve un WARN malgré 543 dessins et 567 commandes. La RAM liée reste à 262456 octets et la pile CPU2 mesurée à 380 octets pour les sept variantes. Aucun changement de référence. Les tests longs et les autres phases n'ont pas été engagés conformément au refus local.

Priorité R46 sur copie indépendante de R40. Décomposer avant la reprise le dernier appel bloqué, le premier appel disponible, la phase TIMER5, le temps TIMER4, les créneaux LCD, le worker SRC et les blocs rendus. Vérifier si une vérification bornée de disponibilité à une frontière de service existante réduit les retards sans nouvelle attente ni modification des ports. Interdire toute décision fondée sur la phase du test. Garder les seuils 2205 et 882, les capacités et les sons. Après réussite locale seulement, 1337 et 2100 à 240 ms puis 180 ms, longs appariés 64 s strict et JIT. WEST0036 exact, wet/REC, USB physique, ACK des commandes et de l'écran, piles et FM-1 réel restent ouverts. Aucun cumul avec EAST, FLY ou DSP Manager. Aucune APK, aucun changement de geste.
