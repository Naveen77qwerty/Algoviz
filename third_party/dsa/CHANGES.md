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

## C: only the corners of the hull

- `DivideAndConquer/QuickHull.c` and its C++ copy break ties by taking the lowest leftmost
  point, the highest rightmost point and, among points equally far from a line, the one nearest
  its start along that line. For (7, 0), (7, 1) and (7, 2), the hull is the two ends. Identical
  points give one corner, and products use `long long`.

## C: a bound that missed the best bag

- `BranchAndBound/KnapsackBranchAndBound.c` and its C++ copy skip items worth 0 or less in the
  bound and count valuable items of weight 0 even when the bag is full. They compare ratios by
  multiplication. For weights 1, 1 and 1, values 10, 4 and -5 and capacity 3, the best is 14,
  which used to be cut. In the C file the 100,000-node queue is static, and if it fills the program
  reports the limit and returns the best profit found so far (the C++ copy's `std::queue` grows).

## C: two vertices cannot make a cycle

- `Backtracking/HamiltonianCycle.c` and its C++ copy require at least three vertices. On a
  graph with just the edge 0–1, the walk 0 1 0 crosses the same edge twice.

## C: a Sudoku with conflicting clues

- `Backtracking/SudokuSolver.c` and its C++ copy check the clues before searching. A grid with
  two given 5s in the same row has no solution.

## C: a path starting in a wall

- `BranchAndBound/AStar.c` and its C++ copy print `No path found` if the start is in a wall or
  outside the grid. A start on a blocked cell cannot move to an open neighbor.

## C: a map with no tour

- `BranchAndBound/TravelingSalesmanProblem.c` and its C++ copy check that every city has at least
  two roads before computing the bound. A city with just one road used to make the bound add
  `INT_MAX`. Any map without a tour now prints `No tour visits every city`.

## C: activities that finish together

- `Greedy/ActivitySelection.c` and its C++ copy sort equal finishes by start time. Given
  (5, 5) and (0, 5) in that order, the program takes (0, 5) first so it can take both. An
  empty list prints `No activities.` before the program tries to read the first activity.

## C: empty sequences and chains

- `Greedy/Kadane.c` and its C++ copy return a maximum sum of 0 for an empty list. A nonempty
  list such as -3, -1 and -4 still has a maximum sum of -1.
- `DP/LongestIncreasingSubsequence.c` and its C++ copy return 0 for an empty sequence before
  allocating the table. A sequence containing just 7 has length 1.
- `DP/MatrixChainMultiplication.c` and its C++ copy return 0 for fewer than two sizes. A
  single size such as 5 describes no matrix.

## C: zero or one Huffman letter

- `Greedy/HuffmanCoding.c` and its C++ copy print no codes for an empty alphabet. Given only
  `a`, they print `a: 0`, so each occurrence has a one-bit code.

## C: coins that cannot reduce the amount

- `Greedy/CoinChange.c`, `DP/CoinChangeVariants.c` and their C++ copies skip coins of 0 or
  less. With coins 0, -2, 4 and 3 for an amount of 6, greedy takes 4 and reports that it is
  stuck. Top-down and breadth first find two 3s. A coin of 0 used to leave greedy and
  top-down repeating the same amount.

## C: a fractional bag with weight-zero or negative-value items

- `Greedy/FractionalKnapsack.c` and its C++ copy compare ratios by cross multiplication.
  They take weight-zero items whole when their value is nonnegative and skip all
  negative-value items. An item with weight 0 and value 10 adds 10 even at capacity 0.

## C: Fibonacci index bounds

- `DP/Fibonacci.c` and its C++ copy reject indices outside 0 to 92. The three variants reject
  indices outside 0 to 91, since fast doubling also calculates the next Fibonacci number.

## C: traversal stack allocation

- `Traversal/IterativeBinaryTreeTraversal.c` keeps the old stack pointer until `realloc` succeeds;
  if it fails, the program frees the stack and reports the failure.

## C: job assignment queue

- `BranchAndBound/JobAssignmentProblem.c` keeps its queue in static storage and reports when it
  fills instead of writing beyond it. Its C++ copy uses a growing priority queue.

## C: N-Queens bitmask sizes

- `Backtracking/NQueensBitmask.c` and its C++ copy reject sizes outside 0 to 30 before shifting.

## C: coin change bounds

- `DP/CoinChange.c` and its C++ copy skip nonpositive coins and return -1 for a negative amount.
  `DP/CoinChangeVariants.c` returns -1 for amounts outside 0 to `MAX_AMOUNT`.

## C: matrices of any size in Strassen multiplication

- `DivideAndConquer/StrassenMatrixMultiplication.c` and its C++ copy pad matrices with zeros to
  the next power of 2 and copy the requested square from the product.

## C: graph bounds

- Graph `addEdge()` functions reject vertices outside the graph; fixed edge lists reject edges
  beyond `MAX_EDGES`. Fixed-array graph constructors reject counts above `MAX_VERTICES`.
  The C++ graph copies also reject invalid vertices.

## C: negative items and fixed DP tables

- `DP/Knapsack01.c`, `SubsetSum.c`, their variants and C++ copies skip negative weights or
  set numbers. The C variants reject item counts and targets beyond their fixed tables.
- `DP/LevenshteinVariants.c` rejects strings longer than `MAX_LEN` and returns -1.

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

## Tests

- The traversal tests require the shuffled graphs to show each relevant ending, without relying
  on a particular library's shuffle order. For example, Kahn's test requires the cycle ending
  to appear at least once.

## Comments

- `BranchAndBound/NQueensBranchAndBound.c` and `.cpp`: `row - col` is constant along a `\` diagonal
  and `row + col` along a `/` one; the comments had them the other way round.

## Left as they are

These are limits of the programs rather than bugs, and the app refuses input that would cross them:

- `DP/FloydWarshall.c` is fixed at `#define V 4`; the app says what to change for another size.
- `Greedy/Kruskal.c` sorts with `qsort`, which may put edges of equal weight in either order, so with
  ties it may print another tree of the same total weight.
- `Greedy/CoinChange.c` prints `Total coins: 0` for an amount below 0. Its `No solution` means only
  that greedy got stuck: other coins may still make the amount
  (5 and 3 make 9 as 3 + 3 + 3).
- `Greedy/GaleShapley.c` is fixed at `#define N 4` and trusts every list to name all four of the other
  side once: a man whose list repeats a name can stay free for ever, and a number past 3 indexes out of
  bounds. A man set free starts his list from the top again, so he asks women who turned him down
  before; the pairs come out the same.
- Fibonacci numbers beyond F(92) do not fit in a `long long`.
- `Backtracking/GraphColoring.c` and `HamiltonianCycle.c` are fixed at `#define V 4` and `5`, and
  `Backtracking/NQueens.c` at a board of 8 by 8; the app says what to change for another size.
- `DivideAndConquer/ClosestPairOfPoints.c` returns `FLT_MAX` given fewer than 2 points, and `main`
  prints it as the distance. It keeps `Point strip[n]` on the stack, and in `float` a squared distance
  past 2^24 (about 16.7 million) is rounded.
- `DivideAndConquer/Karatsuba.c` multiplies a negative number at once, since it is below 10: the
  product is right, but nothing is split. Two numbers of 10 digits can overflow `long long`.
- `Greedy/FractionalKnapsack.c` sorts with `qsort`. Items worth the same per unit may come in
  either order, and the bag is worth the same.
