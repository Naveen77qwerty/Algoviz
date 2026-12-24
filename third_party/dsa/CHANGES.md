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
- `HuffmanCoding.c`, given no characters, takes the root from an empty heap: it reads `nodes[-1]` and
  then follows a pointer that was never set.
- The graph files' `addEdge()` does not check `MAX_VERTICES` or `MAX_EDGES`.
- `LevenshteinVariants.c` assumes strings no longer than `MAX_LEN`.
- `IterativeBinaryTreeTraversal.c` writes `p = realloc(p, ...)`, which loses the buffer if
  `realloc` fails.
- `DP/FloydWarshall.c` is fixed at `#define V 4`; the app says what to change for another size.
- `Greedy/Kruskal.c` sorts with `qsort`, which may put edges of equal weight in either order, so with
  ties it may print another tree of the same total weight.
- `Greedy/ActivitySelection.c` and `Kadane.c` read element 0 before they look at `n`, so given nothing
  they read past the array.
- `Greedy/CoinChange.c` never ends for a coin of 0 or less, and prints `Total coins: 0` for an amount
  below 0. Its `No solution` means only that greedy got stuck: other coins may still make the amount
  (5 and 3 make 9 as 3 + 3 + 3).
- `Greedy/FractionalKnapsack.c` divides by a weight of 0, and takes an item worth less than nothing
  while there is room.
- `Greedy/GaleShapley.c` is fixed at `#define N 4` and trusts every list to name all four of the other
  side once: a man whose list repeats a name can stay free for ever, and a number past 3 indexes out of
  bounds. A man set free starts his list from the top again, so he asks women who turned him down
  before; the pairs come out the same.
- `Greedy/HuffmanCoding.c` gives a lone letter an empty code.
- `DP/Fibonacci.c` returns `n` itself for `n` below 0 (F(-3) comes out as -3), and a `long long`
  overflows past F(92).
- `DP/FibonacciVariants.c` keeps `memo[]` for F(0) to F(91) only, so `topDown()` reads past it for
  any other `n`; `fastDoubling(92)` also works out F(93), which overflows.
- `DP/CoinChange.c` sizes `int dp[amount + 1]` by the amount, so it needs one of 0 or more, and a coin
  below 0 reads past `dp[amount]`.
- `DP/CoinChangeVariants.c`'s `topDown()` calls itself on the same amount for ever when a coin is 0.
- `DP/Knapsack01.c`, `Knapsack01Variants.c`, `SubsetSum.c` and `SubsetSumVariants.c` index their
  tables by weight or sum, so an item weight or a set number below 0 reads past them; the variants
  stop at `MAX_N` items and `MAX_W` or `MAX_S`.
- `DP/LongestIncreasingSubsequence.c` makes `int dp[0]` when `n` is 0, which C does not allow, and then
  returns 1.
- `DP/MatrixChainMultiplication.c` needs at least 2 sizes (one matrix): with 1 it returns `dp[1][0]`,
  a row past its 1 by 1 table.
- `Backtracking/GraphColoring.c` and `HamiltonianCycle.c` are fixed at `#define V 4` and `5`, and
  `Backtracking/NQueens.c` at a board of 8 by 8; the app says what to change for another size.
  `HamiltonianCycle.c` calls 0 1 0 a cycle when there are 2 vertices.
- `Backtracking/NQueensBitmask.c` shifts `1 << n`, which C leaves undefined for `n` below 0 or above
  30.
- `Backtracking/SudokuSolver.c` never checks the digits it is given, only those it places, so given a
  digit twice it can fill the grid and print it as solved.
- `BranchAndBound/AStar.c` never checks that the start is open: from a wall it walks out all the same.
- `BranchAndBound/JobAssignmentProblem.c` and `KnapsackBranchAndBound.c` keep `Node queue[100000]` on
  the stack, 4.4 MB and 1.6 MB, more than some systems give a thread.
- `BranchAndBound/KnapsackBranchAndBound.c` divides by a weight of 0, and its `bound()` adds every item
  that fits, even one worth less than nothing, so the bound can fall below the best and cut it: with
  weights 1, 1 and 1, values 10, 4 and -5 and room for 3, it returns 10, not 14.
- `BranchAndBound/TravelingSalesmanProblem.c` needs 2 roads at every city: with fewer, `firstMin()`
  or `secondMin()` returns `INT_MAX`, and adding it overflows the bound. With no tour at all,
  `finalRes` stays `INT_MAX` and is printed as the cost.
- `DivideAndConquer/ClosestPairOfPoints.c` returns `FLT_MAX` given fewer than 2 points, and `main`
  prints it as the distance. It keeps `Point strip[n]` on the stack, and in `float` a squared distance
  past 2^24 (about 16.7 million) is rounded.
- `DivideAndConquer/Karatsuba.c` multiplies a negative number at once, since it is below 10: the
  product is right, but nothing is split. Two numbers of 10 digits can overflow `long long`.
- `DivideAndConquer/QuickHull.c` takes the first point of equals as the leftmost, the rightmost and
  the farthest, so a point on a straight edge of the hull can be printed as a corner while other
  points on edges are left out. When every point has the same x, the leftmost and the rightmost are
  one point: it prints that point twice and misses the two ends. `sideOfLine()` multiplies in an
  `int`, which coordinates past about 16,000 can overflow.
- `DivideAndConquer/StrassenMatrixMultiplication.c` needs `n` to be a power of 2: otherwise halving
  leaves rows and columns out, and those cells of the result keep whatever `malloc` left there.
- `Greedy/ActivitySelection.c` and `FractionalKnapsack.c` sort with `qsort` too: activities that finish
  together, or items worth the same per unit, may come in either order. As many activities are taken
  either way, and the bag is worth the same.
