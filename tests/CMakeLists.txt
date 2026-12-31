find_package(GTest REQUIRED)
include(GoogleTest)

# Your files. Names are renamed per file so they can all be linked together.
set(dsa ${PROJECT_SOURCE_DIR}/third_party/dsa)
set(refs)
function(add_reference name file)
  add_library(${name} STATIC ${dsa}/${file})
  target_compile_definitions(${name} PRIVATE main=${name}_main print=${name}_print ${ARGN})
  target_compile_options(${name} PRIVATE -w)  # not ours to fix here
  set(refs ${refs} ${name} PARENT_SCOPE)
endfunction()

set(n sorting_algorithms/non-linear)
set(l sorting_algorithms/linear)
add_reference(bubble_c C/${l}/Bubble_sort.c)
add_reference(insertion_c C/${l}/InsertionSort.c)
add_reference(selection_c C/${l}/SelectionSort.c)
add_reference(merge_c C/${n}/Merge_sort.c)
add_reference(quick_c C/${n}/Quick_sort.c)
add_reference(heap_c C/${n}/Heap_sort.c swap=heap_c_swap)
add_reference(counting_c C/${n}/Counting_sort.c get_max=counting_c_max get_min=counting_c_min)
add_reference(radix_c C/${n}/Radix_sort.c get_max=radix_c_max counting_sort_by_digit=radix_c_pass)
add_reference(bucket_c C/${n}/Bucket_sort.c insertion_sort=bucket_c_insertion)
add_reference(counting_cpp C++/${n}/Counting_sort.cpp counting_sort=counting_sort_cpp)
add_reference(radix_cpp C++/${n}/Radix_sort.cpp radix_sort=radix_sort_cpp get_max=radix_cpp_max
              counting_sort_by_digit=radix_cpp_pass)
add_reference(bucket_cpp C++/${n}/Bucket_sort.cpp bucket_sort=bucket_sort_cpp)
add_reference(bubble_cpp C++/${l}/Bubble_sort.cpp bubble_sort=bubble_sort_cpp)
add_reference(insertion_cpp C++/${l}/InsertionSort.cpp insertion_sort=insertion_sort_cpp)
add_reference(selection_cpp C++/${l}/SelectionSort.cpp selection_sort=selection_sort_cpp)
add_reference(merge_cpp C++/${n}/Merge_sort.cpp merge_sort=merge_sort_cpp)
add_reference(quick_cpp C++/${n}/Quick_sort.cpp quick_sort=quick_sort_cpp)
add_reference(heap_cpp C++/${n}/Heap_sort.cpp heap_sort=heap_sort_cpp)

# The five sorts added later. C++ entry points are renamed so the C and C++ copies can't meet.
add_reference(tree_c C/${n}/TreeSort.c)
add_reference(bottom_up_c C/${n}/BottomUpMergeSort.c merge=bottom_up_c_merge)
add_reference(iterative_quick_c C/${n}/IterativeQuickSort.c swap=iterative_quick_c_swap
              partition=iterative_quick_c_partition)
add_reference(threaded_c C/${n}/MultithreadedMergeSort.c merge=threaded_c_merge
              mergeSort=threaded_c_merge_sort)
add_reference(recursive_c C/${l}/RecursiveSimpleSorts.c swap=recursive_c_swap)
add_reference(tree_cpp C++/${n}/TreeSort.cpp treeSort=tree_sort_cpp)
add_reference(bottom_up_cpp C++/${n}/BottomUpMergeSort.cpp bottomUpMergeSort=bottom_up_merge_sort_cpp)
add_reference(iterative_quick_cpp C++/${n}/IterativeQuickSort.cpp
              iterativeQuickSort=iterative_quick_sort_cpp)
add_reference(threaded_cpp C++/${n}/MultithreadedMergeSort.cpp mergeSort=threaded_merge_sort_cpp)
add_reference(recursive_cpp C++/${l}/RecursiveSimpleSorts.cpp insertionSort=insertion_sort_rec_cpp)

# Searches. Names are renamed so that the several binarySearch and linearSearch can all be linked.
set(c Searching_algorithms)
add_reference(linear_search_c C/${c}/LinearSearch.c linearSearch=linear_search_c_fn)
add_reference(binary_search_c C/${c}/BinarySearch.c binarySearch=binary_search_c_fn)
add_reference(jump_search_c C/${c}/JumpSearch.c jumpSearch=jump_search_c_fn)
add_reference(order_agnostic_c C/${c}/OrderAgnosticBinarySearch.c orderAgnosticSearch=order_agnostic_c_fn)
add_reference(recursive_search_c C/${c}/RecursiveSearch.c binarySearch=recursive_binary_c_fn
              linearSearch=recursive_linear_c_fn)
