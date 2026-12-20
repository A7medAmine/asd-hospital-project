# Partie 4 — Rapport de complexité (URGENCES+)

Ce rapport répond aux questions de compréhension (6) et d'analyse (9) demandées en Partie 4. Les complexités sont exprimées en notation **O(.)** ; *n* désigne le nombre de patients dans la liste concernée (file d'attente ou historique), *m* la taille de la seconde liste lors d'une fusion.

## A. Questions de compréhension (6)

### Q1. Qu'est-ce qu'une liste chaînée simple ? Quelle différence avec un tableau ?
Une liste chaînée simple est une structure dynamique composée de nœuds. Chaque nœud contient une donnée (`Patient`) et un pointeur `next` vers le nœud suivant ; le dernier pointe vers `NULL`. L'accès se fait depuis `head` (et ici aussi `tail`).  
Différences avec un tableau : taille dynamique (pas de capacité fixe), insertion/suppression locale en O(1) une fois la position connue (pas de décalage), mais accès indexé impossible en O(1) (il faut parcourir depuis `head`, O(k)). La mémoire n'est pas contiguë.

### Q2. Qu'est-ce qu'un nœud ? Rôle de `head` et `tail` ?
Un nœud (`struct Node`) contient le patient et `next`. `head` pointe sur le premier élément (prochain patient à traiter, priorité maximale). `tail` pointe sur le dernier, ce qui permet un ajout en fin en O(1) (utilisé pour l'historique et lors de la fusion). Si la liste est vide, `head == tail == NULL`.

### Q3. Comment fonctionne l'insertion triée par priorité ? Et en cas d'égalité ?
On parcourt la liste depuis `head` tant que le nœud courant a une priorité « meilleure ou égale » selon le comparateur, puis on insère la nouvelle cellule avant le premier nœud de priorité inférieure.  
Comparateur : d'abord `urgence` (1 < 2 < 3, donc 1 passe avant), puis `seq` croissant (FIFO à priorité égale). Cas limites gérés : liste vide, insertion en tête, insertion au milieu, insertion en queue (mise à jour de `tail`).

### Q4. Pourquoi utiliser un compteur `seq` strictement croissant comme départage FIFO ?
L'heure d'arrivée `hh:mm` a une granularité d'une minute (collisions possibles) et ne garantit pas l'ordre d'enregistrement réel. `seq` est un compteur global monotone attribué à l'enregistrement (`++seq`) : il fournit un ordre total strict, stable, indépendant de l'horloge, et il est conservé lors d'un changement d'urgence (le patient garde sa place FIFO dans son nouveau niveau).

### Q5. Pourquoi ne peut-on pas accéder directement au k-ième depuis la fin ? Comment fait la technique des deux pointeurs ?
Une liste simple n'a pas d'index ni de pointeur `prev` : pour connaître le « k-ième depuis la fin », il faut connaître la longueur ou atteindre la fin. La technique des deux pointeurs : on avance `fast` de *k* nœuds, puis on avance `fast` et `slow` ensemble jusqu'à `fast == NULL`. `slow` est alors à *k* nœuds de la fin. Un seul parcours, pas de tableau, pas d'inversion.  
Cas : k=1 → dernier ; k=n → tête ; k>n ou k==0 → erreur.

### Q6. Qu'est-ce que la stabilité lors d'un split/merge ? Pourquoi réutiliser les cellules ?
La stabilité conserve l'ordre relatif des éléments ayant une clé équivalente (ici même niveau / même position relative). Le split parcourt la liste source déjà triée et rattache chaque cellule en fin de `liste1` ou `liste2` : l'ordre est donc préservé.  
Réutiliser les cellules (`list_append_node`) signifie déplacer les pointeurs des nœuds existants sans `malloc` : O(1) mémoire supplémentaire, aucun risque de fuite, et la liste source est vidée proprement.

## B. Questions d'analyse (9)

### Q7. Enregistrement d'un patient (insertion triée) — complexité ?
- Vérification doublon d'ID dans les 4 listes : O(n_w + n_h + n_1 + n_2) (parcours linéaire). Dans le cas courant (file seule) O(n).
- Insertion triée : parcours jusqu'à la position + insertion O(1) → O(n) pire cas (fin), O(1) meilleur cas (tête, niveau 1).
- **Temps : O(n)** pire cas. **Espace auxiliaire : O(1)** (un nœud alloué).

### Q8. Prise en charge du patient suivant — complexité ?
La liste est déjà triée : le prochain patient est `head`. On détache `head` (mise à jour `head/next/tail/count`) et on l'ajoute en fin d'historique via `tail`. Aucune allocation.  
- **Temps : O(1)**. **Espace auxiliaire : O(1)**.

### Q9. Suppression par ID / recherche par ID — complexité ?
Recherche linéaire du nœud et de son précédent : O(n). Suppression : mise à jour de pointeurs + `free` O(1). La recherche seule ne libère rien.  
- **Temps : O(n)** pire/moyen, O(1) meilleur (tête). **Espace auxiliaire : O(1)**.

### Q10. Changement d'urgence (repositionnement par `seq` original) — complexité ?
On localise le nœud O(n), on le détache O(1) (cas tête/milieu/queue), on modifie `urgence` en conservant `seq`, puis on réinsère la même cellule par insertion triée O(n). Aucun `malloc`/`free`.  
- **Temps : O(n)** (détachement + réinsertion). **Espace auxiliaire : O(1)**.

### Q11. Affichage / comptage / statistiques — complexité ?
- Affichage : parcourt la liste une fois → O(n) temps, O(1) espace.
- Comptage : `count` est maintenu → O(1) temps, O(1) espace (l'affichage complet est O(n)).
- Statistiques : un parcours de la file + un parcours de l'historique, compteurs fixes par niveau/service → O(n + h) temps, O(1) espace (structure `Stats` de taille constante).

### Q12. Scission (split) en liste1/liste2 — complexité ?
Un seul parcours de la liste source. Pour chaque cellule : sauvegarde `next`, détache, `append_node` dans la liste cible (O(1) grâce à `tail`). Cellules réutilisées, ordre stable, source vidée.  
- **Temps : O(n)**. **Espace auxiliaire : O(1)** (aucune allocation).

### Q13. Fusion de deux listes triées avec suppression de doublons d'ID — complexité ?
Tri-fusion classique à deux pointeurs (`a`, `b`) : à chaque étape on choisit le plus petit selon (urgence, seq), on détache la cellule et on l'ajoute au résultat. Doublon d'ID détecté via une table de hachage à adressage ouvert de taille fixe (4099 cases, pile) : test/ajout O(1) attendu. Cellule doublon libérée avec `free`.  
- **Temps : O(n + m)** attendu (pire cas pathologique de hachage très improbable ; repli linéaire O(k) par test uniquement si table pleine). **Espace auxiliaire : O(1)** heap supplémentaire (table fixe sur la pile) + cellules réutilisées.

### Q14. k-ième depuis la fin / suppression des doublons — complexité ?
- k-ième depuis la fin (deux pointeurs) : avance `fast` de k puis avance les deux jusqu'à la fin → un parcours. **Temps : O(n)**, **Espace : O(1)**.
- Suppression des doublons (garder la première occurrence) : pour chaque nœud, on vérifie l'existence du même ID parmi les nœuds précédents (scan de `head` à `cur`) ; doublon détaché et `free`. **Temps : O(n^2)** pire cas, **Espace auxiliaire : O(1)** (conforme à la contrainte).

### Q15. Sauvegarde / chargement — complexité ?
- Sauvegarde : parcours des 4 listes et écriture ligne par ligne → **O(n + h + a1 + a2)** temps, **O(1)** espace auxiliaire.
- Chargement : lecture ligne par ligne. Pour chaque ligne valide on vérifie le doublon d'ID dans les listes temporaires (O(k) sur la taille courante k) puis insertion triée O(k) pour W/L1/L2 ou append O(1) pour H. Reconstruction totale pire cas **O(p^2)** pour *p* lignes valides (dominée par la vérification de doublon + insertion triée). **Espace : O(p)** pour les nœuds chargés (les anciens sont libérés après commit). Les lignes corrompues sont ignorées avec avertissement ; en cas d'erreur d'en-tête/E/S, les données courantes sont conservées.

## C. Tableau récapitulatif

| Opération | Temps (pire cas) | Espace auxiliaire | Remarque |
|---|---:|---:|---|
| 1. Enregistrer (insertion triée) | O(n) | O(1) | +1 malloc |
| 2. Prise en charge (pop head) | O(1) | O(1) | déplacement de cellule, sans malloc |
| 3. Supprimer par ID | O(n) | O(1) | free |
| 4. Changer urgence | O(n) | O(1) | détachage + réinsertion, sans malloc |
| 5. Rechercher par ID | O(n) | O(1) | lecture seule |
| 6. Afficher | O(n) | O(1) | — |
| 7. Compter | O(1) | O(1) | compteur maintenu |
| 8. Split N1 / N2-N3 | O(n) | O(1) | réutilisation cellules, stable |
| 9. Merge trié (2 listes) | O(n+m) | O(1) heap | doublons ID libérés |
| 10. k-ième depuis la fin | O(n) | O(1) | deux pointeurs |
| 11. Dédoublonnage | O(n^2) | O(1) | garde 1ère occurrence |
| 12. Statistiques | O(n+h) | O(1) | compteurs fixes |
| 13. Sauvegarde | O(n+h+a1+a2) | O(1) | CSV + en-tête |
| 14. Chargement | O(p^2) | O(p) | validation + insertion triée |
| 15. Quitter | O(n+h+a1+a2) | O(1) | libération complète |

## D. Justification des choix

- **Liste simple** imposée : pas d'accès arrière, donc les opérations « avant/après » utilisent le précédent (parcours). `tail` est conservé pour O(1) en append.
- **`seq` global** : départage FIFO strict, stable après changement d'urgence.
- **Aucun tableau de patients** : seules des structures de taille fixe existent (compteurs stats, table de hachage d'IDs fixe pour la fusion, table de chaînes UI).
- **Mémoire** : chaque `malloc` de nœud/enregistrement a un chemin `free` (suppression, merge doublon, clear, destroy, échec de chargement).
