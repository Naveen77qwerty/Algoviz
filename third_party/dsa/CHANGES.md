# Changes made in this copy

This copy is no longer identical to the upstream repository. Each change below fixes something a
compiler, AddressSanitizer, UBSan or LeakSanitizer reported, a wrong answer, or a file that was
empty or could not run.
Everything here builds with no warnings under `gcc` and `clang` (`-Wall -Wextra`), and every program
with a `main` runs clean under all three sanitizers.

## C: files that did not compile

- `linked_lists/SinglyLinkedList.c`, `DoublyLinkedList.c`, `CircularSinglyLinkedList.c`,
  `CircularDoublyLinkedList.c`: `search()` is declared near the top, because functions above its
  definition call it (GCC 14 and Clang 16 reject the implicit declaration).
- `SinglyLinkedList.c`: `findMiddle()` returns `NULL` instead of a bare `return;`.
- `stack_&_queues/Deque.c`: `getfront()` and `getRear()` return `-1` on an empty deque instead of a
  bare `return;`.
- `Trees/BinarySearchTree.c`: `sizeOf` → `sizeof` (three places); `successor()` and `predecessor()`
  are declared before `delete()` uses them.
- `Trees/BinaryTree.c`: `q_init()` (never defined) → `initQueue()`.

## C: memory errors

- `Deque.c`: deleting the last node left the other end pointing at the freed node, so the next
  insert wrote through it. Both ends are now reset, and "Deleted value" is printed for the last node
  too.
- `Trees/B+Tree.c`: a node fills to `ORDER` keys before `insertRec` splits it, one more than
  `keys[ORDER - 1]` held, so the insert wrote past the array. `keys` now has `ORDER` slots and
  `children` has `ORDER + 1`.
- `CircularDoublyLinkedList.c`: `insertAt()` on an empty list with a position of 2 or more
  dereferenced `NULL`. The position is now checked before the walk.
- `CircularSinglyLinkedList.c` (`deleteLast`) and `CircularDoublyLinkedList.c` (`deleteFirst`,
  `deleteLast`, `deleteKey`): deleting the only node did not decrement `size`.

## C: leaks

Every structure now has a function that frees it, and the files that have a `main` call it there:

| File | Function |
| --- | --- |
| the four linked lists | `freeList` |
| `SkipList.c` | `freeSkipList` |
| `Stack.c` | `freeStack` |
| `Queue.c`, `CircularQueue.c` | `freeQueue` |
| `Deque.c` | `freeDeque` |
| the five graph files, `TopologicalSort.c`, `TopologicalSortDFS.c` | `freeGraph` |
| `HuffmanCoding.c`, `BSTPriorityQueue.c`, `AVLTree.c`, `BTree.c`, `B+Tree.c`, `BSPTree.c`, `PatriciaTree.c`, `BinarySearchTree.c`, `BinaryTree.c` | `freeTree` |
| `RedBlackTree.c` | `freeTree` (and `freeNodes`) |

The mains of `Boruvka.c`, `Kruskal.c`, `Prim.c` and `IterativeDFS.c` call their graph's `freeGraph`,
and `huffmanCoding()` frees its tree once the codes are printed. Two functions freed less than they
allocated: `BinarySearchTree.c`'s `levelOrder()` now frees its queue, and `BinaryTree.c`'s
`checkCompleteTree()` empties its queue (new `clearQueue()`) before returning early.

## C: a loop that never ended

- `Greedy/Boruvka.c` and `Boruvka.cpp`: on a graph in more than one piece, `while (numComponents > 1)`
  never ended, because no edge joins the pieces and so no round merges anything. A round in which no
  tree finds an edge out now ends the loop, and the edges taken so far, a forest, are printed.

## C: a missed match

- `Strings/RabinKarp.c` and `RabinKarp.cpp`: the hashes read each `char` as it is, and `char` is signed
  on most machines, so a byte past 127 (any letter like é) is negative. The first hashes could then
  come out negative while every rolled hash is kept positive, so a window equal to the pattern got
  another hash: in "été été" the second "été" was never found. Each letter is now read as an
  `unsigned char`, as `BoyerMoore.c` already did.

## C: a value left out

