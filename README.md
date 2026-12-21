# URGENCES+ — Hospital Emergency Command Center

Projet C (structures de données) basé sur des **listes chaînées simples** uniquement.

## Build & run

```bash
make            # compile (gcc -Wall -Wextra -Werror -pedantic -std=c11)
./urgences      # lance le menu interactif
./urgences --demo --no-color   # démo instantanée (échantillon du sujet)
./urgences --lang en           # interface en anglais
make clean
```

## Architecture

```text
.
├── Makefile
├── README.md
├── demo.png
├── menu pricipale.png
└── src/
    ├── patient.h / patient.c   # Modèle Patient, validation, comparaison
    ├── list.h / list.c         # Liste chaînée simple et opérations cœur
    ├── advanced.h / advanced.c # split, merge O(n+m), k-ième, dédoublonnage
    ├── stats.h / stats.c       # Calcul des statistiques
    ├── storage.h / storage.c   # Sauvegarde / chargement CSV
    ├── app.h / app.c           # Contexte App, auto-ID, pile undo, journal d'audit
    ├── ui.h / ui.c             # Interface console, menus, saisies sécurisées
    └── main.c                  # Point d'entrée et arguments CLI
```

- `src/patient.h/.c` — modèle `Patient` (id, nom, hh:mm, urgence 1-3, service, état, seq), validation, comparaison (urgence puis `seq`).
- `src/list.h/.c` — liste chaînée simple + opérations cœur (`insert_sorted`, `delete_get`, `pop_head`, `move_head_to`, `change_urgency` par détachement/repositionnement sur `seq` original, sans malloc).
- `src/advanced.h/.c` — `split` (réutilisation des cellules), `merge` tri-fusion O(n+m) avec dédoublonnage d'ID, `kth_from_end` (deux pointeurs), `remove_duplicates` (O(1) espace extra).
- `src/stats.h/.c` — calcul des statistiques (sans affichage).
- `src/storage.h/.c` — sauvegarde/chargement CSV avec en-tête (`# seq`, `# minutes`), validation ligne par ligne, avertissement sur lignes corrompues, reconstruction par insertion triée.
- `src/app.h/.c` — contexte applicatif (`waiting`, `history`, `aux1`, `aux2`, `seq`, `next_id`, config, langue, couleurs), pile d'annulation (`UndoStack`) et journal d'audit (`LogList`).
- `src/ui.h/.c` — interface (tableau de bord, menus, couleurs ANSI, saisies sécurisées `fgets`), aucune logique métier dans le cœur.
- `src/main.c` — parsing args, init/destroy.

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

---

## Partie 4 — Rapport de complexité (URGENCES+)

Ce rapport présente l'analyse algorithmique complète du projet **URGENCES+** et répond aux **6 questions de compréhension** (Section A) ainsi qu'aux **9 questions d'analyse** (Section B) demandées en Partie 4.

### Conventions et notations
- **n** (ou **n_w**) : nombre de patients dans la file d'attente principale (`waiting`).
- **h** (ou **n_h**) : nombre de patients dans l'historique (`history`).
- **n_1, n_2** : tailles des listes auxiliaires (`aux1` pour N1, `aux2` pour N2–N3).
- **N = n_w + n_h + n_1 + n_2** : nombre total de patients présents en mémoire.
- **m** : taille de la seconde liste lors d'une fusion (`list_merge_sorted`).
- **p** : nombre de lignes valides lors d'un chargement CSV (`storage_load`).
- **O(.)** : borne supérieure (pire cas, sauf mention « attendu »), **Ω(.)** : meilleur cas, **Θ(.)** : borne exacte.
- L'**espace auxiliaire** désigne la mémoire supplémentaire allouée par l'opération (hors données déjà stockées).

---

### A. Questions de compréhension (6)

#### Q1. Qu'est-ce qu'une liste chaînée simple ? Quelle différence avec un tableau ?

Une **liste chaînée simple** est une structure de données linéaire dynamique composée de cellules (nœuds) allouées individuellement sur le tas (`malloc`). Chaque nœud stocke une donnée (`Patient`) et un pointeur `next` vers le nœud suivant ; le dernier nœud pointe vers `NULL`.

