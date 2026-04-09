# AVL Leaderboard

A dynamic leaderboard implemented in C using an **augmented AVL tree** paired with a **hash map**. Supports frequent score updates and efficient rank queries — all core operations run in **O(log n)** time.

---

## Data Structure

The leaderboard uses two complementary structures:

| Structure | Role |
|---|---|
| Augmented AVL tree | Maintains players in sorted score order; enables O(log n) rank queries via subtree sizes |
| Hash map (chaining) | Maps player name → node pointer for O(1) lookup before any tree operation |

Each AVL node stores: `name`, `score`, `height`, `subtree_size`, and left/right child pointers.

The tree is ordered **descending by score**, with **ascending name** as a tiebreaker — this guarantees unique keys even when scores are equal.

---

## Complexity

| Operation | Time | Space |
|---|---|---|
| Add player | O(log n) | O(1) |
| Update score | O(log n) | O(1) |
| Get player rank | O(log n) | O(1) |
| Top-k players | O(k + log n) | O(log n) stack |
| Remove player | O(log n) | O(1) |
| **Overall space** | — | **O(n)** |

---

## API

```c
void lb_add(const char *name);             // add a new player (score 0)
void lb_update(const char *name, int delta); // add delta to player's score
void lb_set(const char *name, int score);  // set absolute score
int  lb_rank(const char *name);            // get rank (1 = highest score)
int  lb_topk(int k, char out[][64], int *scores); // fill top-k arrays
int  lb_score(const char *name);           // get current score
void lb_remove(const char *name);          // remove player entirely
```

---

## Build & Run

**Requirements:** GCC (any version), Make (optional)

```bash
# With Make
make
./leaderboard

# Without Make
gcc -Wall -O2 -o leaderboard leaderboard.c
./leaderboard
```

**Makefile included:**

```makefile
CC     = gcc
CFLAGS = -Wall -O2

leaderboard: leaderboard.c
	$(CC) $(CFLAGS) -o leaderboard leaderboard.c

clean:
	rm -f leaderboard
```

---

## Example Output

```
=== Leaderboard ===
 #1  zz1     1350
 #2  aa2     1200
 #3  pp4     1200
 #4  qq5     990
 #5  mm3     730

Rank of zz1: 1
Rank of aa2: 2

After zz1 +500:
 #1  zz1     1350
 #2  aa2     1200
 #3  pp4     1200
```

---

## How It Works

**Score update** (`lb_update`):
1. Hash map lookup → O(1) to get node pointer
2. Remove node from AVL tree using old score → O(log n)
3. Mutate score on the now-detached node
4. Reinsert into AVL tree → O(log n), tree rebalances automatically

**Rank query** (`lb_rank`):  
Walks root → target node. At each node, if the target is in the right subtree, the entire left subtree + current node are ranked higher — their count is added via `subtree_size`. Total walk is O(log n).

**Top-k** (`lb_topk`):  
Iterative in-order traversal with an explicit stack. Reaches the highest-ranked node in O(log n), then steps through k nodes one by one.

---

## Why AVL over alternatives?

- **vs sorted array** — array updates are O(n) due to shifting; AVL is O(log n)
- **vs max-heap** — heaps cannot answer arbitrary rank queries efficiently
- **vs plain BST** — BST degrades to O(n) on sorted inserts (common in leaderboards); AVL guarantees O(log n) always
- **vs red-black tree** — AVL has stricter balance (height ≤ 1.44 log n), giving faster lookups; suitable when reads are as frequent as writes

---

## License

MIT
