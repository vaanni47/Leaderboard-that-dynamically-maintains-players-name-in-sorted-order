#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── AVL node ── */
#define ZZ 64          /* max name length */
#define HH 1021        /* hash table buckets (prime) */

typedef struct qq {
    char   nm[ZZ];     /* player name  */
    int    sc;         /* score        */
    int    ht;         /* avl height   */
    int    sz;         /* subtree size */
    struct qq *lc, *rc;/* left, right child */
} qq;

/* ── Hash map: name -> node ptr ── */
typedef struct hh { char nm[ZZ]; qq *nd; struct hh *nx; } hh;
static hh *ht[HH];

/* ─────────── hash map helpers ─────────── */
static unsigned ww(const char *s) {
    unsigned v = 5381;
    while (*s) v = v * 33 ^ (unsigned char)*s++;
    return v % HH;
}
static void hput(const char *k, qq *p) {
    unsigned b = ww(k);
    hh *e = malloc(sizeof *e);
    strncpy(e->nm, k, ZZ-1); e->nm[ZZ-1]=0;
    e->nd = p; e->nx = ht[b]; ht[b] = e;
}
static qq **hget(const char *k) {
    unsigned b = ww(k);
    for (hh *e = ht[b]; e; e = e->nx)
        if (!strcmp(e->nm, k)) return &e->nd;
    return NULL;
}
static void hdel(const char *k) {
    unsigned b = ww(k);
    hh **pp = &ht[b];
    while (*pp) {
        if (!strcmp((*pp)->nm, k)) {
            hh *tmp = *pp; *pp = tmp->nx; free(tmp); return;
        }
        pp = &(*pp)->nx;
    }
}

/* ─────────── AVL helpers ─────────── */
static int gh(qq *n)  { return n ? n->ht : 0; }
static int gs(qq *n)  { return n ? n->sz : 0; }
static int mx(int a, int b) { return a>b?a:b; }
static void fix(qq *n) {
    if (!n) return;
    n->ht = 1 + mx(gh(n->lc), gh(n->rc));
    n->sz = 1 + gs(n->lc) + gs(n->rc);
}
static int bf(qq *n) { return n ? gh(n->lc) - gh(n->rc) : 0; }

/* right rotation */
static qq *rr(qq *y) {
    qq *x = y->lc, *t = x->rc;
    x->rc = y; y->lc = t;
    fix(y); fix(x);
    return x;
}
/* left rotation */
static qq *lr(qq *x) {
    qq *y = x->rc, *t = y->lc;
    y->lc = x; x->rc = t;
    fix(x); fix(y);
    return y;
}
/* balancing a node after insert/delete */
static qq *bal(qq *n) {
    fix(n);
    int b = bf(n);
    if (b > 1) {
        if (bf(n->lc) < 0) n->lc = lr(n->lc);
        return rr(n);
    }
    if (b < -1) {
        if (bf(n->rc) > 0) n->rc = rr(n->rc);
        return lr(n);
    }
    return n;
}

/* ─────────── BST insert (ordered by score DESC, then name ASC) ─────────── */
static int cmp(qq *a, qq *b) {
    if (a->sc != b->sc) return b->sc - a->sc;   /* higher score = left */
    return strcmp(a->nm, b->nm);
}
static qq *ins(qq *r, qq *nd) {
    if (!r) return nd;
    if (cmp(nd, r) < 0) r->lc = ins(r->lc, nd);
    else                 r->rc = ins(r->rc, nd);
    return bal(r);
}

/* find leftmost (highest score) */
static qq *lft(qq *n) { return n->lc ? lft(n->lc) : n; }

/* delete a specific node by pointer identity */
static qq *del(qq *r, qq *target) {
    if (!r) return NULL;
    int c = cmp(target, r);
    if (c < 0)      r->lc = del(r->lc, target);
    else if (c > 0) r->rc = del(r->rc, target);
    else {
        /* found — handle same-key duplicates by pointer check */
        if (r != target) {
            if (cmp(target,r)==0 && r->lc)
                 r->lc = del(r->lc, target);
            else r->rc = del(r->rc, target);
        } else {
            if (!r->lc) return r->rc;
            if (!r->rc) return r->lc;
            qq *mn = lft(r->rc);
            r->rc = del(r->rc, mn);
            mn->lc = r->lc; mn->rc = r->rc;
            fix(mn);
            return bal(mn);
        }
    }
    return bal(r);
}

