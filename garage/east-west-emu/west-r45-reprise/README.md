# WEST R45 • Reprise des services média

Garage isolé du 23 décembre 2026. Lire [le carnet](CARNET.md) et [les indications EAST](EAST.md). R38 demeure la référence. R40 sert de témoin diagnostique. Ce dossier ne contient ni produit prêt à flasher ni SDK privé.

## Reproduction

Utiliser un dossier vide contenant ce dossier sous le nom w45. Extraire [WEST-R44-Garage.zip](https://chatgpt.com/library?file_id=libfile_fde3_f-ec7734d1268c8191a3a828cfd2fd6548_49eb179c2df08191992effac39907316&account_id=personal) SHA256 47bf6835cce2191d391b58983bda2c941af1cd72d0bd6c1f400b40afbdc0e6e0. Nommer son répertoire racine g. Vérifier son MANIFEST.sha256. Pour relire les preuves publiées sans compiler, utiliser python3 w45/verify.py depuis le dossier parent. Les CSV des traces sont des extraits de RAM, les dumps restent privés.

Pour un nouveau banc, suivre g/README.md et g/parents/r42/PROVENANCE.md. Restaurer les caches privés authentifiés R12 et R42, la chaîne R22 et les trois fichiers AC79. Le tar BSP historique manque toujours. Utiliser uniquement la route restore-coop.py vérifiée. Le dossier sdk contient les 833 fichiers de diagnostic, rt les outils et private-witness les témoins. Le run exige 48 fichiers exacts par scénario et les cinq pins runtime. Aucune modification du SDK amont.

```bash
set -euo pipefail
(cd g && sha256sum -c MANIFEST.sha256)
python3 g/prepare-cases.py private-witness cases
for m in base credit group pair rescue rescue-small selected selected-five trace-wall trace-render trace-gap
do
  bash w45/run.sh "$m"
done
ASAN_OPTIONS=detect_leaks=0 python3 w45/host.py cases/p900/app.c host > host.txt
diff w45/proofs/host.txt host.txt
python3 g/audit-r44.py runs > current.csv
diff w45/proofs/matrix.csv current.csv
python3 w45/decode.py
python3 w45/gap.py
python3 w45/verify.py --live
```

Le témoin initial a été construit par g/run.sh en mode base, puis renommé base-p900. Son FWSC correspond au témoin R40. Le SHA ELF diffère de l'ancien historique, cause non établie. Les scripts exigent Python 3 disponible sous python. Le mode strict, LCD temporisé et absence de touches imposées sont ceux de R44. Une première compilation des sondes a rencontré un nom de symbole déjà utilisé, résolu dans la sonde seule. Les essais hôte réutilisent le harnais R44 adapté, avec simulation des retours de service pour les 6561 chemins, sans concurrence matérielle. LSan désactivé sous sandbox.

## Décodage

- windows.csv utilise les ticks à 24 MHz. Une ligne par reprise et par image. Origine au premier appel constatant la fin du blocage. Les colonnes wall donnent le délai jusqu'à la première publication de chacun des lecteurs 0 à 3 et de REC (R). Les crédits correspondent au premier instantané du service. Les durées média, conversion SRC et écran incluent les interruptions. Ne pas additionner render_overlap à ces durées. Le résidu inclut appels, services répétés éventuels et instrumentation.
- trace-wall conserve app_render intact. trace-render additionne uniquement la durée whole déjà calculée dans une image distincte. Cette valeur exclut les autres interruptions, prologue et épilogue. outside_render est une différence, sans prétention de mesurer le coût pur du worker. Les images changent la distribution. Ne pas apparier leurs fenêtres comme si elles étaient simultanées.
- gap.csv est une troisième image qui lit uniquement la piste 0 aux deux transitions. Les lectures ne sont pas atomiques entre elles. Le résidu entre variation du crédit et blocs écoulés doit être contrôlé. La première fenêtre peut commencer après le début du blocage. Dans le SDK de diagnostic plat_ms suit fm1_ms mis à jour dans TIMER5, plat_ticks24 lit TIMER4. Les essais chronomètrent des appels observés et ne mesurent pas la disponibilité effective d'une clé USB.
