/*
 * trie.c - Trie (prefix tree) for lowercase words
 *
 * IDEA
 *   Instead of storing whole words, store one letter per edge.  Words that
 *   share a prefix share the path for that prefix.  A flag marks nodes
 *   where a word ends.
 *
 *   words: car, cat, cart, dog
 *
 *     (root)
 *     ├─ c
 *     │  └─ a
 *     │     ├─ r *        * = a word ends here
 *     │     │  └─ t *
 *     │     └─ t *
 *     └─ d
 *        └─ o
 *           └─ g *
 *
 *   Looking up a word of length L follows L edges, no matter how many
 *   words are stored.  Each node also counts how many words pass through
 *   it, so "how many words start with 'ca'?" is just a walk + one read.
 *
 * COST  (L = length of the word or prefix)
 *   insert / find / remove ..... O(L)
 *   count words with prefix .... O(L)
 *   list words with prefix ..... O(L + size of the output subtree)
 *
 * TRADE-OFFS
 *   + Prefix queries (autocomplete, spell-check, IP routing) that hash
 *     tables simply cannot answer.
 *   + Keys come out in sorted order.
 *   - Memory hungry: every node here holds 26 pointers (208+ bytes) even
 *     if only one is used.  Compressed tries (radix trees) merge chains of
 *     single-child nodes to fix this.
 */
#include "ds/trie.h"
#include "common/util.h"

#include <string.h>

static TrieNode *node_new(Trie *t)
{
    t->nodes++;
    return xcalloc(1, sizeof(TrieNode));   /* all children NULL */
}

static size_t free_subtree(TrieNode *n)
{
    if (!n) return 0;
    size_t freed = 1;
    for (int i = 0; i < TRIE_ALPHABET; i++)
        freed += free_subtree(n->child[i]);
    free(n);
    return freed;
}

static int valid_word(const char *w)
{
    if (!*w) return 0;
    for (; *w; w++)
        if (*w < 'a' || *w > 'z') return 0;
    return 1;
}

void trie_init(Trie *t)
{
    t->nodes = 0;
    t->words = 0;
    t->root = node_new(t);
}

void trie_free(Trie *t)
{
    free_subtree(t->root);
    t->root = NULL;
    t->nodes = t->words = 0;
}

const TrieNode *trie_find_node(const Trie *t, const char *prefix)
{
    const TrieNode *n = t->root;
    for (const char *p = prefix; *p && n; p++) {
        if (*p < 'a' || *p > 'z') return NULL;
        n = n->child[*p - 'a'];          /* follow the edge for this letter */
    }
    return n;
}

int trie_contains(const Trie *t, const char *word)
{
    const TrieNode *n = trie_find_node(t, word);
    return n && n->is_word;
}

int trie_insert(Trie *t, const char *word)
{
    if (!valid_word(word)) return -1;
    if (trie_contains(t, word)) return 0;

    TrieNode *n = t->root;
    n->prefix_count++;
    for (const char *p = word; *p; p++) {
        int c = *p - 'a';
        if (!n->child[c])
            n->child[c] = node_new(t);   /* create the missing edge */
        n = n->child[c];
        n->prefix_count++;
    }
    n->is_word = 1;
    t->words++;
    return 1;
}

/*
 * Walk the word's path decrementing counts.  The moment a child's count
 * drops to zero, no other word uses that branch: free it and stop.
 */
int trie_remove(Trie *t, const char *word)
{
    if (!trie_contains(t, word)) return 0;

    TrieNode *n = t->root;
    n->prefix_count--;
    for (const char *p = word; *p; p++) {
        int c = *p - 'a';
        TrieNode *next = n->child[c];
        if (--next->prefix_count == 0) {
            t->nodes -= free_subtree(next);
            n->child[c] = NULL;
            t->words--;
            return 1;
        }
        n = next;
    }
    n->is_word = 0;         /* path still used by longer words */
    t->words--;
    return 1;
}

int trie_count_prefix(const Trie *t, const char *prefix)
{
    const TrieNode *n = trie_find_node(t, prefix);
    return n ? n->prefix_count : 0;
}

/* Depth-first walk, children in a..z order, building the word in buf. */
static void collect_rec(const TrieNode *n, char *buf, size_t len,
                        TrieVisit fn, void *user, int *left)
{
    if (*left <= 0) return;
    if (n->is_word) {
        buf[len] = '\0';
        fn(buf, user);
        (*left)--;
    }
    if (len >= 62) return;
    for (int c = 0; c < TRIE_ALPHABET; c++) {
        if (n->child[c]) {
            buf[len] = (char)('a' + c);
            collect_rec(n->child[c], buf, len + 1, fn, user, left);
        }
    }
}

int trie_collect(const Trie *t, const char *prefix, TrieVisit fn, void *user, int max)
{
    const TrieNode *n = trie_find_node(t, prefix);
    if (!n) return 0;
    char buf[64];
    size_t len = strlen(prefix);
    if (len >= 62) return 0;
    memcpy(buf, prefix, len);
    int left = max;
    collect_rec(n, buf, len, fn, user, &left);
    return max - left;
}
