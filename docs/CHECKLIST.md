# Checklist de conformité — URGENCES+

## Contraintes dures
- [x] C11, `gcc -std=c11 -Wall -Wextra -Werror -pedantic` : 0 warning (voir `make`).
- [x] Patients stockés **uniquement** dans des listes chaînées simples (`List` = `Node* head/tail/count`, `Node { Patient; next; }`). Aucune structure `Patient[]` / tableau de patients.
- [x] `malloc/free` uniquement. Libération sur : `list_delete_get`, `list_pop_head`, `list_clear`, `list_merge_sorted` (doublon ignoré), `list_remove_duplicates`, `log_clear`, `undo_clear`, `app_destroy`, échecs de `storage_load` (temp lists). Quitte proprement (confirm/auto-save puis `app_destroy`).
- [x] Chaque opération = fonction indépendante (list.c / advanced.c / storage.c / ui.c handlers).
- [x] Cas gérés : liste vide, un seul élément, ID inexistant, ID en doublon (attente+historique+aux), entrée invalide, fichier manquant/corrompu.
- [x] Priorité : N1 avant N2 avant N3 ; même niveau = FIFO. Départage strict : `seq` global strictement croissant (`app->seq`, incrémenté à l'enregistrement, conservé au repositionnement).
- [x] Champs patient : `id` (unique), nom complet (espaces), arrivée `hh:mm`, urgence 1-3, service (enum), état (ATTENTE/CONSULTATION/TRAITE).

## Menu (15 options, ordre exact)
- [x] 1 Enregistrer (insertion triée, rejet doublon ID attente+historique)
- [x] 2 Prendre en charge suivant (pop tête, état CONSULTATION, déplacement vers historique)
- [x] 3 Supprimer par ID
- [x] 4 Changer urgence (détacher cellule, repositionner par `seq` original, sans malloc)
- [x] 5 Rechercher par ID (fiche complète)
- [x] 6 Afficher file (ordre de traitement)
- [x] 7 Compter patients en attente
- [x] 8 Scinder en liste1 (N1) / liste2 (N2-N3) — réutilise cellules, stable, sans malloc, sans fuite
- [x] 9 Fusionner deux listes de service (triées) — O(n+m) deux pointeurs, doublon ID sauté + `free`
- [x] 10 k-ième depuis la fin — deux pointeurs, sans inversion/tableau
- [x] 11 Supprimer doublons d'ID — garde 1ère occurrence, O(1) espace extra
- [x] 12 Statistiques : total attente, par niveau, % par niveau, pris en charge, par service, niveau le plus représenté (égalités toutes affichées)
- [x] 13 Sauvegarder (CSV avec en-tête, inclut `seq` + historique)
- [x] 14 Charger (validation ligne, lignes corrompues ignorées + avertissement, reconstruction insertion triée)
- [x] 15 Quitter (confirmation, proposition auto-save, libère tout)

## Bonus (sans casser les 15 options)
- [x] Tableau de bord sur chaque écran : horloge simulée, compteur attente, mini-barre N1/N2/N3 colorée.
- [x] Couleurs ANSI + box-drawing ; auto-détection/activation VT Windows ; `--no-color`.
- [x] Temps d'attente estimé par patient (minutes configurables par niveau).
- [x] Sous-action "Terminer consultation" (état TRAITE réellement utilisé).
- [x] Annulation dernière action (pile liste chaînée d'enregistrements).
- [x] Journal d'audit (liste chaînée) menu bonus `L`.
- [x] Mode démo : charge Ali,Sara,Amine,Lina,Yacine et affiche l'ordre attendu Sara, Lina, Amine, Ali, Yacine.
- [x] Barres ASCII dans les statistiques.
- [x] Visualisation chaîne : `[Sara|N1]->[Lina|N1]->...->NULL`.
- [x] FR par défaut, EN commutable (table de chaînes en un seul endroit : `ui.c`).

## Architecture / qualité
- [x] Fichiers : `patient.h/.c`, `list.h/.c`, `advanced.h/.c`, `stats.h/.c`, `storage.h/.c`, `ui.h/.c`, `main.c`, `Makefile`, `README.md`, `tests/test_lists.c` (+ `app/log/undo` modulaires).
- [x] API opaque-ish : fonctions prennent `List*`, retournent `Status` ; pas de `printf` dans la logique cœur.
- [x] Saisie sécurisée : `fgets`, trim, validation entiers/heure/plages, vidage du buffer en cas de ligne trop longue.
- [x] Commentaires sur les manipulations de pointeurs non triviales (tête/milieu/queue).
- [x] Pas d'état global sauf contexte (`App`) contenant `seq` ; pas de nombres magiques (defines/enums).
- [x] Tests automatisés assert : priorité+FIFO, rejet doublon, suppression tête/milieu/queue, repositionnement urgence, split stable, merge doublons+liste vide, k-ième (1,n,>n), dédoublonnage, round-trip save/load, lignes corrompues/fichier manquant, prise en charge+fin consultation.
- [x] Cibles Makefile : `all`, `run`, `test`, `valgrind`, `clean`.

## Commandes de vérification
```bash
make clean && make
make test
./urgences --demo --no-color
```