```text
List { head, tail, count }
        │      └──────────────────────────────┐
        ▼                                     ▼
   [Patient | next] ──▶ [Patient | next] ──▶ [Patient | NULL]
```

| Critère | Liste chaînée simple (`List`) | Tableau (statique ou dynamique) |
|---|---|---|
| **Allocation mémoire** | Non contiguë, nœud par nœud (`malloc`/`free`) | Bloc contigu unique |
| **Capacité** | Dynamique, limitée uniquement par la RAM | Fixe (statique) ou réallocation coûteuse (`realloc`, O(n)) |
| **Accès au k-ième élément** | Séquentiel depuis `head` : **O(k)** | Direct par indice `tab[k]` : **O(1)** |
| **Insertion / suppression en tête** | **O(1)** (mise à jour de `head`) | **O(n)** (décalage de tous les éléments) |
| **Insertion / suppression à position connue** | **O(1)** (réécriture de 1 ou 2 pointeurs) | **O(n)** (décalage des éléments suivants) |
| **Surcoût mémoire par élément** | 1 pointeur `next` (8 octets en 64 bits) | 0 octet (ou capacité inutilisée si surdimensionné) |
| **Localité cache** | Faible (pointeurs dispersés) | Élevée (mémoire contiguë) |

Dans **URGENCES+**, tous les patients sont stockés exclusivement dans des listes chaînées simples (`waiting`, `history`, `aux1`, `aux2`), sans aucun tableau de patients.

---

#### Q2. Qu'est-ce qu'un nœud ? Rôle de `head` et `tail` ?

Dans `src/list.h`, un nœud et une liste sont définis par :

```c
typedef struct Node {
    Patient patient;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
    size_t count;
} List;
```

- **Rôle d'un nœud (`Node`)** : encapsuler un enregistrement `Patient` et le chaînage `next` vers son successeur immédiat.
- **Rôle de `head`** : pointe vers le premier nœud de la liste. Dans la file d'attente triée, `head` désigne toujours le **prochain patient à prendre en charge** (priorité maximale, puis plus ancien `seq`), ce qui rend la prise en charge en **O(1)**.
- **Rôle de `tail`** : pointe vers le dernier nœud de la liste. Il permet d'ajouter un nœud en fin de liste (`list_append_node`, `list_append`) en **O(1)** sans parcourir toute la liste (utilisé pour `history`, `list_split_levels`, `list_merge_sorted` et `LogList`).
- **Rôle de `count`** : maintient la taille courante pour un comptage en **O(1)** (`list_count`).

**Invariants structurels maintenus par toutes les opérations :**
1. Liste vide : `head == NULL && tail == NULL && count == 0`.
2. Liste à 1 élément : `head == tail && head != NULL && head->next == NULL && count == 1`.
3. Liste à ≥ 2 éléments : `head != tail`, `tail->next == NULL`, et `count` égale le nombre exact de nœuds atteignables depuis `head`.

---

#### Q3. Comment fonctionne l'insertion triée par priorité ? Et en cas d'égalité ?

L'insertion triée (`list_insert_sorted` / `list_insert_node_sorted` dans `src/list.c`) maintient la file d'attente constamment ordonnée selon `patient_compare` (`src/patient.c`) :

