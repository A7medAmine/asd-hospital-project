# URGENCES+ — Hospital Emergency Command Center

Projet C (structures de données) basé sur des **listes chaînées simples** uniquement.

## Build & run

```bash
make            # compile (gcc -Wall -Wextra -Werror -std=c11)
./urgences      # lance le menu interactif
./urgences --demo --no-color   # démo instantanée (échantillon du sujet)
./urgences --lang en           # interface en anglais
make test       # tests automatiques (assert)
make valgrind   # exécute les tests sous valgrind (si installé)
make clean
```

## Architecture

- `src/patient.h/.c` — modèle `Patient` (id, nom, hh:mm, urgence 1-3, service, état, seq), validation, comparaison (urgence puis `seq`).
- `src/list.h/.c` — liste chaînée simple + opérations cœur (`insert_sorted`, `delete_get`, `pop_head`, `move_head_to`, `change_urgency` par détachement/repositionnement sur `seq` original, sans malloc).
- `src/advanced.h/.c` — `split` (réutilisation des cellules), `merge` tri-fusion O(n+m) avec dédoublonnage d'ID, `kth_from_end` (deux pointeurs), `remove_duplicates` (O(1) espace extra).
- `src/stats.h/.c` — calcul des statistiques (sans affichage).
- `src/storage.h/.c` — sauvegarde/chargement CSV avec en-tête (`# seq`, `# minutes`), validation ligne par ligne, avertissement sur lignes corrompues, reconstruction par insertion triée.
- `src/log.h/.c` — journal d'audit (liste chaînée).
- `src/undo.h/.c` — pile d'annulation (liste chaînée d'enregistrements d'opérations).
- `src/app.h/.c` — contexte applicatif (listes, seq, config, langue, couleurs).
- `src/ui.h/.c` — interface (tableau de bord, menus, couleurs ANSI, saisies sécurisées `fgets`), aucune logique métier dans le cœur.
- `src/main.c` — parsing args, init/destroy.
- `tests/test_lists.c` — tests `assert`.

Aucune `printf` dans la logique cœur (codes `Status` retournés). Tous les patients sont dans des listes chaînées simples (file d'attente, historique, listes auxiliaires) — aucun tableau de patients.

## Règles métier

- Priorité : niveau 1 avant 2 avant 3 ; à niveau égal, FIFO par ordre d'arrivée.
- Départage strict : `seq` global strictement croissant (conservé lors d'un changement d'urgence).
- États : `ATTENTE` → `CONSULTATION` (prise en charge) → `TRAITE` (fin de consultation).
- ID unique sur l'ensemble file d'attente + historique + listes auxiliaires.

## Menu (15 options)

![Menu principal](menu%20pricipale.png)

## Exemple (démo)

![Exemple démo](demo.png)

## Format de sauvegarde

```csv
# URGENCES+ save v1
# seq=5
# minutes=20,15,10
id;name;arrival;urgency;service;state;seq;list
2;Sara Mansouri;08:05;1;PEDIATRIE;ATTENTE;2;W
...
10;Ancien Patient;07:50;2;GENERALE;TRAITE;10;H
```

`list` = `W` (attente), `H` (historique), `1`/`2` (listes auxiliaires).

## Tests

`make test` exécute des tests `assert` couvrant : ordre priorité+FIFO, rejet doublon, suppression tête/milieu/queue, repositionnement par changement d'urgence, split stable, fusion avec doublons/liste vide, k-ième depuis la fin (k=1, k=n, k>n), dédoublonnage, aller-retour sauvegarde/chargement, lignes corrompues/fichier manquant, prise en charge + fin consultation.
