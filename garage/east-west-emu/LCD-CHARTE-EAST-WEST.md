# LCD EAST / WEST — application de la charte Zulu (16 décembre 2026)

Référence officielle : [docs/ZULUTEK-UI-STYLE.md](../../docs/ZULUTEK-UI-STYLE.md) ; panneau pop déjà défini et implémenté dans ZuluTek LcdView/MainActivity (commits a5928914f42c40d2fa0dd620e0de03eb628a11a5, dc1e263696683d903318a208a38cc738b4d792e3). La présence dans ZuluTek ne prouve pas le portage EAST/WEST. Cette fiche précise la répartition confirmée par Flying Zulu pour EAST/WEST : elle ne remplace pas la charte, ne modifie aucun DSP et ne prétend pas livrer un framebuffer firmware.

## Architecture générale
1. Bandeau supérieur fixe, à la manière d'un téléphone : informations globales (batterie, BPM, transport/REC et autres fonctions globales actives, page courante). La batterie reflète la télémétrie réelle si disponible, jamais une valeur simulée présentée comme réelle. Éviter la répétition de ces infos dans le corps. 
2. Zone centrale : priorité absolue au contenu de la page actuelle, par exemple FX/réverb, filtre, enveloppes propres à chaque moteur, Deck. 
3. Bandeau inférieur fixe : informations et aide propres à la page (paramètres K1–K4, état local, valeur/raccourci contextuel utile), sans encombrer la page centrale.
4. Loupe lors d'un mouvement de potard : reprendre le panneau pop de la charte (cadre turquoise, nom atténué, valeur très grande prioritaire, unité/cible si pertinente, état/message ambre si utile). Pour une commande de navigation, afficher la destination réelle plutôt qu'un pourcentage. Proposition de revue, non exigée : afficher aussi une petite représentation du potard si lisible et sans sacrifier la valeur. Positionner dans la zone centrale pour conserver la barre globale et le bandeau contextuel ; masquer à la fin de la durée définie. Retour à la page en cours et aucune interruption du jeu. Règle existante pop paramètre 1,2 s ; les animations d'icônes ont un rétrécissement 400 ms après maintien, ne pas inventer une nouvelle animation de loupe.
5. Conserver fond noir, texte blanc, accents fluo de la charte exclusivement fonctionnels (ZU rose, LU jaune, pop turquoise, REC rouge, avertissement ambre). Les teintes bleu EAST / orange WEST restent des repères d'instrument sur la façade/identité, pas une recoloration globale du LCD. Titres et labels pixel 5×9 à empattements quand adaptés, microtextes monospace. LCD natif 240×240 ST7789, RGB565, nearest-neighbor, trame selon charte.

## Répartition de pixels proposée pour la maquette (à valider visuellement)
Bande haute 0–23, centrale 24–201, bande basse 202–239. Ces cotes ne sont pas un verrou validé. La maquette montre un filtre et une réverb avec valeurs illustratives, pas des affectations de potards définitives. Les raccourcis REC/SHIFT ZU/LU, morph ZULU permanent et Deck 4×4 restent définis dans README ; les affectations ouvertes restent à arbitrer.

## Recette
Changer HOME → FILTER → REVERB → FILTER ; contrôler bande haute stable et panneau bas contextuel. Tourner un knob puis le relâcher : affichage de valeur réelle avec unité, popup visible et retour à la même page sans altérer la synthèse ; répéter avec deux knobs successifs, navigation et pendant lecture/REC. Tester les deux variantes dans le vrai fm1-emu puis sur matériel quand autorisé. Aucune nouvelle validation d'émulation issue de cette fiche.


