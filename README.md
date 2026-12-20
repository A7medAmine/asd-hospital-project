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

1. Enregistrer un patient (insertion triée, rejet doublon d'ID)
2. Prendre en charge le patient suivant (pop tête → historique, état CONSULTATION)
3. Supprimer un patient par ID
4. Changer le niveau d'urgence (détacher/repositionner par `seq` original, sans malloc)
5. Rechercher un patient par ID
6. Afficher la file d'attente (ordre de traitement)
7. Compter les patients en attente
8. Scinder en liste1 (N1) et liste2 (N2-N3) — cellules réutilisées, stable, sans malloc
9. Fusionner deux listes de service — tri-fusion O(n+m), doublons d'ID ignorés/libérés
10. k-ième patient depuis la fin — deux pointeurs, sans inversion/tableau
11. Supprimer les doublons d'ID — première occurrence conservée, O(1) espace extra
12. Statistiques (totaux, par niveau + %, pris en charge, par service, niveau majoritaire, égalités affichées)
13. Sauvegarder (CSV avec en-tête, inclut `seq` + historique + listes auxiliaires)
14. Charger (validation ligne par ligne, lignes corrompues ignorées avec avertissement, reconstruction triée)
15. Quitter (confirmation, proposition de sauvegarde, libération mémoire)

Bonus : tableau de bord (horloge, mini-barre N1/N2/N3 couleur), estimation d'attente, fin de consultation, annulation (pile), journal d'audit, mode démo, visualisation de la chaîne, FR/EN, `--no-color`.

## Exemple (démo)

```text
$ ./urgences --demo --no-color
...
Enregistrement (ordre d'arrivée) : Ali(N3), Sara(N1), Amine(N2), Lina(N1), Yacine(N3)

#    ID   Nom                      Arrivée Niv. Service          État            Attente 
1    2    Sara Mansouri            08:05   N1   Pédiatrie        En attente       0 min
2    4    Lina Haddad              08:15   N1   Neurologie       En attente       20 min
3    3    Amine Cherif             08:10   N2   Traumatologie    En attente       40 min
4    1    Ali Benali               08:00   N3   Cardiologie      En attente       55 min
5    5    Yacine Bouzid            08:20   N3   Radiologie       En attente       65 min

Ordre attendu : Sara Mansouri, Lina Haddad, Amine Cherif, Ali Benali, Yacine Bouzid
Ordre obtenu   : Sara Mansouri, Lina Haddad, Amine Cherif, Ali Benali, Yacine Bouzid
[OK] Résultat : conforme.
```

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
