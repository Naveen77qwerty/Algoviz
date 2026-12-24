#include "core/catalog.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <tuple>
#include <map>

#include "custom/registry.hpp"
#include "recorders/backtracking/backtracking.hpp"
#include "recorders/branch_bound/branch_bound.hpp"
#include "recorders/divide/divide.hpp"
#include "recorders/dp/dp.hpp"
#include "recorders/graphs/disjoint_set.hpp"
#include "recorders/graphs/representations.hpp"
#include "recorders/graphs/traversal.hpp"
#include "recorders/greedy/greedy.hpp"
#include "recorders/hashing/hashes.hpp"
#include "recorders/lists/lists.hpp"
#include "recorders/graphs/tree_walks.hpp"
#include "recorders/searching/matrix_search.hpp"
#include "recorders/searching/searches.hpp"
#include "recorders/sorting/sorts.hpp"
#include "recorders/strings/strings.hpp"
#include "recorders/structures/structures.hpp"
#include "recorders/trees/bsp_tree.hpp"
#include "recorders/trees/multiway_trees.hpp"
#include "recorders/trees/range_trees.hpp"
#include "recorders/trees/search_trees.hpp"
#include "recorders/trees/text_trees.hpp"

namespace algoviz {
namespace {
namespace fs = std::filesystem;

// A program the recorder draws as pictures, with its own captions.
Animation Picture(const char* big_o, const char* traits, Trace (*record)(std::vector<int>)) {
  return {big_o, traits, "", record, nullptr, "", Shape::Picture};
}

const std::map<std::string, Animation>& Animations() {
  static const std::map<std::string, Animation> all{
      {"sorting_algorithms/linear/Bubble_sort", {"O(n²)", "stable", "", RecordBubbleSort}},
      {"sorting_algorithms/linear/InsertionSort", {"O(n²)", "stable", "", RecordInsertionSort}},
      {"sorting_algorithms/linear/SelectionSort", {"O(n²)", "not stable", "smallest so far", RecordSelectionSort}},
      {"sorting_algorithms/non-linear/Merge_sort", {"O(n log n)", "stable", "", RecordMergeSort}},
      {"sorting_algorithms/non-linear/Quick_sort", {"O(n log n) average", "not stable", "pivot", RecordQuickSort}},
      {"sorting_algorithms/non-linear/Heap_sort", {"O(n log n)", "not stable", "", RecordHeapSort}},
      {"sorting_algorithms/non-linear/Counting_sort",
       {"O(n + k)", "stable", "smallest / largest so far", RecordCountingSort, "output", "value"}},
      {"sorting_algorithms/non-linear/Radix_sort",
       {"O(d(n + k))", "stable", "largest so far", RecordRadixSort, "output", "digit"}},
      {"sorting_algorithms/non-linear/Bucket_sort",
       {"O(n + k) average", "stable", "", RecordBucketSort, "buckets", "bucket"}},
      {"sorting_algorithms/non-linear/TreeSort",
       {"O(n log n) average", "stable", "", RecordTreeSort, "output"}},
      {"sorting_algorithms/non-linear/BottomUpMergeSort", {"O(n log n)", "stable", "", RecordBottomUpMergeSort}},
      {"sorting_algorithms/non-linear/IterativeQuickSort",
       {"O(n log n) average", "not stable", "pivot", RecordIterativeQuickSort}},
      {"sorting_algorithms/non-linear/MultithreadedMergeSort",
       {"O(n log n)", "stable, threads shown one after another", "", RecordMultithreadedMergeSort}},
      {"sorting_algorithms/linear/RecursiveSimpleSorts",
       {"O(n²)", "stable, recursive insertion shown", "", RecordRecursiveSimpleSorts}},
      {"Searching_algorithms/LinearSearch", {"O(n)", "any order", "", RecordLinearSearch}},
      {"Searching_algorithms/BinarySearch", {"O(log n)", "sorted first", "middle", RecordBinarySearch}},
      {"Searching_algorithms/JumpSearch", {"O(√n)", "sorted first", "current value", RecordJumpSearch}},
      {"Searching_algorithms/OrderAgnosticBinarySearch",
       {"O(log n)", "sorted up or down", "middle", RecordOrderAgnosticSearch}},
      {"Searching_algorithms/RecursiveSearch",
       {"O(log n)", "sorted first, recursive binary shown", "middle", RecordRecursiveBinarySearch}},
      {"Algorithms/DivideAndConquer/BinarySearch",
       {"O(log n)", "sorted first, recursive", "middle", RecordRecursiveBinarySearch}},
      {"data_structures/linear/linked_lists/SinglyLinkedList",
       Picture("O(1) head, O(n) else", "head only, no tail", RecordSinglyLinkedList)},
      {"data_structures/linear/linked_lists/DoublyLinkedList",
       Picture("O(1) ends, O(n) middle", "links both ways", RecordDoublyLinkedList)},
      {"data_structures/linear/linked_lists/CircularSinglyLinkedList",
       Picture("O(1) add at ends", "tail links back to head", RecordCircularSinglyLinkedList)},
      {"data_structures/linear/linked_lists/CircularDoublyLinkedList",
       Picture("O(1) ends, O(n) middle", "wraps both ways", RecordCircularDoublyLinkedList)},
      {"data_structures/linear/linked_lists/FloydCycleDetection",
       Picture("O(n), O(1) space", "slow and fast pointers", RecordFloydCycle)},
      {"Algorithms/Traversal/FloydCycleDetection",
       Picture("O(n), O(1) space", "slow and fast pointers", RecordFloydCycle)},
      {"data_structures/linear/linked_lists/SkipList",
       Picture("O(log n) expected", "random tower heights", RecordSkipList)},
      {"data_structures/non-linear/Trees/FenwickTree",
       Picture("O(log n)", "lowest set bit picks the range", RecordFenwick)},
      {"data_structures/non-linear/Trees/SegmentTree",
       Picture("O(log n)", "each node sums a slice", RecordSegmentTree)},
      {"data_structures/non-linear/Trees/PatriciaTree",
       Picture("O(word length)", "a trie with chains merged", RecordPatricia)},
      {"data_structures/non-linear/Trees/Rope", Picture("O(log n) if balanced", "text in pieces", RecordRope)},
      {"data_structures/non-linear/Trees/BSPTree", Picture("O(n) per view", "far walls first, any view", RecordBsp)},
      {"data_structures/non-linear/Trees/MerkleTree", Picture("O(log n) proofs", "hash of hashes", RecordMerkle)},
      {"data_structures/non-linear/Hashing/BloomFilter",
       Picture("O(k) per item", "no false negatives", RecordBloom)},
      {"data_structures/non-linear/Trees/BTree", Picture("O(log n)", "2 to 5 keys a node", RecordBTree)},
      {"data_structures/non-linear/Trees/B+Tree",
       Picture("O(log n)", "keys in leaves, leaves linked", RecordBPlusTree)},
      {"data_structures/non-linear/Trees/BinarySearchTree",
       Picture("O(h), O(n) if sorted", "never rebalanced", RecordBst)},
      {"data_structures/non-linear/Trees/AVLTree",
       Picture("O(log n)", "sides differ by at most 1", RecordAvl)},
      {"data_structures/non-linear/Trees/RedBlackTree",
       Picture("O(log n)", "no red under red", RecordRedBlack)},
      {"data_structures/non-linear/Trees/BinaryTree",
       Picture("O(n)", "no order; built from preorder", RecordPlainTree)},
      {"data_structures/linear/stack_&_queues/Stack",
       {"O(1)", "linked list, head is the top", "", RecordStack, nullptr, "", Shape::Stack,
        "Done: what is left, top first."}},
      {"data_structures/linear/stack_&_queues/Queue",
       {"O(n) add, O(1) take", "no tail pointer", "node being visited", RecordQueue,
        nullptr, "", Shape::Queue, "Done: what is left, front first."}},
      {"data_structures/linear/stack_&_queues/CircularQueue",
       {"O(1)", "circular list, has a tail pointer", "", RecordCircularQueue, nullptr, "", Shape::Ring,
        "Done: what is left, from the head."}},
      {"data_structures/linear/stack_&_queues/Deque",
       {"O(1)", "doubly linked list, both ends", "", RecordDeque, nullptr, "", Shape::Deque,
        "Done: what is left, front to rear."}},
      {"data_structures/linear/stack_&_queues/ArrayPriorityQueue",
       {"O(1) add, O(n) take", "unsorted array", "largest so far",
        RecordArrayPriorityQueue, nullptr, "", Shape::Bars,
        "Done: what is left in the queue."}},
      {"data_structures/non-linear/Priority_Queue/HeapPriorityQueue",
       {"O(log n)", "max-heap in an array", "largest", RecordHeapPriorityQueue, nullptr, "",
        Shape::Bars, "Done: what is left in the queue."}},
      {"data_structures/non-linear/Priority_Queue/BSTPriorityQueue",
       {"O(h)", "tree of height h, O(n) if sorted", "node being visited",
        RecordBstPriorityQueue, nullptr, "", Shape::Tree,
        "Done: what is left in the queue."}},
      {"Searching_algorithms/RowColMatrixSearch",
       Picture("O(rows + cols)", "staircase from the top right", RecordRowColMatrixSearch)},
      {"Searching_algorithms/MatrixBinarySearch",
       Picture("O(log(r·c))", "one sorted array, row by row", RecordMatrixBinarySearch)},
      {"Algorithms/DP/Fibonacci", Picture("O(n)", "bottom-up table", RecordFibonacci)},
      {"Algorithms/DP/FibonacciVariants",
       Picture("O(n), O(log n)", "memo, two numbers, doubling", RecordFibonacciVariants)},
      {"Algorithms/DP/CoinChange", Picture("O(amount · coins)", "fewest coins, bottom-up", RecordCoinChange)},
      {"Algorithms/DP/CoinChangeVariants",
       Picture("O(amount · coins)", "memo, then breadth first", RecordCoinChangeVariants)},
      {"Algorithms/DP/Knapsack01", Picture("O(n · W)", "take or skip each item", RecordKnapsack)},
      {"Algorithms/DP/Knapsack01Variants", Picture("O(n · W)", "memo, then one row", RecordKnapsackVariants)},
      {"Algorithms/DP/SubsetSum", Picture("O(n · sum)", "true / false table", RecordSubsetSum)},
      {"Algorithms/DP/SubsetSumVariants", Picture("O(n · sum)", "memo, then one row", RecordSubsetSumVariants)},
      {"Algorithms/DP/Levenshtein", Picture("O(m · n)", "insert, delete or replace", RecordLevenshtein)},
      {"Algorithms/DP/LevenshteinVariants", Picture("O(m · n)", "memo, then two rows", RecordLevenshteinVariants)},
      {"Algorithms/DP/LongestCommonSubsequence", Picture("O(m · n)", "table over two strings", RecordLcs)},
      {"Algorithms/DP/LongestCommonSubsequenceVariants",
       Picture("O(m · n)", "memo, then two rows", RecordLcsVariants)},
      {"Algorithms/DP/LongestIncreasingSubsequence", Picture("O(n²)", "best run ending at each", RecordLis)},
      {"Algorithms/DP/LongestIncreasingSubsequenceVariants",
       Picture("O(n²), O(n log n)", "memo, then patience", RecordLisVariants)},
      {"Algorithms/DP/MatrixChainMultiplication", Picture("O(n³)", "best split of each chain", RecordMatrixChain)},
      {"Algorithms/DP/MatrixChainMultiplicationVariants",
       Picture("O(n³)", "top-down with a memo", RecordMatrixChainVariants)},
      {"Algorithms/DP/BellmanFord", Picture("O(V · E)", "negative weights allowed", RecordBellmanFord)},
      {"Algorithms/DP/FloydWarshall", Picture("O(V³)", "every pair, one node at a time", RecordFloydWarshall)},
      {"data_structures/non-linear/Graphs/AdjacencyListGraph",
       Picture("O(V + E) space", "lists, newest first", RecordAdjacencyList)},
      {"data_structures/non-linear/Graphs/AdjacencyMatrixGraph",
       Picture("O(V²) space", "edge test in O(1)", RecordAdjacencyMatrix)},
      {"data_structures/non-linear/Graphs/EdgeListGraph",
       Picture("O(E) space", "one flat list of edges", RecordEdgeList)},
      {"data_structures/non-linear/Graphs/WeightedAdjacencyListGraph",
       Picture("O(V + E) space", "lists of (node, weight)", RecordWeightedAdjacencyList)},
      {"data_structures/non-linear/Graphs/WeightedGraph",
       Picture("O(E) space", "(from, to, weight) triples", RecordWeightedEdgeList)},
      {"data_structures/non-linear/DisjointSet/DisjointSet",
       Picture("O(α(n))", "union by rank, path compression", RecordDisjointSet)},
      {"Algorithms/Backtracking/GraphColoring", Picture("O(mⱽ)", "first colour no neighbour has", RecordGraphColoring)},
      {"Algorithms/Backtracking/HamiltonianCycle",
       Picture("O(V!)", "grow a path, back up at dead ends", RecordHamiltonianCycle)},
      {"Algorithms/Backtracking/NQueens", Picture("O(n!)", "a queen per row, first safe column", RecordNQueens)},
      {"Algorithms/Backtracking/NQueensBitmask",
       Picture("O(n!)", "counts them all with bit masks", RecordNQueensBitmask)},
      {"Algorithms/Backtracking/SudokuSolver", Picture("O(9ᵏ), k blanks", "first digit that fits", RecordSudoku)},
      {"Algorithms/BranchAndBound/AStar", Picture("O(cells²)", "smallest g + h opens first", RecordAStar)},
      {"Algorithms/BranchAndBound/JobAssignmentProblem",
       Picture("O(n!) worst", "cheapest bound expands first", RecordJobAssignment)},
      {"Algorithms/BranchAndBound/KnapsackBranchAndBound",
       Picture("O(2ⁿ) worst", "drop what cannot beat the best", RecordKnapsackBranchAndBound)},
      {"Algorithms/BranchAndBound/NQueensBranchAndBound",
       Picture("O(n!)", "used flags: three lookups a check", RecordNQueensBranchAndBound)},
      {"Algorithms/BranchAndBound/TravelingSalesmanProblem",
       Picture("O(n!) worst", "cut tours that cannot win", RecordTravelingSalesman)},
      {"Algorithms/DivideAndConquer/ClosestPairOfPoints",
       Picture("O(n log² n)", "halves, then the strip between", RecordClosestPair)},
      {"Algorithms/DivideAndConquer/Karatsuba", Picture("O(n^1.59)", "three products, not four", RecordKaratsuba)},
      {"Algorithms/DivideAndConquer/QuickHull",
       Picture("O(n log n) average", "farthest point is on it", RecordQuickHull)},
      {"Algorithms/DivideAndConquer/StrassenMatrixMultiplication",
       Picture("O(n^2.81)", "seven block products, not eight", RecordStrassen)},
      {"Algorithms/Greedy/ActivitySelection",
       Picture("O(n log n)", "earliest finish first", RecordActivitySelection)},
      {"Algorithms/Greedy/CoinChange", Picture("O(n log n + coins)", "biggest coin that fits", RecordGreedyCoinChange)},
      {"Algorithms/Greedy/FractionalKnapsack",
       Picture("O(n log n)", "best value per unit first", RecordFractionalKnapsack)},
      {"Algorithms/Greedy/Kadane", Picture("O(n)", "extend the run or start again", RecordKadane)},
      {"Algorithms/Greedy/GaleShapley", Picture("O(n²)", "men propose, women trade up", RecordGaleShapley)},
      {"Algorithms/Greedy/HuffmanCoding", Picture("O(n log n)", "join the two rarest", RecordHuffman)},
      {"Algorithms/Greedy/Dijkstra", Picture("O(V²)", "settle the nearest node", RecordDijkstra)},
      {"Algorithms/Greedy/Prim", Picture("O(V·E)", "grow one tree, cheapest edge out", RecordPrim)},
      {"Algorithms/Greedy/Kruskal", Picture("O(E log E)", "cheapest edge without a loop", RecordKruskal)},
      {"Algorithms/Greedy/Boruvka", Picture("O(E log V)", "every tree's cheapest edge", RecordBoruvka)},
      {"Algorithms/Traversal/BFS", Picture("O(V + E)", "a queue: nearest first", RecordBfs)},
      {"Algorithms/Traversal/DFS", Picture("O(V + E)", "recursive: deepest first", RecordDfs)},
      {"Algorithms/Traversal/IterativeDFS", Picture("O(V + E)", "a stack instead of recursion", RecordIterativeDfs)},
      {"Algorithms/Traversal/BipartiteCheck", Picture("O(V²)", "two colours, breadth first", RecordBipartite)},
      {"Algorithms/Traversal/DirectedCycleDetection",
       Picture("O(V²)", "white, gray and black", RecordDirectedCycle)},
      {"Algorithms/Traversal/UndirectedCycleDetection",
       Picture("O(V²)", "DFS then BFS, with parents", RecordUndirectedCycle)},
      {"Algorithms/Traversal/Kosaraju", Picture("O(V²)", "two passes, arcs turned round", RecordKosaraju)},
      {"Algorithms/Traversal/Tarjan", Picture("O(V²)", "one pass, disc and low", RecordTarjan)},
      {"Algorithms/Traversal/TopologicalSort", Picture("O(V + E)", "Kahn: arcs in drop to 0", RecordTopologicalSort)},
      {"Algorithms/Traversal/TopologicalSortDFS",
       Picture("O(V + E)", "finished nodes on a stack", RecordTopologicalSortDfs)},
      {"Algorithms/Traversal/RecursiveBinaryTreeTraversal",
       Picture("O(n)", "pre, in, post and level order", RecordRecursiveTraversals)},
      {"Algorithms/Traversal/IterativeBinaryTreeTraversal",
       Picture("O(n)", "stacks and a queue by hand", RecordIterativeTraversals)},
      {"Algorithms/Traversal/MorrisTraversal", Picture("O(n), O(1) space", "threads, no stack", RecordMorrisTraversal)},
      {"Algorithms/Strings/KMP", Picture("O(n + m)", "never steps back in the text", RecordKmp)},
      {"Algorithms/Strings/BoyerMoore",
       Picture("O(n/m) to O(nm)", "compares right to left", RecordBoyerMoore)},
      {"Algorithms/Strings/RabinKarp",
       Picture("O(n + m) average", "rolling hash", RecordRabinKarp)},
  };
  return all;
}

std::string Family(const std::string& folder) {
  static const std::map<std::string, std::string> names{
      {"sorting_algorithms", "Sorting"}, {"Searching_algorithms", "Searching"},
      {"linked_lists", "Linked lists"},  {"stack_&_queues", "Stacks & queues"},
      {"Priority_Queue", "Priority queues"}, {"BranchAndBound", "Branch & bound"},
      {"DivideAndConquer", "Divide & conquer"}, {"DP", "Dynamic programming"},
      {"DisjointSet", "Disjoint set"}};
  const auto it = names.find(folder);
  return it == names.end() ? folder : it->second;
}

// "InsertionSort" and "Bubble_sort" become "Insertion Sort" and "Bubble Sort". A capital also
// starts a new word after a digit ("Knapsack01Variants") and at the end of a run of capitals
// ("BSPTree" is "BSP Tree").
std::string Pretty(const std::string& stem) {
  const auto upper = [](char c) { return std::isupper(static_cast<unsigned char>(c)) != 0; };
  const auto lower = [](char c) { return std::islower(static_cast<unsigned char>(c)) != 0; };
  const auto digit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; };
  std::string out;
  for (std::size_t i = 0; i < stem.size(); ++i) {
    const char c = stem[i];
    if (i && upper(c) &&
        (lower(stem[i - 1]) || digit(stem[i - 1]) ||
         (upper(stem[i - 1]) && i + 1 < stem.size() && lower(stem[i + 1]))))
      out += ' ';
    if (c == '_') out += ' ';
    else if (i && stem[i - 1] == '_') out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    else out += c;
  }
  return out;
}

// "Linked lists" and "linkedlist" should meet in the middle.
std::string Plain(const std::string& in) {
  std::string out;
  for (unsigned char c : in)
    if (std::isalnum(c)) out += static_cast<char>(std::tolower(c));
  return out;
}

}  // namespace