- `DP/Knapsack01.c` set every `dp[i][0]` to 0, and `Knapsack01Variants.c`'s `topDown()` (and the C++
  copy's) returned 0 as soon as `w == 0`, as if nothing fits in no room. An item that weighs 0 does,
  so its value was lost: with weights 0 and 2, values 5 and 3 and room for 2, they said 5, not 8. Row
  0 is still 0, column 0 is filled like the rest, and `topDown()` stops only when the items run out.
  `Knapsack01.cpp` and the one-row versions had it right already.

## C: a bound that cut the best tour

- `BranchAndBound/TravelingSalesmanProblem.c` (and the C++ copy) took the wrong estimates out of its
  bound as a tour grew: the start city's cheapest edge where its second cheapest belongs, and the
  second cheapest of the city it left where its cheapest belongs. The halves also rounded down. The
  bound could then rise above a real tour, which was cut: with roads 0-1:10, 0-2:3, 0-3:22, 1-2:4,
  1-3:22 and 2-3:13 it printed 49 for a tour of 48. Tried against every tour on 155,423 random maps
  of 4 cities it was wrong on 4,258; with the estimates swapped and the halves rounded up, on none,
  nor on maps of 3, 5 or 6 cities.

## C: a position below 0

- `linked_lists/SinglyLinkedList.c` and `SinglyLinkedList.cpp`: `insertAt()` and `deleteAt()` walk
  `position - 1` steps, and for a position below 0 that is no steps at all, so `insertAt(-1, 9)` put 9
  second and `deleteAt(-2)` deleted the second node. They now print `Position out of range` and leave
  the list alone, as the other three lists already did with `Invalid position`.

## C: an empty tree

- `Trees/BinaryTree.c`: `checkCompleteTree()` returned 0 for an empty tree. An empty tree has no level
  with a gap in it, so it is complete; it now returns 1.

## C: programs that could not run

- `Greedy/Dijkstra.c`, `Traversal/BFS.c` and `DFS.c`, and their C++ copies, had no `main`, so they
  compiled but did not link on their own. Each now has one: BFS and DFS walk a graph of 6 vertices
  from 0, and Dijkstra uses `Prim.c`'s graph of 5. (`Traversal/FloydCycleDetection.c` only includes
  the linked-list file, which has a `main`.)

## C++

- The 18 classes that free what they own in a destructor (the lists, stacks, queues and trees, and
  `BSPTree.cpp`'s `BSPNode`) delete their copy constructor and copy assignment. A copy would have
  shared the nodes, and both destructors would have freed them: now copying is a compile error.
  `PatriciaTree` gets a defaulted constructor, which the deleted copy no longer leaves implicit.
- `linked_lists/SinglyLinkedList.cpp`: `inserAt` → `insertAt`, as in the C file.
- `stack_&_queues/Stack.cpp`, `Queue.cpp`, `CircularQueue.cpp`, `Deque.cpp` and
  `linked_lists/CircularSinglyLinkedList.cpp`, `CircularDoublyLinkedList.cpp` were empty. They are now
  written, method for method and message for message like the C files.
- `linked_lists/DoublyLinkedList.cpp`: the `insertFirst`, `insertLast` and `insertAt` stubs are filled
  in, along with the rest of the C file's functions.
- `linked_lists/SinglyLinkedList.cpp`: `insertAfter()` allocated its node before checking that the
  target exists, and leaked it when it did not. `search()` printed `Data5found at position2` with no
  newline.
- `Trees/B+Tree.cpp`: the same array overflow as the C file, fixed the same way.
- `Greedy/HuffmanCoding.cpp`: the tree is freed after the codes are printed.
- `sorting_algorithms/non-linear/Merge_sort.cpp`, `Radix_sort.cpp`: variable-length arrays (not
  standard C++) → `std::vector`.

## Comments

- `BranchAndBound/NQueensBranchAndBound.c` and `.cpp`: `row - col` is constant along a `\` diagonal
  and `row + col` along a `/` one; the comments had them the other way round.

## Left as they are

These are limits of the programs rather than bugs, and the app refuses input that would cross them:

- `CoinChangeVariants.c` reads out of bounds for an amount below 0 or above `MAX_AMOUNT`.
- `HuffmanCoding.c` dereferences `NULL` when given no characters.
- The graph files' `addEdge()` does not check `MAX_VERTICES` or `MAX_EDGES`.
- `LevenshteinVariants.c` assumes strings no longer than `MAX_LEN`.
- `IterativeBinaryTreeTraversal.c` writes `p = realloc(p, ...)`, which loses the buffer if
  `realloc` fails.