add_reference(divide_search_c C/Algorithms/DivideAndConquer/BinarySearch.c binarySearch=divide_binary_c_fn)
add_reference(linear_search_cpp C++/${c}/LinearSearch.cpp linearSearch=linear_search_cpp_fn)
add_reference(binary_search_cpp C++/${c}/BinarySearch.cpp binarySearch=binary_search_cpp_fn)
add_reference(jump_search_cpp C++/${c}/JumpSearch.cpp jumpSearch=jump_search_cpp_fn)
add_reference(order_agnostic_cpp C++/${c}/OrderAgnosticBinarySearch.cpp orderAgnosticSearch=order_agnostic_cpp_fn)
add_reference(recursive_search_cpp C++/${c}/RecursiveSearch.cpp binarySearch=recursive_binary_cpp_fn
              linearSearch=recursive_linear_cpp_fn)
add_reference(divide_search_cpp C++/Algorithms/DivideAndConquer/BinarySearch.cpp
              binarySearch=divide_binary_cpp_fn)

# Stacks, queues and priority queues. These files all use the same function names (display,
# insert, createNode...), so every one is renamed to <prefix>_<name>.
function(add_renamed name file prefix)
  set(renames)
  foreach(fn ${ARGN})
    list(APPEND renames ${fn}=${prefix}_${fn})
  endforeach()
  add_reference(${name} ${file} ${renames})
  set(refs ${refs} PARENT_SCOPE)
endfunction()

set(q C/data_structures/linear/stack_&_queues)
set(p C/data_structures/non-linear/Priority_Queue)
add_renamed(stack_c ${q}/Stack.c stack createNode push pop isEmpty getSize top display freeStack)
add_renamed(queue_c ${q}/Queue.c queue createNode enqueue dequeue getSize front display isEmpty
            freeQueue)
add_renamed(circular_queue_c ${q}/CircularQueue.c ring initQueue createNode enqueue dequeue display
            front back getSize isEmpty freeQueue)
add_renamed(deque_c ${q}/Deque.c deque initList createNode insertFront insertRear deleteFront
            deleteRear traverseForward traverseBackward getSize getfront getRear isEmpty freeDeque)
add_renamed(array_pq_c ${q}/ArrayPriorityQueue.c array_pq initQueue isEmpty isFull insert peekMax
            extractMax display)
add_renamed(heap_pq_c ${p}/HeapPriorityQueue.c heap_pq initQueue isEmpty isFull swap heapifyUp
            heapifyDown insert peekMax extractMax display)
add_renamed(bst_pq_c ${p}/BSTPriorityQueue.c bst_pq initQueue isEmpty newNode insertNode insert
            findMax deleteMax peekMax extractMax inorder display freeTree)

# The C++ stack, queues and priority queues are classes with the same names (PriorityQueue, Node),
# so each is built with the classes renamed, behind a small interface.
add_library(cpp_refs STATIC refs/array_pq_cpp.cpp refs/heap_pq_cpp.cpp refs/bst_pq_cpp.cpp
            refs/list_cpp.cpp)
