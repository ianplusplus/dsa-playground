/*
 * demo_trie.c - Interactive view of ds/trie.c
 */
#include "viz/demos.h"
#include "viz/draw.h"
#include "ds/trie.h"

#include <stdio.h>
#include <string.h>

static const OpCost OPS[] = {
    { "insert / find / remove word", "O(L)   L = word length" },
    { "count words with prefix",     "O(L)" },
    { "list words with prefix",      "O(L + output)" },
    { "memory",                      "one node per distinct prefix (26 pointers each here)" },
};

static const InfoCard CARD = {
    "Trie (prefix tree)", "src/ds/trie.c",
    "Words are stored one letter per edge, so words with a common prefix share a path. "
    "Lookup time depends only on the word's length, not on how many words are stored, "
    "and every prefix query is a single walk down the tree.",
    OPS, sizeof OPS / sizeof OPS[0],
    "Autocomplete, spell checking, word games, IP routing tables (binary tries), and any "
    "time you need 'all keys starting with ...' or sorted string keys.",
    "You only need exact lookups (a hash table uses far less memory), or the alphabet is "
    "huge and sparse (use a compressed/radix trie or a hash map per node)."
};

static void draw_rec(const TrieNode *n, char *prefix, size_t plen, char *word, size_t wlen,
                     const char *hot, int depth, int *lines)
{
    if (*lines > 60) return;
    int kids[TRIE_ALPHABET], count = 0;
    for (int c = 0; c < TRIE_ALPHABET; c++) if (n->child[c]) kids[count++] = c;

    for (int i = 0; i < count; i++) {
        int c = kids[i], last = i == count - 1;
        const TrieNode *child = n->child[c];
        word[wlen] = (char)('a' + c);
        word[wlen + 1] = '\0';
        int on_path = hot && strncmp(hot, word, wlen + 1) == 0 && strlen(hot) >= wlen + 1;

        printf("  %s%s%s%s%s ", C_GRAY, prefix, ui_glyph(last ? G_BL : G_TEE_RIGHT),
               ui_glyph(G_H), C_RESET);
        printf("%s%s%c%s", on_path ? C_YELLOW : "", on_path ? C_BOLD : "", 'a' + c, C_RESET);
        if (child->is_word) printf(" %s* %s%s", C_GREEN, word, C_RESET);
        printf("  %s(%d)%s\n", C_GRAY, child->prefix_count, C_RESET);
        (*lines)++;

        if (*lines > 60) { printf("  %s... (more not shown)%s\n", C_GRAY, C_RESET); return; }
        if (plen + 8 < 256 && depth < 30) {
            const char *seg = last ? "   " : ui_glyph(G_V);
            size_t add = strlen(seg);
            memcpy(prefix + plen, seg, add);
            if (!last) { prefix[plen + add] = ' '; prefix[plen + add + 1] = ' '; add += 2; }
            prefix[plen + add] = '\0';
            draw_rec(child, prefix, plen + add, word, wlen + 1, hot, depth + 1, lines);
            prefix[plen] = '\0';
        }
    }
}

typedef struct { char buf[400]; size_t len; } Out;
static void collect(const char *w, void *user)
{
    Out *o = user;
    if (o->len < sizeof o->buf - 40)
        o->len += (size_t)snprintf(o->buf + o->len, sizeof o->buf - o->len, "%s ", w);
}