## Correction visuelle de Flying Zulu — 16 décembre 2026
La loupe ne doit pas recouvrir ou effacer la forme, courbe ou visualisation de la page. Pendant la rotation, mettre en évidence uniquement le libellé/valeur agrandie et éventuellement un petit dessin du knob dont l'index suit exactement sa position (repère horaire). Préférer un espace libre au-dessus de la courbe, sans fond opaque par-dessus le graphe ; le graphe continue de réagir au contrôle. Pas de grande boîte vide, pas d'écran modal. Barre globale et panneau local restent visibles. Le turquoise reste repère d'activité selon charte, sans obligation d'entourer le graphe. Animation/placement exact à valider sur LCD. C'est une correction de disposition spécifique EAST/WEST, non une réécriture silencieuse de la charte Zulu générale. Aucun mapping ou DSP modifié.


## Bandeau des quatre knobs — retour Flying Zulu
En bas de l'écran, remplacer les libellés visuels K1/K2/K3/K4 par quatre mini-potentiomètres dans l'ordre des quatre encodeurs matériels. Pour chacun : index de rotation lié à la valeur actuelle et nom de la destination réellement affectée ; courte valeur numérique/dénomination si la lisibilité le permet. Ne pas changer les identifiants matériels et leurs mappings. La molette active reprend la même position dans la loupe centrale. Agrandir encore le nom du contrôle actif (ex. CUTOFF) et sa valeur (ex. 64 %) tout en réservant l'espace de la courbe. Direction approuvée par Flying Zulu, cotes typographiques exactes à contrôler sur 240×240. Les choix de paramètres du filtre restent illustratifs. Aucun code UI/DSP firmware modifié.


## Hiérarchie révisée — bandeau ZULU permanent (Flying Zulu)
- Agrandir la bande basse pour quatre mini-knobs plus lisibles (diamètre et noms), tout en gardant la valeur principale et la courbe au milieu. Batterie de préférence verticale dans le bandeau global pour libérer la largeur.
- Jauge ZULU horizontale permanente, entre ZU (rose) et LU (jaune), avec curseur à la position réelle du potard physique PRESETS / ZULU. La jauge est visible sur toutes les pages, y compris au mouvement de K1–K4, en FX, Deck et menus. Représenter les extrémités et les banques actives selon l'état effectif ; ne pas assimiler le morph à un sélecteur de banque ni prétendre une résolution de crans non vérifiée. Le potard reste affecté au morph, non à la navigation. S'afficher aussi pendant la loupe. Un déplacement du potard doit mettre à jour le curseur sans modifier la page courante ; aucune supposition sur la valeur réelle lors de la veille ou reconnexion.
- Proposition graphique à tester : bande globale 0–40 px, zone centrale 41–180, bande contextuelle 181–239 ; rail neutre, curseur blanc, repères ZU/LU colorés, batterie verticale près du bord droit. Les cotes sont une étude, adaptées sur le LCD natif si besoin. Aucun mapping ou code firmware modifié.


## Simplification du titre de page
Flying Zulu précise : ne pas répéter EAST ou WEST dans le bandeau LCD de jeu ; l'identité est déjà connue par l'instrument/la façade. Afficher uniquement le nom de la page actuelle, par exemple FILTER, une seule fois en haut à gauche. La place libérée revient aux informations globales et à la jauge ZU/LU. Aucun autre libellé ni mapping changé.


## Correction loupe — supprimer le doublon de knob
Flying Zulu valide la suppression du grand dessin de potentiomètre dans la zone centrale. Ce dessin est redondant avec les quatre mini-knobs permanents du bandeau bas. La loupe centrale conserve uniquement le nom et la valeur agrandis, sans masquer la courbe. Le mini-knob actif et son index restent en évidence en bas. Cette correction remplace la proposition antérieure de dessiner aussi un grand knob dans la loupe. Aucun changement de mapping ou de moteur.


