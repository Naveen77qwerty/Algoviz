# Algoviz

![Algoviz: DSA, step by step](assets/algoviz.png)

A terminal app that visualizes my DSA code, step by step.

It lists all 113 programs from my [DSA-C-family](https://github.com/Naveen77qwerty/DSA-C-family)
repo, shows their C and C++ source, and animates every one of them, on generated input or your own.

## Install

```sh
curl -fsSL https://raw.githubusercontent.com/Naveen77qwerty/Algoviz/main/install.sh | sh
```

Then run `algoviz`. The script needs `git`, CMake 3.28+, a C++20 compiler (GCC 11 or Clang 14 and
newer) and `ninja` or `make`, and says how to install any that are missing. It clones this repo into
`~/.local/share/algoviz`, builds it there, since the app reads the C and C++ files from that folder,
and links `~/.local/bin/algoviz` to it. Nothing needs root. The first build downloads
[FTXUI](https://github.com/ArthurSonzogni/FTXUI) and takes a few minutes.

Run the same command again to update. To remove it:

```sh
curl -fsSL https://raw.githubusercontent.com/Naveen77qwerty/Algoviz/main/install.sh | sh -s -- --uninstall
```

## Features

- **Animations** for 14 sorts: Bubble, Insertion, Selection, Merge, Quick, Heap, Counting,
  Radix, Bucket, Tree, Bottom Up Merge, Iterative Quick, Multithreaded Merge and Recursive
  Simple Sorts (which shows the recursive insertion sort). Counting, radix, bucket and tree
  sort show their output array or buckets under the input.
- **Searches** (6): Linear, Binary, Jump, Order Agnostic and two recursive Binary Searches. They
  show the target, the range still in play and the probe, and end on where it was found or that it
  is not there. About one search in five looks for a value that is not in the array.
- **Stacks, queues and priority queues** (7): Stack, Queue, Circular Queue, Deque, and the Array,
  Heap and BST Priority Queues. Each runs a script made from the input: every value is added, some
  are taken out, and the priority queues also peek and extract the largest. Linked lists are drawn
  as nodes with their ends named, the heap and array queues as bars with free slots left blank, and
  the BST as a tree of the first 12 values, standing up where there is room and on its side where
  there is not. Sorted input shows the BST turning into a chain.
- **Everything else is drawn as pictures**, one per step, with a caption saying what just happened:
  - **Strings** (3): KMP, Boyer-Moore and Rabin-Karp slide the pattern along the text.
  - **Matrix searches** (2) walk the grid.
  - **Dynamic programming** (18) fills in the table cell by cell.
  - **Traversals** (14): the graph walks, cycle checks, topological sorts, strongly connected
    components and binary tree walks light each node as it is reached.
  - **Graphs** (5) and the **disjoint set** (1): one graph kept five ways, and sets being merged.
  - **Greedy** (10), **backtracking** (5), **branch and bound** (5) and **divide and conquer** (5)
    show each choice as it is made.
  - **Linked lists** (6): boxed nodes with their pointers named, plus Floyd's cycle check and the
    skip list's levels.
  - **Trees** (12): the plain binary tree, BST, AVL, red-black, B and B+ trees grow as keys go in
    and change as keys come out, and the balanced ones rebalance. The Fenwick and segment trees
    answer range queries, and the Patricia tree and rope hold text. The Merkle tree proves a
    block, and the BSP tree sorts walls on a map, then paints them back to front from two places.
  - **Hashing** (1): the Bloom filter's bit array, with a false positive when one happens.
- **Step controls:** play, pause, step forward and back, and change the speed.
- **Inputs:** random, reversed, nearly sorted or few unique values, 4 to 48 of them. The picture
  programs make their problem (a graph, a board, a set of keys) from the input.
- **Source view** for every program, in both C and C++.
- **Find** by name or category.
- Keyboard and mouse.

## Build and run

To build from a clone instead: it needs CMake 3.28+, Ninja, a C++20 compiler and GoogleTest. The
first configure downloads FTXUI, so it needs a network connection.

```sh
cmake --preset release
cmake --build --preset release
./build/release/algoviz
```

The window must be at least 80x24. In a bigger window the pictures, lists and trees spread out to
use the room, up to about four fifths of it: tables and boards are drawn as boxes, and graphs grow
to twice their size. Each animation keeps one size from start to end, the size its biggest step
fits at, so nothing jumps as it plays. The bar charts always fill the window.

The app reads the source files from `third_party/dsa` in this folder, so rebuild if you move the
folder.

## Using it

The app opens on a screen listing the keys. `enter` opens the library at the side, and `enter`
again opens the highlighted program. In the list, the highlighted program has a filled circle.

| Key | Action |
| --- | --- |
| `w` `s` or `↑` `↓` | move in the list, or scroll the code |
| `enter` | open the library or a program |
| `/` | find by name or category (`esc` cancels) |
| `tab` | show the code: C, then C++, then back |
| `k` | return to the animation |
| `PgUp` `PgDn` | scroll the code by a page |
| `space` | play or pause |
| `a` `d` or `←` `→` | step back or forward |
| `Home` `End` | jump to the start or end |
| `r` / `R` | new input / restart |
| `+` `-` | faster or slower |
| `[` `]` | a smaller or bigger input |
| `i` | change the input type |
| `e` | type your own input (see below) |
| `?` | show the keys |
| `esc` | go back |
| `q` or `Q` | quit |

With the mouse, click a program to open it and use the wheel to move through the list or the code.

### Your own input

`e` opens the problem on screen as text, such as `values: 5 3 8 1`, to change as you like. Every
program takes it: numbers, strings, graphs as `nodes:` and `edges:`, grids, points and matrices.
`ctrl+s` runs it, `tab` puts in the next example (sorted, reversed, all the same, and inputs that
are refused on purpose), and `esc` goes back. Text that cannot run is refused with its line and
the reason, such as a bar too tall to draw, or what the C file would do with it, such as read past
an array. Text that runs but defeats the algorithm, or that the C file gets wrong, runs anyway,
with a note on what to watch: sorted input for quick sort is its worst case. `r`, `[` `]` and `i`
go back to generated input.

## Tests

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

This builds with AddressSanitizer, UBSan and LeakSanitizer. Each animated sort and search is
checked against my own C and C++ implementations on 1,000 random inputs. Each stack, queue and
priority queue is checked against them after every action of random scripts, down to the shape of
the BST. My C++ doubly and circular linked lists must print what the C ones print, on the
animations' scripts and on random ones with out-of-range positions and deletes from empty lists.
Where my C code has a free function the tests use it, so a leak in one of them fails its test.

Each program drawn as pictures is linked with my C file and run on 40 to 80 problems. The tests
compare what both print or return: tables, paths, tree shapes, draw orders and bit arrays. Every
caption must also fit at 80x24.

Your own input is checked too. Each program's examples must run, or be refused when they are meant
to be. Random text must run or be refused with a reason. The text of each generated problem must
play the same animation. Each family is also run against my C files on problems up to the limits
the editor takes, and every picture must fit.

The sizes are checked in the rooms that windows of 80x24, 120x36, 160x45 and 200x55 give a picture.
Every picture of every program must fit at the size its animation is drawn at, every program must
grow in the biggest window, and the middle program must fill at least 70%, 60%, 55% and 50% of
them, where before it filled 74%, 56%, 40% and 30%.

## Layout

| Path | Contents |
| --- | --- |
| `src/core` | program catalog, input generator and step player |
| `src/recorders` | turns each algorithm into a list of steps to replay |
| `src/custom` | reads your own input, refuses what cannot run and says why |
| `src/ui` | screen drawing and colours |
| `install.sh` | the one-line install |
| `tests` | GoogleTest suites |
| `third_party/dsa` | my DSA code, with the fixes listed in [CHANGES.md](third_party/dsa/CHANGES.md) |

## License

[MIT](LICENSE). The code in `third_party/dsa` is [Apache-2.0](third_party/dsa/LICENSE).