void demo_trie(void)
{
    static const char *SAMPLE[] = {
        "car", "card", "care", "careful", "cart", "cat", "dog", "dodge", "door", "do", "tree", "trie", "try"
    };
    Trie t;
    trie_init(&t);
    for (int i = 0; i < 7; i++) trie_insert(&t, SAMPLE[i]);

    char status[600] = "Shared prefixes share nodes. Try 'pre car' for autocomplete, "
                       "'add cartoon', or 'load' for more words. (n) = words below that node.";
    char hot[64] = "";
    Cmd cmd;

    for (;;) {
        ui_clear();
        ui_title("Trie (prefix tree)", "one letter per edge   (src/ds/trie.c)");
        printf("  words = %s%zu%s   nodes = %s%zu%s   memory ~ %zu bytes (%zu bytes per node)\n\n",
               C_BOLD, t.words, C_RESET, C_BOLD, t.nodes, C_RESET,
               t.nodes * sizeof(TrieNode), sizeof(TrieNode));
        printf("  %s(root)%s  %s(%d)%s\n", C_BOLD, C_RESET, C_GRAY, t.root->prefix_count, C_RESET);
        char prefix[256] = "", word[64] = "";
        int lines = 0;
        draw_rec(t.root, prefix, 0, word, 0, hot[0] ? hot : NULL, 0, &lines);
        hot[0] = '\0';

        demo_prompt(&cmd, status, "add <word> | del <word> | has <word> | pre <prefix> | load | clear");
        if (cmd_is(&cmd, "q")) break;
        else if (cmd_is(&cmd, "?")) demo_show_card(&CARD);
        else if (cmd_is(&cmd, "add") && cmd.argc > 1) {
            size_t before = t.nodes;
            int r = trie_insert(&t, cmd.argv[1]);
            if (r < 0) snprintf(status, sizeof status, "Only lowercase a-z words, please.");
            else if (r == 0) snprintf(status, sizeof status, "'%s' is already stored.", cmd.argv[1]);
            else {
                snprintf(hot, sizeof hot, "%s", cmd.argv[1]);
                snprintf(status, sizeof status, "Added '%s': walked the existing prefix and created "
                         "%zu new node(s) for the rest.", cmd.argv[1], t.nodes - before);
            }
        } else if (cmd_is(&cmd, "del") && cmd.argc > 1) {
            size_t before = t.nodes;
            if (trie_remove(&t, cmd.argv[1]))
                snprintf(status, sizeof status, "Removed '%s'; freed %zu node(s) no other word "
                         "needed.", cmd.argv[1], before - t.nodes);
            else snprintf(status, sizeof status, "'%s' not stored.", cmd.argv[1]);
        } else if (cmd_is(&cmd, "has") && cmd.argc > 1) {
            snprintf(hot, sizeof hot, "%s", cmd.argv[1]);
            const TrieNode *n = trie_find_node(&t, cmd.argv[1]);
            snprintf(status, sizeof status, "%s: followed %zu edge(s). %s", cmd.argv[1],
                     strlen(cmd.argv[1]),
                     !n ? "Ran out of edges: not stored."
                     : n->is_word ? "Node is marked as a word end: FOUND."
                     : "Path exists but is not marked as a word (it is only a prefix).");
        } else if (cmd_is(&cmd, "pre") && cmd.argc > 1) {
            snprintf(hot, sizeof hot, "%s", cmd.argv[1]);
            Out o = { "", 0 };
            int shown = trie_collect(&t, cmd.argv[1], collect, &o, 15);
            snprintf(status, sizeof status, "%d word(s) start with '%s' (read straight from the "
                     "node's counter after %zu steps). Autocomplete: %s",
                     trie_count_prefix(&t, cmd.argv[1]), cmd.argv[1], strlen(cmd.argv[1]),
                     shown ? o.buf : "(none)");
        } else if (cmd_is(&cmd, "load")) {
            for (size_t i = 0; i < sizeof SAMPLE / sizeof SAMPLE[0]; i++) trie_insert(&t, SAMPLE[i]);
            snprintf(status, sizeof status, "Loaded the sample words.");
        } else if (cmd_is(&cmd, "clear")) {
            trie_free(&t);
            trie_init(&t);
            snprintf(status, sizeof status, "Cleared.");
        } else {
            snprintf(status, sizeof status, "Unknown command or missing word.");
        }
    }
    trie_free(&t);
}