target_include_directories(cpp_refs PRIVATE ${dsa}/C++ ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(cpp_refs PRIVATE -w)

# Matrix searches. MatrixBinarySearch.c only includes RowColMatrixSearch.c.
add_reference(row_col_c C/Searching_algorithms/RowColMatrixSearch.c printMatrix=row_col_c_print)

# Dynamic programming. Many of these share names (max, min, memo, topDown), so they are renamed.
set(d C/Algorithms/DP)
add_reference(fibonacci_c ${d}/Fibonacci.c)
add_renamed(fibonacci_variants_c ${d}/FibonacciVariants.c fibv memo topDown spaceOptimized fastDoubling)
add_renamed(coin_change_c ${d}/CoinChange.c coin min coinChange)
add_renamed(coin_change_variants_c ${d}/CoinChangeVariants.c coinv memo topDown bfs)
add_renamed(knapsack_c ${d}/Knapsack01.c knap max knapsack01)
add_renamed(knapsack_variants_c ${d}/Knapsack01Variants.c knapv memo max topDown spaceOptimized)
add_reference(subset_sum_c ${d}/SubsetSum.c)
add_renamed(subset_sum_variants_c ${d}/SubsetSumVariants.c subv memo topDown spaceOptimized)
add_renamed(levenshtein_c ${d}/Levenshtein.c lev min3 levenshtein)
add_renamed(levenshtein_variants_c ${d}/LevenshteinVariants.c levv memo min3 topDown twoRow)
add_renamed(lcs_c ${d}/LongestCommonSubsequence.c lcs max lcs)
add_renamed(lcs_variants_c ${d}/LongestCommonSubsequenceVariants.c lcsv memo max topDown twoRow)
add_reference(lis_c ${d}/LongestIncreasingSubsequence.c)
add_renamed(lis_variants_c ${d}/LongestIncreasingSubsequenceVariants.c lisv memo endingAt topDown patience)
add_reference(mcm_c ${d}/MatrixChainMultiplication.c)
add_renamed(mcm_variants_c ${d}/MatrixChainMultiplicationVariants.c mcmv memo topDown)
add_reference(bellman_ford_c ${d}/BellmanFord.c)
add_renamed(floyd_warshall_c ${d}/FloydWarshall.c fw min floydWarshall)

# String matching. The C++ versions return where they found it, so they are checked too.
set(s Algorithms/Strings)
add_reference(kmp_c C/${s}/KMP.c)
add_reference(boyer_moore_c C/${s}/BoyerMoore.c)
add_reference(rabin_karp_c C/${s}/RabinKarp.c)
add_reference(kmp_cpp C++/${s}/KMP.cpp kmpSearch=kmp_search_cpp buildLPS=kmp_cpp_lps)
add_reference(boyer_moore_cpp C++/${s}/BoyerMoore.cpp boyerMoore=boyer_moore_cpp
              buildBadChar=boyer_moore_cpp_bad buildGoodSuffix=boyer_moore_cpp_good)
add_reference(rabin_karp_cpp C++/${s}/RabinKarp.cpp rabinKarp=rabin_karp_cpp)

find_package(Threads REQUIRED)
# Graph and tree traversals. Every file has its own addEdge, adj, V and so on, so each gets a prefix.
set(t C/Algorithms/Traversal)
add_renamed(bfs_c ${t}/BFS.c bfs addEdge BFS createAdjNode createGraph dequeue display enqueue initQueue
            isQueueEmpty freeGraph)
add_renamed(dfs_c ${t}/DFS.c dfs addEdge createAdjNode createGraph DFS DFSUtil display freeGraph)
add_renamed(iterative_dfs_c ${t}/IterativeDFS.c idfs addEdge createAdjNode createGraph DFS display
            freeGraph)
add_renamed(bipartite_c ${t}/BipartiteCheck.c bip addEdge adj color isBipartite V)
add_renamed(directed_cycle_c ${t}/DirectedCycleDetection.c dcyc addEdge adj color hasCycle hasCycleFrom V)
add_renamed(undirected_cycle_c ${t}/UndirectedCycleDetection.c ucyc addEdge adj bfsCycle dfsCycle hasCycleBFS
            hasCycleDFS V visited)
add_renamed(kosaraju_c ${t}/Kosaraju.c kos addEdge adj collect fillOrder order orderCount V visited)
add_renamed(tarjan_c ${t}/Tarjan.c tar addEdge adj dfs disc low onStack sccCount stack timer top V)
add_renamed(topological_c ${t}/TopologicalSort.c topo addEdge createAdjNode createGraph dequeue enqueue
            initQueue isQueueEmpty topologicalSort freeGraph)
add_renamed(topological_dfs_c ${t}/TopologicalSortDFS.c topod addEdge createAdjNode createGraph topologicalSort
            topologicalSortUtil freeGraph)
add_renamed(recursive_tree_c ${t}/RecursiveBinaryTreeTraversal.c rtree createNode freeTree inOrder
            levelOrderRecursive postOrder preOrder printCurrentLevel treeHeight)
add_renamed(iterative_tree_c ${t}/IterativeBinaryTreeTraversal.c itree createNode createQueue createStack
            dequeue enqueue freeQueue freeStack freeTree inOrderIterative isQueueEmpty isStackEmpty
            levelOrderIterative morrisInOrder morrisPreOrder peek pop postOrderIterativeOneStack
            postOrderIterativeTwoStacks preOrderIterative push)
add_renamed(morris_c ${t}/MorrisTraversal.c morris freeTree morrisInorder morrisPreorder newNode)

# The five ways of keeping a graph. AdjacencyListGraph.c is also what BFS.c and DFS.c include.
set(g C/data_structures/non-linear/Graphs)
add_renamed(adjacency_list_c ${g}/AdjacencyListGraph.c alg addEdge createAdjNode createGraph display freeGraph)
add_renamed(adjacency_matrix_c ${g}/AdjacencyMatrixGraph.c amg addEdge createGraph display freeGraph)
add_renamed(edge_list_c ${g}/EdgeListGraph.c elg addEdge createGraph display freeGraph)
add_renamed(weighted_list_c ${g}/WeightedAdjacencyListGraph.c walg addEdge createAdjNode createGraph display freeGraph)
add_renamed(weighted_graph_c ${g}/WeightedGraph.c wg addEdge createGraph display freeGraph)

add_renamed(disjoint_set_c C/data_structures/non-linear/DisjointSet/DisjointSet.c dsu createSet find unionSets
            connected freeSet)

# Greedy. Dijkstra, Prim, Kruskal and Boruvka each include a graph file, renamed along with them.
set(y C/Algorithms/Greedy)
add_renamed(activity_c ${y}/ActivitySelection.c act compareActivities activitySelection)
add_renamed(greedy_coin_c ${y}/CoinChange.c gcoin compareDesc coinChange)
add_renamed(fractional_c ${y}/FractionalKnapsack.c frac compareItems fractionalKnapsack)
add_renamed(kadane_c ${y}/Kadane.c kad kadane)
add_renamed(gale_shapley_c ${y}/GaleShapley.c gale wPrefersM1OverM stableMarriage)
add_renamed(huffman_c ${y}/HuffmanCoding.c huff createNode swapNodes heapifyDown heapifyUp insertHeap
            extractMin printCodes freeTree huffmanCoding)
add_renamed(dijkstra_c ${y}/Dijkstra.c dij minDistance printSolution dijkstra addEdge createAdjNode
            createGraph display freeGraph)
add_renamed(prim_c ${y}/Prim.c prim prim addEdge createGraph display freeGraph)
add_renamed(kruskal_c ${y}/Kruskal.c krus find unionSets compareEdges kruskal addEdge createGraph display freeGraph)
add_renamed(boruvka_c ${y}/Boruvka.c bor find unionSets boruvka addEdge createGraph display freeGraph)

# Backtracking.
set(b C/Algorithms/Backtracking)
add_renamed(graph_coloring_c ${b}/GraphColoring.c gcol isSafe graphColoring printSolution)
add_renamed(hamiltonian_c ${b}/HamiltonianCycle.c ham isSafe hamCycle printSolution)
add_renamed(nqueens_c ${b}/NQueens.c nq isSafe solveNQueens printSolution)
add_renamed(nqueens_bitmask_c ${b}/NQueensBitmask.c nqb solve)
add_renamed(sudoku_c ${b}/SudokuSolver.c sud isSafe solveCells validGrid solveSudoku printGrid)

# Branch and bound.
set(bb C/Algorithms/BranchAndBound)
add_renamed(astar_c ${bb}/AStar.c astar heuristic isValid printPath aStar)
add_renamed(job_assignment_c ${bb}/JobAssignmentProblem.c job calculateCost newNode jobAssignment)
add_renamed(knapsack_bb_c ${bb}/KnapsackBranchAndBound.c kbb items n sortItems bound knapsack)
add_renamed(nqueens_bb_c ${bb}/NQueensBranchAndBound.c nqbb board colUsed diag1Used diag2Used solveNQueens
            printSolution)
add_renamed(tsp_c ${bb}/TravelingSalesmanProblem.c tsp finalRes finalPath visited firstMin secondMin copyToFinal
            tspRec tsp)

# Divide and conquer.
set(dc C/Algorithms/DivideAndConquer)
add_renamed(closest_pair_c ${dc}/ClosestPairOfPoints.c cp compareX compareY dist bruteForce min stripClosest
            closestUtil closestPair)
add_renamed(karatsuba_c ${dc}/Karatsuba.c kar numDigits karatsuba)
add_renamed(quickhull_c ${dc}/QuickHull.c qh sideOfLine distanceFromLine findHull quickHull)
add_renamed(strassen_c ${dc}/StrassenMatrixMultiplication.c str allocMatrix freeMatrix addMatrix strassen
            printMatrix)

# Linked lists.
set(ll C/data_structures/linear/linked_lists)
add_renamed(sll_c ${ll}/SinglyLinkedList.c sll createNode insertFirst insertLast insertAt insertAfter
            deleteFirst deleteLast deleteAt deleteKey getSize traverse update search getAtIndex isEmpty
            reverse last copy findMiddle freeList)
add_renamed(dll_c ${ll}/DoublyLinkedList.c dll initList createNode insertFirst insertLast insertAfter
            insertAt deleteFirst deleteLast deleteAt deleteKey search update reverse copy traverseForward
            traverseBackward isEmpty getSize freeList)
add_renamed(csll_c ${ll}/CircularSinglyLinkedList.c csll initList createNode insertFirst insertLast
            insertAt deleteFirst deleteLast deleteAt isEmpty traverse size update search freeList)
add_renamed(cdll_c ${ll}/CircularDoublyLinkedList.c cdll initList createNode insertFirst insertLast
            insertAt deleteFirst deleteLast deleteAt deleteKey traverseForward traverseBackward isEmpty
            update search size reverse freeList)
add_renamed(floyd_c ${ll}/FloydCycleDetection.c floyd createNode getCycleMeetingPoint hasCycle
            findCycleStart getCycleLength removeCycle printList freeList)
add_renamed(skip_c ${ll}/SkipList.c skip createNode createSkipList randomLevel search insert delete display
            freeSkipList)

# Binary trees.
set(tr C/data_structures/non-linear/Trees)
add_renamed(bst_c ${tr}/BinarySearchTree.c bst createQueue isEmpty enqueue dequeue createNode insert inOrder
            preOrder postOrder levelOrder delete successor predecessor search findMin findMax height freeTree)
add_renamed(avl_c ${tr}/AVLTree.c avl createNode max height getBalance updateHeight rotateRight rotateLeft
            rebalance insert findMin deleteNode search inorder preorder freeTree)
add_renamed(rb_c ${tr}/RedBlackTree.c rb createTree createNode leftRotate rightRotate insertFixup insert
            transplant minimum deleteFixup findNode search deleteKey inorder freeNodes freeTree)
add_renamed(pt_c ${tr}/BinaryTree.c pt initQueue isEmpty getSize enqueue dequeue clearQueue newNode buildTree
            preOrder postOrder inOrder levelOrder height depth findNode addChild findHeightSubtree
            findCommonAncestor checkCompleteTree deleteNode freeTree)

add_renamed(btree_c ${tr}/BTree.c btree createNode traverse search splitChild insertNonFull insert findKey
            getPredecessor getSuccessor merge borrowFromPrev borrowFromNext fill removeFromLeaf removeKey
            removeFromNonLeaf deleteKey freeTree)
add_renamed(bplus_c ${tr}/B+Tree.c bplus createNode findLeaf search insertIntoNode splitInternal splitLeaf
            insertRec insert traverseLeaves rangeQuery freeTree)

add_renamed(fenwick_c ${tr}/FenwickTree.c fen createFenwick update prefixSum rangeSum)
add_renamed(segment_c ${tr}/SegmentTree.c seg build createSegmentTree query update)

add_renamed(patricia_c ${tr}/PatriciaTree.c pat createNode insert search display freeTree)
add_renamed(rope_c ${tr}/Rope.c rope leaf isLeaf length concat charAt split insert erase freeRope)

add_renamed(bsp_c ${tr}/BSPTree.c bsp side intersection build backToFront freeTree)
add_renamed(merkle_c ${tr}/MerkleTree.c mk fnv1a hashPair build root getProof verify)
add_renamed(bloom_c C/data_structures/non-linear/Hashing/BloomFilter.c bloom hash1 hash2 setBit getBit add
            mightContain)

add_executable(algoviz_tests sort_test.cpp search_test.cpp player_test.cpp screen_test.cpp
               structure_test.cpp scene_test.cpp
               string_test.cpp picture_test.cpp
               matrix_search_test.cpp dp_test.cpp traversal_test.cpp
               representation_test.cpp disjoint_set_test.cpp
               greedy_test.cpp backtracking_test.cpp
               branch_bound_test.cpp divide_test.cpp list_test.cpp
               search_tree_test.cpp multiway_tree_test.cpp range_tree_test.cpp
               text_tree_test.cpp hash_test.cpp bsp_tree_test.cpp custom_test.cpp)
target_link_libraries(algoviz_tests PRIVATE algoviz_lib ${refs} cpp_refs Threads::Threads m
                      GTest::gtest_main)
target_compile_options(algoviz_tests PRIVATE ${ALGOVIZ_WARNINGS})
# The tests call your C functions through declarations whose structs have other names (CList for
# struct DoublyLinkedList), which clang's check of calls through function pointers stops on though
# the layouts match. GCC has no such check.
if(ALGOVIZ_SANITIZE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(algoviz_tests PRIVATE -fno-sanitize=function)
endif()
target_compile_definitions(algoviz_tests PRIVATE ALGOVIZ_SOURCE_DIR="${dsa}")
gtest_discover_tests(algoviz_tests)
