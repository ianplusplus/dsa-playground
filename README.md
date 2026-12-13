# DSA Playground

A terminal playground for learning data structures and algorithms in C. You can:

- **Watch them work.** Type commands and see trees rotate, heaps sift, hash chains grow, ring buffers wrap around, sorts animate, and A* sweep across a grid.
- **See the structure.** Every structure is drawn the way it really sits in memory. For example, the heap is shown both as a tree and as the array it is stored in.
- **Race them.** Benchmarks pit purpose-built structures against each other at n = 1K to 1M. Each one prints a scaling table, a measured growth rate, a bar chart, and a lesson on when to use (and avoid) each structure.
- **Read the code.** Each algorithm is in its own file and written to be read from top to bottom.

Plain C11 with no dependencies: it needs only a C compiler and `make`. It works on macOS and Linux.

## Build and run

```sh
make          # builds ./dsa
./dsa         # start the playground
```

Options:

| Flag | Effect |
|---|---|
| `--ascii` | plain ASCII line drawing, if your terminal font lacks box characters |
| `--no-color` | no ANSI colors (also honoured: the `NO_COLOR` environment variable) |
| `--bench-all` | run every benchmark lesson non-interactively and append to `bench_results.csv` |
| `--bench-all-full` | the same, including n = 1,000,000 |

Other targets: `make debug` (AddressSanitizer + UBSan build, `./dsa-debug`), `make bench`, `make clean`.

A terminal at least 100 columns wide gives the best results.

## What's inside

| Topic | Implementation | What the demo shows |
|---|---|---|
| Dynamic array | `src/ds/dynarray.c` | capacity doubling, elements shifting on insert |
| Linked list | `src/ds/linked_list.c` | pointer walks, O(1) splices, in-place reverse, scattered node addresses |
| Stack | `src/ds/stack.c` | push/pop, plus a bracket matcher |
| Queue / deque | `src/ds/deque.c` | ring buffer with moving head/tail and wraparound |
| Hash table | `src/ds/hash_table.c` | hash math, chains, load factor, resizing, and what a bad hash does |
| Binary heap | `src/ds/heap.c` | tree view and array view, sift up/down, O(n) build |
| BST | `src/ds/bst.c` | search paths, 3 deletion cases, 4 traversals, degeneration on sorted input |
| AVL tree | `src/ds/avl.c` | every rotation, balance factors |
| Trie | `src/ds/trie.c` | shared prefixes, prefix counts, autocomplete, memory use |
| Union-find | `src/ds/union_find.c` | parent array and forest, toggling rank and path compression |
| Sorted array | `src/ds/sorted_array.c` | used in the benchmarks |
| 10 sorting algorithms | `src/algo/sort.c` | animated bars and exact compare/write counts |
| Selection (k-th smallest) | `src/algo/select.c` | quickselect (naive and median-of-3 pivots), median of medians, top-k with a heap, counting select; discarded halves turn gray |
| Weighted median | `src/algo/weighted_median.c` | weighted quickselect (last / median-of-3 / random / median-of-medians pivots) shown as a weight "balance line"; a shop-placement view comparing weighted median, plain median and mean |
| Searching | `src/algo/search.c` | lo/mid/hi windows; interpolation on uniform vs skewed data |
| Graphs | `src/algo/graph.c` | BFS, DFS, Dijkstra, Kruskal MST, topological sort, cycle detection |
| Grid pathfinding | `src/algo/grid_path.c` | animated BFS / DFS / Dijkstra / A* / Greedy, plus maze generation |

### How the code is organized

```
src/
  ds/      data structures         <- the code to study
  algo/    algorithms              <- the code to study
  viz/     interactive demos and drawing (tree/array renderers)
  bench/   benchmark harness, contenders, preset lessons
  common/  terminal UI, timer, deterministic RNG
  main.c   top-level menu
```

The files in `ds/` and `algo/` contain no drawing or timing code. Each one starts with a comment block: the idea, an ASCII diagram, a cost table, and when to use it.

`src/algo/instrument.h` holds the tiny counting helpers (`lt`, `swap_at`, `put`) shared by the sorting and selection code. The demos watch the algorithms through optional **hooks**: `SortCtx.on_event`, `MinHeap.on_swap`, `AvlTree.on_rotate`, `GraphHook`, and `PathStepFn`. These are `NULL` in normal use, so the core code reads like a normal implementation.

## Benchmarks

**Preset lessons** (menu item 16). Each one is a matchup designed to teach something:

- Finding a key: hash table vs AVL vs BST vs sorted array vs linear scan
- Sorted inserts: an unbalanced BST collapses to O(n²) while AVL stays at O(log n)
- Front inserts and FIFO queues: shifting arrays vs linked lists vs ring buffers
- Pointer chasing: the same O(n) iteration can be about 190x slower with scattered list nodes
- Random access by index; priority queues (heap vs AVL vs arrays)
- Sorting random, already-sorted, and few-unique data (naive quicksort hits its worst case)
- Autocomplete: trie vs binary search vs linear scan
- Union-find with and without rank and path compression
- Finding the median: quickselect vs median of medians vs sorting vs a heap vs counting
- The median of sorted data: the naive pivot makes quickselect O(n²); median-of-3 makes it instant
- The 10 smallest of n: a size-k heap beats quickselect and sorting, and also works on streams
- Weighted median on random and on sorted data: why production code randomizes the pivot

**Custom matchups** (menu item 17). Pick an operation, toggle contenders, choose the input shape (random, sorted, reversed, nearly sorted, few unique), and choose the sizes (quick, full, doubling, or your own list).

**How to read a report:**

- **Scaling table**: time at each n. A red `~` value is an *estimate* for a run that was skipped because it would have exceeded the time budget.
- **Growth**: how much the time grew for a 10x larger input, plus the fitted exponent. Each benchmark times n operations, so `~n^1` means O(1) per operation, a little above 1 means O(log n), and `~n^2` means O(n) per operation.
- **Bar chart**: relative speed at the largest size, with ns per operation.
- **CSV**: results are appended to `bench_results.csv` in the current folder, ready for a spreadsheet.

Numbers depend on your CPU, its caches, and your compiler. Run with `make` (`-O2`), not the debug build.

### Adding your own contender

1. Write a function `double my_thing(const BenchInput *in, int arg)` in `src/bench/bench_ops.c`. It should build what it needs, time only the operation under test with `timer_now()`, add a result to `g_bench_sink`, clean up, and return the elapsed seconds.
2. Add a line to the matching operation in the `BENCH_OPS` table.
3. Optionally, add a lesson to `PRESETS` in `src/bench/bench_menu.c`.

## Scripting

All input is line-based, so you can pipe a session in. Output is uncolored when it isn't a terminal:

```sh
printf '8\nsorted 15\nq\nq\n' | ./dsa     # build an AVL tree from 1..15 and print it
```