std::vector<int> Matches(const std::vector<Entry>& catalog, const std::string& query) {
  const std::string wanted = Plain(query);
  std::vector<int> found;
  for (std::size_t i = 0; i < catalog.size(); ++i) {
    if (Plain(catalog[i].name).find(wanted) != std::string::npos ||
        Plain(catalog[i].family).find(wanted) != std::string::npos) {
      found.push_back(static_cast<int>(i));
    }
  }
  return found;
}

std::vector<Entry> LoadCatalog(const fs::path& root) {
  std::vector<Entry> entries;
  std::error_code error;
  for (const auto& item : fs::recursive_directory_iterator(root / "C", error)) {
    if (item.path().extension() != ".c") continue;
    fs::path relative = fs::relative(item.path(), root / "C");
    relative.replace_extension();
    const bool sorting = *relative.begin() == "sorting_algorithms";
    const std::string folder = (sorting ? *relative.begin() : relative.parent_path().filename()).string();
    Entry entry{Family(folder), Pretty(relative.filename().string()), item.path(),
                root / "C++" / relative, nullptr};
    entry.cpp_file += ".cpp";
    const auto found = Animations().find(relative.generic_string());
    if (found != Animations().end()) entry.animation = &found->second;
    if (entry.animation) entry.custom = CustomFor(relative.generic_string());
    entries.push_back(std::move(entry));
  }
  // Sorting first (it is animated), then the rest by family and name.
  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    const auto key = [](const Entry& e) { return std::tuple(e.family != "Sorting", e.family, e.name); };
    return key(a) < key(b);
  });
  return entries;
}

std::vector<std::string> ReadLines(const fs::path& file) {
  std::ifstream in(file);
  std::vector<std::string> lines;
  for (std::string line; std::getline(in, line);) {
    std::string clean;
    for (char c : line) {
      if (c == '\t') clean += "    ";
      else if (c != '\r') clean += c;
    }
    lines.push_back(std::move(clean));
  }
  return lines;
}

}  // namespace algoviz