## Retour actif du mini-knob
Flying Zulu demande que le mini-knob réellement manipulé passe en négatif (fond clair, index sombre, par rapport aux autres knobs) et que son diamètre soit légèrement exagéré pendant le réglage. Proposition visuelle : 14 → 16,5 px de rayon (≈ +18 % de diamètre), centre fixe, sans déplacer ni recouvrir les voisins, noms, valeurs, ni courbe. Le repère d'angle continue à suivre la valeur réelle. Lorsque le pop se termine, revenir à l'état normal sans modifier la valeur. Confirmer taille exacte sur LCD et animation selon charte ; ne pas inverser tout l'écran ni confondre avec le flash SNAP. Aucun changement de code firmware.


## Manipulations simultanées
Flying Zulu précise : deux, trois ou quatre mini-knobs manipulés simultanément doivent pouvoir passer en négatif et grandir indépendamment, sans chevauchement ni débordement (ni les voisins, ni les libellés, ni la courbe). Quatre cellules de largeur fixe, centres fixes, taille maximale plafonnée par cellule, aucun reflow. Garder chaque valeur/index à jour et état actif indépendant jusqu'à sa propre échéance. Proposition à convenir : au centre, conserver le dernier contrôle manipulé, tandis que les quatre valeurs restent visibles en bas ; ne pas arbitrer automatiquement un raccourci ou une priorité de jeu. Exemple de cotes : cellule 60 px, diamètre actif 34 px + anneau 6 px = 40 px ; reste 20 px d'espacement entre anneaux adjacents. Recette : trois puis quatre changements simultanés, vérifier indépendance, absence de chevauchement, retrait des accents sans modifier les valeurs. Aucun code firmware modifié.


## Visualisation de modulation assignée — piste à valider
Flying Zulu distingue une modification manuelle (knob en négatif et légèrement agrandi) et une valeur modulée par une source assignée (LFO ou autre). La modulation seule ne doit pas provoquer la loupe ni l'inversion/agrandissement. Elle doit être perceptible visuellement sur le mini-knob. Proposition soumise à revue : index fixe = valeur de base, point lumineux mobile sur l'anneau = valeur effective modulée, petite identification de source (ex. L1) au centre si lisible ; en cas de sources multiples, marque compacte à convenir plutôt qu'un nom illisible. Reprendre les couleurs de source stables de la charte patch lorsque pertinentes. Point animé à partir de la valeur effective fournie par le moteur, pas une animation décorative en production ; si un geste manuel coexiste, garder l'information de modulation lisible. Vérifier bypass et désassignation, modulation continue sans popup, changement manuel pendant modulation, 4 knobs simultanés et absence de chevauchement. Pas d'affectation de port ni de code DSP modifié.


## Correction du retour de modulation — jauge mobile et source colorée
Flying Zulu retient une **jauge circulaire mobile** qui représente la valeur effective modulée, plutôt qu'un point mobile sur le pourtour. Le point lumineux est fixe **au centre** du mini-knob : couleur stable de la source de modulation issue du patchbay. Le nom/initiale de source (ex. L1) peut rester petit si lisible, mais la couleur est prioritaire. L'index de base peut rester distinct pour repérer le réglage manuel. Ne pas inverser ni agrandir sur modulation seule ; état manuel conserve son négatif propre. Jauge pilotée par la valeur effective réelle. Les couleurs de source ne sont pas choisies arbitrairement pour chaque écran. Cas plusieurs sources : représentation à valider, ne pas inventer une couleur dominante. La décision remplace le point mobile proposé précédemment. Aucun code UI/DSP modifié.


## Alignement du voyant de modulation et des initiales
Flying Zulu précise : centrer exactement le point lumineux coloré sur le centre géométrique du mini-knob, indépendamment de tout texte. Placer les initiales de source (ex. L1, L2) juste en dessous du voyant, centrées horizontalement, légèrement plus grosses et plus grasses que précédemment. Le texte ne doit jamais décaler le point. Garder la jauge circulaire mobile, le repère de base et la couleur stable de la source. Vérifier la lisibilité et la séparation des éléments au diamètre normal et actif sur le LCD 240×240, sans empiéter sur le nom du paramètre. Aucun code UI/DSP modifié.