1. **Critère principal — Urgence croissante** : `1` (Critique) < `2` (Urgent) < `3` (Normal). Un niveau numériquement plus petit est prioritaire.
2. **Critère secondaire (égalité d'urgence) — `seq` croissant** : garantit l'ordre **FIFO** (premier arrivé, premier servi) au sein d'un même niveau.
3. **Départage final** : `id` croissant (déterministe si deux enregistrements synthétiques partageaient un `seq`).

**Algorithme de `list_insert_node_sorted` (4 cas de pointeurs) :**
1. **Liste vide** (`list->head == NULL`) : `head = tail = node`.
2. **Insertion en tête** (`patient_compare(&node->patient, &list->head->patient) < 0`) : `node->next = list->head; list->head = node;`.
3. **Parcours milieu/queue** : on avance `prev` et `current` tant que `current != NULL && patient_compare(&current->patient, &node->patient) <= 0`. L'inégalité large `<= 0` place le nouveau nœud **après** tous les nœuds de priorité supérieure ou égale, préservant la stabilité FIFO.
4. **Chaînage** : `prev->next = node; node->next = current;`. Si `current == NULL`, le nœud est inséré en fin et `list->tail = node` est mis à jour.

---

#### Q4. Pourquoi utiliser un compteur `seq` strictement croissant comme départage FIFO ?

L'heure d'arrivée saisie (`hh:mm`, stockée en `arrival_minutes` de `0` à `1439`) ne suffit pas à elle seule pour garantir un ordre FIFO fiable :
- **Granularité à la minute** : deux patients enregistrés dans la même minute ont exactement le même `arrival_minutes`.
- **Saisie manuelle ou passage de minuit** : un patient enregistré à `00:02` après un patient de `23:58` aurait un `arrival_minutes` inférieur (`2 < 1438`), ce qui inverserait l'ordre réel d'arrivée.
- **Stabilité lors d'un changement d'urgence** : si un patient passe de N3 à N1, il doit conserver son ancienneté d'enregistrement par rapport aux autres patients déjà en N1.

Le compteur global `app->seq` (`unsigned long`, incrémenté à chaque enregistrement, sauvegardé dans `# seq=...` et restauré au chargement par `max(seq_header, max_seq)`) fournit un **ordre total strict, monotone et indépendant de l'horloge**. Lors d'un changement d'urgence (`list_change_urgency`), `seq` est conservé intact sur le nœud déplacé.

---

#### Q5. Pourquoi ne peut-on pas accéder directement au k-ième depuis la fin ? Comment fait la technique des deux pointeurs ?

Dans une liste chaînée simple, il n'existe ni indexation directe (`O(1)`), ni pointeur arrière `prev` : on ne peut avancer que dans le sens `head -> ... -> NULL`. Pour trouver le *k*-ième élément depuis la fin sans connaître la position à l'avance, sans inverser la liste et sans allouer de tableau auxiliaire, `list_kth_from_end` (`src/advanced.c`) utilise la **technique des deux pointeurs** (`fast` et `slow`) :

```text
Étape 1 : avancer fast de k pas (exemple : k = 2, n = 5)
  slow            fast
   ▼               ▼
  [1] ──▶ [2] ──▶ [3] ──▶ [4] ──▶ [5] ──▶ NULL

Étape 2 : avancer slow et fast ensemble (3 pas) jusqu'à fast == NULL
                         slow            fast
                           ▼               ▼
  [1] ──▶ [2] ──▶ [3] ──▶ [4] ──▶ [5] ──▶ NULL
  → slow désigne [4], soit le 2e patient depuis la fin.
```
*(Vérification exacte : pour `n = 5, k = 2`, `fast` part de `[1]` et avance 2 fois vers `[3]`. Ensuite `fast` avance 3 fois (`[4]`, `[5]`, `NULL`) pendant que `slow` avance 3 fois (`[2]`, `[3]`, `[4]`). `slow` désigne bien `[4]`, le 2e depuis la fin.)*

**Cas limites gérés :**
- `list == NULL || out == NULL || k == 0` → `STATUS_INVALID`.
- `list->head == NULL` → `STATUS_EMPTY`.
- `k > n` (`fast` atteint `NULL` pendant l'avance initiale) → `STATUS_NOT_FOUND`.
- `k == 1` → `slow` s'arrête sur `tail` (dernier patient).
- `k == n` → `fast` atteint `NULL` dès la fin de la boucle d'avance, `slow` reste sur `head` (premier patient).

---

#### Q6. Qu'est-ce que la stabilité lors d'un split/merge ? Pourquoi réutiliser les cellules ?

- **Stabilité** : deux éléments ayant une clé équivalente (même niveau d'urgence dans le split, ou même `(urgence, seq)` dans le merge) conservent leur **ordre relatif d'origine**.
  - Dans `list_split_levels` (`src/advanced.c`), la liste source déjà triée est parcourue de `head` à `tail` et chaque nœud est ajouté en queue (`list_append_node`) de `liste1` (N1) ou `liste2` (N2–N3) : l'ordre FIFO est intégralement préservé.
  - Dans `list_merge_sorted` (`src/advanced.c`), la condition `patient_compare(&a->patient, &b->patient) <= 0` donne priorité à la première liste en cas d'égalité.
- **Pourquoi réutiliser les cellules ?**
  - **Zéro allocation (`malloc`) / zéro libération (`free`)** pour les nœuds conservés : on sauvegarde `next = current->next`, on isole `current->next = NULL`, puis on rattache directement le pointeur `current` dans la liste cible.
  - **Espace auxiliaire O(1)** et **impossibilité d'échec mémoire** (`STATUS_NO_MEMORY` impossible pendant un split ou un merge).
  - **Cohérence** : les listes sources sont vidées proprement (`head = tail = NULL; count = 0`), évitant tout double pointeur vers une même cellule ou fuite mémoire.

---

### B. Questions d'analyse (9)

#### Q7. Enregistrement d'un patient (insertion triée) — complexité ?

Dans `op_register` (`src/ui.c`), l'enregistrement enchaîne :
1. **Auto-incrément d'ID (si l'utilisateur laisse l'ID vide)** : `app_next_id(app)` (`src/app.c`) part de `app->next_id` et vérifie `app_id_exists(app, candidate)` sur les 4 listes (`waiting`, `history`, `aux1`, `aux2`).
   - Cas courant (`next_id` libre) : 1 appel à `app_id_exists` → **O(N)**.
   - Si *d* IDs consécutifs ont été saisis manuellement à l'avance : **O(d · N)**.
2. **Vérification d'unicité d'ID** : `app_id_exists(app, id)` parcourt linéairement les 4 listes → **O(N)** (et `list_insert_sorted` revérifie `list_contains_id` sur `waiting` en **O(n_w)**).
3. **Allocation et insertion triée** (`list_insert_sorted` → `node_create` + `list_insert_node_sorted`) :
   - Allocation d'un `Node` : **O(1)**.
   - Insertion triée : **Ω(1)** meilleur cas (liste vide ou insertion en tête), **O(n_w)** pire cas (insertion en queue, ex. urgence 3), **Θ(n_w)** en moyenne.
4. **Mises à jour annexes** : `app->seq++`, `app_record_id`, `undo_push`, `log_add` → **O(1)** chacun.

- **Temps** : **O(N)** pire cas (ou **O(n)** si l'on ne considère que la file d'attente ; **Ω(1)** pour l'insertion triée seule en tête).
- **Espace auxiliaire** : **O(1)** (1 nœud `Node` + 1 `UndoRecord` + 1 `LogEntry`).

---

#### Q8. Prise en charge du patient suivant — complexité ?

`op_take_charge` appelle `list_move_head_to(&app->waiting, &app->history, STATE_CONSULTATION, &out)` (`src/list.c`) :
1. Détache `waiting.head` et met à jour `waiting.head` (et `waiting.tail = NULL` si la liste devient vide) et `waiting.count--` → **O(1)**.
2. Met à jour `node->patient.state = STATE_CONSULTATION` et `node->next = NULL` → **O(1)**.
3. Rattache la même cellule en fin de `history` via `list_append_node` grâce au pointeur `history.tail` → **O(1)**.

- **Temps** : **Θ(1)** (meilleur, moyen et pire cas).
- **Espace auxiliaire** : **O(1)** (cellule réutilisée, aucun `malloc`/`free`).
- *(Note : l'action bonus « Terminer une consultation » `op_finish_consultation` parcourt `history` via `list_first_with_state` + `list_set_state` en **O(h)** temps et **O(1)** espace.)*

---

#### Q9. Suppression par ID / recherche par ID — complexité ?

- **Recherche par ID (`op_search`)** : appelle `list_find_node` successivement sur `waiting`, `aux1`, `aux2`, `history` (plus calcul du temps d'attente estimé par parcours jusqu'au nœud trouvé).
  - **Temps** : **Ω(1)** meilleur cas (tête de `waiting`), **O(N)** pire cas (absent ou fin de `history`).
  - **Espace auxiliaire** : **O(1)**.
- **Suppression par ID (`op_delete`)** : localise la liste via `find_list_by_id` (**O(N)**), puis appelle `list_delete_get` (`list_find_prev` + déchaînage tête/milieu/queue + `free(node)`).
  - **Temps** : **Ω(1)** meilleur cas (tête de `waiting`), **O(N)** pire cas (ou **O(n)** sur une seule liste).
  - **Espace auxiliaire** : **O(1)**.

---

#### Q10. Changement d'urgence (repositionnement par `seq` original) — complexité ?

`list_change_urgency(&app->waiting, id, new_urgency, &old_urgency)` (`src/list.c`) procède en trois étapes sans aucune allocation :
1. **Localisation** (`list_find_prev`) : trouve le nœud et son prédécesseur `prev` → **O(n)**.
2. **Détachement** : si `new_urgency == old_urgency`, retour immédiat ; sinon déchaîne le nœud (cas tête, milieu ou queue avec mise à jour de `tail`) → **O(1)**.
3. **Réinsertion triée** : modifie `node->patient.urgency = new_urgency` en **conservant `seq` intact**, puis appelle `list_insert_node_sorted` → **O(n)**.

- **Temps** : **O(n)** pire cas (au plus deux parcours linéaires), **Ω(1)** meilleur cas (patient en tête dont l'urgence ne change pas ou reste prioritaire).
- **Espace auxiliaire** : **O(1)** (aucun `malloc`/`free`, cellule réutilisée).

---

#### Q11. Affichage / comptage / statistiques — complexité ?

- **Affichage (`op_display` / `print_list_table`)** : un parcours linéaire de `waiting` (et de `aux1`/`aux2` si non vides) avec accumulation du temps d'attente estimé → **Θ(n_w + n_1 + n_2)** temps, **O(1)** espace.
- **Comptage (`op_count` / `list_count`)** : lecture directe du champ `list->count` maintenu à chaque opération → **Θ(1)** temps, **O(1)** espace.
- **Statistiques (`stats_compute` dans `src/stats.c`)** :
  - 1 parcours de `waiting` (**Θ(n_w)**) pour compter les niveaux et services en attente.
  - 1 parcours de `history` (**Θ(n_h)**) pour compter `CONSULTATION`, `TRAITE` et services en historique.
  - Boucles de taille constante sur `URGENCY_LEVELS` (3) et `SERVICE_COUNT` (6) pour les pourcentages et les niveaux majoritaires (avec gestion des égalités) → **O(1)**.
  - **Temps** : **Θ(n_w + n_h)**. **Espace auxiliaire** : **O(1)** (structure `Stats` de taille fixe).

---

#### Q12. Scission (split) en liste1 / liste2 — complexité ?

`list_split_levels(&app->waiting, &app->aux1, &app->aux2)` (`src/advanced.c`) effectue un unique parcours de `source` :
- Pour chaque nœud : sauvegarde `next = current->next`, isole `current->next = NULL`, puis appelle `list_append_node` (**O(1)** grâce à `tail`) vers `aux1` (si `urgency == 1`) ou `aux2` (si `urgency` ∈ `{2, 3}`).
- Réinitialise `source` (`head = tail = NULL; count = 0`).

- **Temps** : **Θ(n)** (exactement *n* itérations).
- **Espace auxiliaire** : **O(1)** (réutilisation des cellules, 0 `malloc`).

---

#### Q13. Fusion de deux listes triées avec suppression de doublons d'ID — complexité ?

`list_merge_sorted(first, second, result)` (`src/advanced.c`) combine deux listes déjà triées :
1. **Tri-fusion à deux pointeurs (`a`, `b`)** : à chaque itération, compare `patient_compare(&a->patient, &b->patient) <= 0`, détache le nœud prioritaire et avance le pointeur correspondant.
2. **Détection des doublons d'ID** : utilise une table de hachage à adressage ouvert de taille fixe sur la pile (`IdSet`, `IDSET_CAP = 4099`, hachage entier `id_hash` + sondage linéaire).
   - Si l'ID est déjà vu : le nœud doublon est libéré immédiatement via `free(pick)`.
   - Sinon : l'ID est enregistré dans `IdSet` et le nœud est rattaché en queue de `result` via `list_append_node` (**O(1)**).
   - Si la table fixe de 4099 cases venait à saturer (`seen_ready = false`), un repli linéaire `result_contains_id` garantit l'exactitude sans allocation dynamique.

- **Temps** : **O(n + m)** attendu (pour < 4099 IDs distincts, chaque test/insertion dans `IdSet` est O(1) attendu) ; **O((n + m)²)** dans le pire cas pathologique (saturation de la table ou collisions extrêmes).
- **Espace auxiliaire** : **O(1)** sur le tas (0 `malloc` ; `IdSet` occupe une taille constante sur la pile, ~20 Ko).

---

#### Q14. k-ième depuis la fin / suppression des doublons — complexité ?

- **k-ième depuis la fin (`list_kth_from_end`, `src/advanced.c`)** :
  - Avance `fast` de *k* pas, puis avance `fast` et `slow` simultanément jusqu'à `fast == NULL`.
  - **Temps** : **Θ(n)** si `k ≤ n` (un seul parcours complet), **O(n)** si `k > n` (arrêt dès que `fast == NULL` après *n* pas).
  - **Espace auxiliaire** : **O(1)** (deux pointeurs locaux, aucune inversion ni tableau).
- **Suppression des doublons d'ID (`list_remove_duplicates`, `src/advanced.c`)** :
  - Pour chaque nœud `current`, un pointeur `scan` parcourt les nœuds précédents de `head` jusqu'à `current` pour vérifier si `current->patient.id` est déjà apparu.
  - Si oui, `current` est déchaîné et libéré (`free(current)`), conservant toujours la **première occurrence**.
  - **Temps** : **O(n²)** pire cas (tous les IDs distincts : `n(n - 1) / 2` comparaisons), **Ω(n)** meilleur cas (tous les nœuds après `head` ont le même ID que `head`, arrêt de `scan` en 1 comparaison).
  - **Espace auxiliaire** : **O(1)** (respect strict de la contrainte sans structure auxiliaire).

---

#### Q15. Sauvegarde / chargement — complexité ?

- **Sauvegarde (`storage_save`, `src/storage.c`)** :
  - Valide les 4 listes (`save_validate_list`) puis écrit l'en-tête (`# URGENCES+ save v1`, `# seq=...`, `# minutes=...`, colonnes CSV) et chaque patient ligne par ligne (`write_rows`).
  - **Temps** : **Θ(N)** (où `N = n_w + n_h + n_1 + n_2`).
  - **Espace auxiliaire** : **O(1)**.
- **Chargement (`storage_load`, `src/storage.c`)** :
  - Lit le fichier ligne par ligne dans des listes temporaires (`tmp_waiting`, `tmp_history`, `tmp_aux1`, `tmp_aux2`).
  - Pour chacune des *p* lignes valides (sur *L* lignes totales) : vérifie l'unicité d'ID dans les 4 listes temporaires (`list_has_id_any`, **O(k)** sur *k* éléments déjà chargés), puis insère par `list_insert_sorted` (**O(k)** pour `W`/`1`/`2`) ou `list_append` (**O(1)** pour `H`).
  - Les lignes corrompues sont ignorées avec rappel d'avertissement (`warn_cb`). En cas d'erreur d'E/S, d'en-tête corrompu ou de manque mémoire, les listes temporaires sont libérées et les données courantes restent intactes (commit atomique).
  - **Temps** : **O(p² + L)** pire cas (dominé par la vérification de doublon et l'insertion triée sur *p* lignes valides).
  - **Espace auxiliaire** : **O(p)** pour les nouveaux nœuds chargés (les anciens nœuds sont libérés au commit).

---

### C. Tableau récapitulatif

| Opération | Meilleur cas | Pire cas (temps) | Espace auxiliaire | Remarque |
|---|---|---|---|---|
| 1. Enregistrer (insertion triée + auto-ID) | Ω(1) *(insertion)* / Ω(N) *(unicité)* | **O(N)** *(ou O(n) file seule)* | **O(1)** | +1 `Node` (`malloc`), auto-ID si vide |
| 2. Prise en charge (`pop head` → historique) | Θ(1) | **Θ(1)** | **O(1)** | Cellule réutilisée, sans `malloc` |
| 3. Supprimer par ID | Ω(1) | **O(N)** *(ou O(n) par liste)* | **O(1)** | `free(node)` |
| 4. Changer urgence (`seq` conservé) | Ω(1) | **O(n)** | **O(1)** | Détachement + réinsertion, sans `malloc` |
| 5. Rechercher par ID | Ω(1) | **O(N)** | **O(1)** | Lecture seule sur les 4 listes |
| 6. Afficher la file | Θ(n) | **Θ(n)** | **O(1)** | Calcul d'attente cumulé à la volée |
| 7. Compter les patients | Θ(1) | **Θ(1)** | **O(1)** | Champ `count` maintenu |
| 8. Scinder (`split` N1 / N2–N3) | Θ(n) | **Θ(n)** | **O(1)** | Cellules réutilisées, stable, sans `malloc` |
| 9. Fusionner (`merge` trié + dédoublonnage) | Ω(n + m) | **O(n + m)** attendu *(O((n+m)²) si saturation)* | **O(1)** tas | `IdSet` fixe sur pile, doublons `free` |
| 10. k-ième depuis la fin | Θ(n) *(Ω(1) si vide)* | **Θ(n)** | **O(1)** | Deux pointeurs, 1 parcours |
| 11. Supprimer les doublons d'ID | Ω(n) | **O(n²)** | **O(1)** | Garde la 1ère occurrence |
| 12. Statistiques | Θ(n_w + n_h) | **Θ(n_w + n_h)** | **O(1)** | Structure `Stats` fixe |
| 13. Sauvegarder (CSV) | Θ(N) | **Θ(N)** | **O(1)** | 4 listes + `seq` + durées |
| 14. Charger (CSV) | Ω(p + L) | **O(p² + L)** | **O(p)** | Validation + commit atomique |
| 15. Quitter (libération mémoire) | Θ(N + u + l) | **Θ(N + u + l)** | **O(1)** | Libère listes, pile `undo` (*u*) et `log` (*l*) |

#### Structures bonus associées
- **Pile d'annulation (`UndoStack`, `src/app.c`)** : liste chaînée LIFO ; `undo_push` et `undo_pop` en **O(1)**, `undo_clear` en **Θ(u)**.
- **Journal d'audit (`LogList`, `src/app.c`)** : liste chaînée FIFO avec `head`/`tail` ; `log_add` en **O(1)**, affichage et `log_clear` en **Θ(l)**.
- **Synchronisation auto-ID (`app_sync_next_id`, `src/app.c`)** : appelée après chargement CSV ou démo pour recalculer `next_id = max_id + 1` en **Θ(N)** temps et **O(1)** espace.

---

### D. Justification des choix d'architecture

1. **Liste chaînée simple imposée** : l'absence de pointeur `prev` impose un parcours pour retrouver le prédécesseur lors d'une suppression ou d'un repositionnement (`list_find_prev`), mais réduit l'empreinte mémoire et simplifie les invariants. L'ajout de `tail` et `count` dans `List` garantit **O(1)** pour les ajouts en queue et le comptage.
2. **Compteur `seq` global** : assure un départage FIFO strict, indépendant de la précision à la minute de `hh:mm`, et préservé lors des changements d'urgence et des opérations `undo`.
3. **Zéro tableau de patients** : toutes les collections de patients (`waiting`, `history`, `aux1`, `aux2`) sont des `List` dynamiques. Les seules structures de taille fixe sont des compteurs statistiques (`Stats`), la table de hachage d'IDs sur pile pour la fusion (`IdSet`), et les tables de chaînes d'interface (`STRINGS`).
4. **Gestion mémoire rigoureuse** : chaque `malloc` (`node_create`, `undo_push`, `log_add`) possède un chemin de libération symétrique (`list_delete_get`, `list_pop_head`, `list_merge_sorted` sur doublon, `list_remove_duplicates`, `list_clear`, `undo_clear`, `log_clear`, `app_destroy`, et nettoyage des listes temporaires en cas d'échec de `storage_load`).