/* ─────────── Global root ─────────── */
static qq *rt = NULL;

/* ─────────── Public API ─────────── */

/* add a new player with score 0 */
void lb_add(const char *name) {
    if (hget(name)) return;          /* already exists */
    qq *nd = calloc(1, sizeof *nd);
    strncpy(nd->nm, name, ZZ-1);
    nd->sc = 0; nd->ht = 1; nd->sz = 1;
    hput(name, nd);
    rt = ins(rt, nd);
}

/* update score (delta can be negative) */
void lb_update(const char *name, int delta) {
    qq **pp = hget(name);
    if (!pp) return;
    qq *nd = *pp;
    rt = del(rt, nd);         /* remove from tree  */
    nd->sc += delta;          /* mutate score       */
    nd->ht = 1; nd->sz = 1;
    nd->lc = nd->rc = NULL;
    rt = ins(rt, nd);         /* reinsert           */
}

/* set absolute score */
void lb_set(const char *name, int score) {
    qq **pp = hget(name);
    if (!pp) return;
    qq *nd = *pp;
    lb_update(name, score - nd->sc);
}

/* get rank of a player (1 = highest score) — O(log n) */
int lb_rank(const char *name) {
    qq **pp = hget(name);
    if (!pp) return -1;
    qq *target = *pp;
    /* walk tree, counting nodes with strictly better key */
    int rank = 1;
    qq *cur = rt;
    while (cur) {
        if (cmp(target, cur) < 0) {          /* target is better → go left */
            cur = cur->lc;
        } else if (cmp(target, cur) > 0) {   /* target is worse → skip left subtree + cur */
            rank += gs(cur->lc) + 1;
            cur = cur->rc;
        } else {                             /* same key bucket */
            rank += gs(cur->lc);
            if (cur == target) break;
            rank++;                          /* cur itself is ahead */
            cur = cur->rc;
        }
    }
    return rank;
}

/* top-k players written into out[] — O(k + log n) */
int lb_topk(int k, char out[][ZZ], int *scores) {
    int cnt = 0;
    /* iterative in-order traversal (tree is sorted DESC) */
    qq *stk[64]; int top = 0;
    qq *cur = rt;
    while ((cur || top) && cnt < k) {
        while (cur) { stk[top++] = cur; cur = cur->lc; }
        cur = stk[--top];
        if (out)    strncpy(out[cnt], cur->nm, ZZ-1);
        if (scores) scores[cnt] = cur->sc;
        cnt++;
        cur = cur->rc;
    }
    return cnt;
}

/* get score of player */
int lb_score(const char *name) {
    qq **pp = hget(name);
    return pp ? (*pp)->sc : -1;
}

/* remove player entirely */
void lb_remove(const char *name) {
    qq **pp = hget(name);
    if (!pp) return;
    qq *nd = *pp;
    rt = del(rt, nd);
    hdel(name);
    free(nd);
}

/* ─────────── Demo ─────────── */
int main(void) {
    lb_add("zz1"); lb_add("aa2"); lb_add("mm3");
    lb_add("pp4"); lb_add("qq5");

    lb_set("zz1", 850);
    lb_set("aa2", 1200);
    lb_set("mm3", 730);
    lb_set("pp4", 1200);   /* tie with aa2 */
    lb_set("qq5", 990);

    printf("=== Leaderboard ===\n");
    char names[10][ZZ]; int sc[10];
    int n = lb_topk(5, names, sc);
    for (int i = 0; i < n; i++)
        printf(" #%d  %-6s  %d\n", i+1, names[i], sc[i]);

    printf("\nRank of zz1: %d\n", lb_rank("zz1"));
    printf("Rank of aa2: %d\n",  lb_rank("aa2"));

    lb_update("zz1", 500);   /* zz1 jumps to 1350 */
    printf("\nAfter zz1 +500:\n");
    n = lb_topk(3, names, sc);
    for (int i = 0; i < n; i++)
        printf(" #%d  %-6s  %d\n", i+1, names[i], sc[i]);

    return 0;
}