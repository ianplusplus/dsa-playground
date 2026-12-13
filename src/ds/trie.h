#ifndef TRIE_H
#define TRIE_H

#include <stddef.h>

#define TRIE_ALPHABET 26   /* lowercase a-z only, to keep it simple */

typedef struct TrieNode {
    struct TrieNode *child[TRIE_ALPHABET];
    int              is_word;       /* a word ends exactly here         */
    int              prefix_count;  /* words passing through this node  */
} TrieNode;

typedef struct {
    TrieNode *root;
    size_t    words;
    size_t    nodes;
} Trie;

typedef void (*TrieVisit)(const char *word, void *user);

void trie_init(Trie *t);
void trie_free(Trie *t);
int  trie_insert(Trie *t, const char *word);       /* 1 new, 0 dup, -1 bad chars */
int  trie_contains(const Trie *t, const char *word);
int  trie_remove(Trie *t, const char *word);        /* 1 = removed */
int  trie_count_prefix(const Trie *t, const char *prefix);
const TrieNode *trie_find_node(const Trie *t, const char *prefix);
/* Calls fn for up to `max` words starting with prefix, in alphabetical order. */
int  trie_collect(const Trie *t, const char *prefix, TrieVisit fn, void *user, int max);

#endif
