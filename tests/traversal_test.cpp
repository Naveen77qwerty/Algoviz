#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/graphs/traversal.hpp"
#include "recorders/graphs/tree_walks.hpp"

// Your C traversals, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
struct AdjNode {  // the layout every adjacency-list file uses, so the test can free its graphs
  int vertex;
  AdjNode* next;
};
struct Graph {
  int numVertices;
  AdjNode* adjLists[100];
};
Graph* bfs_createGraph(int n);
void bfs_addEdge(Graph* graph, int a, int b);
void bfs_BFS(Graph* graph, int start);
Graph* dfs_createGraph(int n);
void dfs_addEdge(Graph* graph, int a, int b);
void dfs_DFS(Graph* graph, int start);
Graph* idfs_createGraph(int n);
void idfs_addEdge(Graph* graph, int a, int b);
void idfs_DFS(Graph* graph, int start);
Graph* topo_createGraph(int n);
void topo_addEdge(Graph* graph, int a, int b);
void topo_topologicalSort(Graph* graph);
Graph* topod_createGraph(int n);
void topod_addEdge(Graph* graph, int a, int b);
void topod_topologicalSort(Graph* graph);

extern int bip_adj[20][20], bip_V;
void bip_addEdge(int u, int v);
int bip_isBipartite();
extern int dcyc_adj[20][20], dcyc_V;
void dcyc_addEdge(int u, int v);
int dcyc_hasCycle();
extern int ucyc_adj[20][20], ucyc_V;
void ucyc_addEdge(int u, int v);
int ucyc_hasCycleDFS();
int ucyc_hasCycleBFS();
extern int kos_adj[20][20], kos_V, kos_visited[20], kos_order[20], kos_orderCount;
void kos_addEdge(int u, int v);
void kos_fillOrder(int u);
void kos_collect(int u);
extern int tar_adj[20][20], tar_V, tar_disc[20], tar_low[20], tar_onStack[20], tar_stack[20], tar_top, tar_timer,
    tar_sccCount;
void tar_addEdge(int u, int v);
void tar_dfs(int u);

struct TreeNode {  // the layout of all three tree files
  int data;
  TreeNode* left;
  TreeNode* right;
};
TreeNode* rtree_createNode(int data);
void rtree_freeTree(TreeNode* root);
void rtree_preOrder(TreeNode* root);
void rtree_inOrder(TreeNode* root);
void rtree_postOrder(TreeNode* root);
void rtree_levelOrderRecursive(TreeNode* root);
TreeNode* itree_createNode(int data);
void itree_freeTree(TreeNode* root);
void itree_preOrderIterative(TreeNode* root);
void itree_inOrderIterative(TreeNode* root);
void itree_postOrderIterativeTwoStacks(TreeNode* root);
void itree_postOrderIterativeOneStack(TreeNode* root);
void itree_levelOrderIterative(TreeNode* root);
TreeNode* morris_newNode(int data);
void morris_freeTree(TreeNode* root);
void morris_morrisInorder(TreeNode* root);
void morris_morrisPreorder(TreeNode* root);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
  return all;
}

std::vector<int> Numbers(const std::string& text) {
  std::istringstream in(text);
  std::vector<int> out;
  for (int v; in >> v;) out.push_back(v);
  return out;
}

void Free(Graph* graph) {
  for (int v = 0; v < graph->numVertices; ++v)
    for (AdjNode* node = graph->adjLists[v]; node;) {
      AdjNode* next = node->next;
      std::free(node);
      node = next;
    }
  std::free(graph);
}

// Builds the graph in one of the adjacency-list files, adding arcs in the order the animation did.
template <class Create, class Add>
Graph* Listed(const Net& net, Create create, Add add) {
  Graph* graph = create(net.n);
  for (const auto& arc : net.arcs) add(graph, arc.from, arc.to);
  return graph;
}

// "SCC 1: 3 4\nSCC 2: 0\n" -> the component of each node.
std::vector<int> Components(const std::string& text, int n) {
  std::vector<int> scc(static_cast<std::size_t>(n), 0);
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    int number = 0, used = 0;
    if (std::sscanf(line.c_str(), "SCC %d:%n", &number, &used) != 1) continue;
    for (int v : Numbers(line.substr(static_cast<std::size_t>(used)))) scc[static_cast<std::size_t>(v)] = number;
  }
  return scc;
}

TEST(GraphTraversals, BfsAndBothDfsMatchYourCode) {
  for (const auto& input : Inputs()) {
    const Net net = MakeUndirected(input);
    std::vector<int> bfs, dfs, idfs;
    FilmBfs(net, &bfs);
    FilmDfs(net, &dfs);
    FilmIterativeDfs(net, &idfs);
    EXPECT_EQ(bfs.size(), static_cast<std::size_t>(net.n));  // the graph is connected
    Graph* g = Listed(net, bfs_createGraph, bfs_addEdge);
    EXPECT_EQ(bfs, Numbers(Captured([&] { bfs_BFS(g, 0); })));
    Free(g);
    g = Listed(net, dfs_createGraph, dfs_addEdge);
    EXPECT_EQ(dfs, Numbers(Captured([&] { dfs_DFS(g, 0); })));
    Free(g);
    g = Listed(net, idfs_createGraph, idfs_addEdge);
    EXPECT_EQ(idfs, Numbers(Captured([&] { idfs_DFS(g, 0); })));
    Free(g);
  }
}

TEST(GraphTraversals, BipartiteAndCycleChecksMatchYourCode) {
  int bipartite = 0, directed = 0, undirected = 0;
  for (const auto& input : Inputs()) {
    std::vector<int> out;
    Net net = MakeMaybeBipartite(input);
    FilmBipartite(net, &out);
    std::memset(bip_adj, 0, sizeof bip_adj);
    bip_V = net.n;
    for (const auto& arc : net.arcs) bip_addEdge(arc.from, arc.to);
    EXPECT_EQ(out, std::vector<int>{bip_isBipartite()});
    bipartite += out[0];

    net = MakeMaybeCyclic(input, true);
    FilmDirectedCycle(net, &out);
    std::memset(dcyc_adj, 0, sizeof dcyc_adj);
    dcyc_V = net.n;
    for (const auto& arc : net.arcs) dcyc_addEdge(arc.from, arc.to);
    EXPECT_EQ(out, std::vector<int>{dcyc_hasCycle()});
    directed += out[0];

    net = MakeMaybeCyclic(input, false);
    FilmUndirectedCycle(net, &out);
    std::memset(ucyc_adj, 0, sizeof ucyc_adj);
    ucyc_V = net.n;
    for (const auto& arc : net.arcs) ucyc_addEdge(arc.from, arc.to);
    const int by_dfs = ucyc_hasCycleDFS();
    const int by_bfs = ucyc_hasCycleBFS();
    EXPECT_EQ(out, (std::vector<int>{by_dfs, by_bfs}));
    undirected += out[0];
  }
  // both answers come up, or the animations only ever show one ending
  for (int yes : {bipartite, directed, undirected}) {
    EXPECT_GT(yes, 10);
    EXPECT_LT(yes, 50);
  }
}

TEST(GraphTraversals, StronglyConnectedComponentsMatchYourCode) {
  for (const auto& input : Inputs()) {
    const Net net = MakeStronglyConnected(input);
    std::vector<int> kosaraju, tarjan;
    FilmKosaraju(net, &kosaraju);
    FilmTarjan(net, &tarjan);

    std::memset(kos_adj, 0, sizeof kos_adj);
    std::memset(kos_visited, 0, sizeof kos_visited);
    kos_orderCount = 0;
    kos_V = net.n;
    for (const auto& arc : net.arcs) kos_addEdge(arc.from, arc.to);
    const std::string printed = Captured([&] {  // the loops of Kosaraju.c's main
      for (int i = 0; i < kos_V; i++)
        if (!kos_visited[i]) kos_fillOrder(i);
      for (int i = 0; i < kos_V; i++) kos_visited[i] = 0;
      int count = 0;
      for (int i = kos_V - 1; i >= 0; i--) {
        const int u = kos_order[i];
        if (!kos_visited[u]) {
          std::printf("SCC %d:", ++count);
          kos_collect(u);
          std::printf("\n");
        }
      }
    });
    EXPECT_EQ(kosaraju, Components(printed, net.n));

    std::memset(tar_adj, 0, sizeof tar_adj);
    std::memset(tar_disc, 0, sizeof tar_disc);
    std::memset(tar_low, 0, sizeof tar_low);
    std::memset(tar_onStack, 0, sizeof tar_onStack);
    tar_top = -1;
    tar_timer = tar_sccCount = 0;
    tar_V = net.n;
    for (const auto& arc : net.arcs) tar_addEdge(arc.from, arc.to);
    const std::string found = Captured([&] {  // the loop of Tarjan.c's main
      for (int i = 0; i < tar_V; i++)
        if (!tar_disc[i]) tar_dfs(i);
    });
    EXPECT_EQ(tarjan, Components(found, net.n));
  }
}

TEST(GraphTraversals, TopologicalSortsMatchYourCode) {
  int cycles = 0;
  for (const auto& input : Inputs()) {
    Net net = MakeDag(input, true);
    std::vector<int> out;
    FilmTopologicalSort(net, &out);
    Graph* g = Listed(net, topo_createGraph, topo_addEdge);
    const std::string printed = Captured([&] { topo_topologicalSort(g); });
    Free(g);
    if (printed.find("cycle") != std::string::npos) {
      EXPECT_TRUE(out.empty()) << printed;
      ++cycles;
    } else {
      EXPECT_EQ(out, Numbers(printed));
    }

    net = MakeDag(input, false);
    FilmTopologicalSortDfs(net, &out);
    g = Listed(net, topod_createGraph, topod_addEdge);
    EXPECT_EQ(out, Numbers(Captured([&] { topod_topologicalSort(g); })));
    Free(g);
  }
  EXPECT_GT(cycles, 3);  // Kahn's ending with a cycle is shown now and then
}

// Builds the animation's tree out of one of the C files' nodes.
template <class Make>
TreeNode* Built(const BinaryTree& tree, Make make) {
  std::vector<TreeNode*> nodes;
  for (int v : tree.value) nodes.push_back(make(v));
  for (std::size_t k = 0; k < nodes.size(); ++k) {
    if (tree.left[k] >= 0) nodes[k]->left = nodes[static_cast<std::size_t>(tree.left[k])];
    if (tree.right[k] >= 0) nodes[k]->right = nodes[static_cast<std::size_t>(tree.right[k])];
  }
  return nodes[static_cast<std::size_t>(tree.root)];
}

TEST(TreeTraversals, AllWalksMatchYourCode) {
  for (const auto& input : Inputs()) {
    const BinaryTree tree = MakeBinaryTree(input);
    std::vector<int> recursive, iterative, morris;
    FilmRecursiveTraversals(tree, &recursive);
    FilmIterativeTraversals(tree, &iterative);
    FilmMorrisTraversal(tree, &morris);
    const std::size_t n = tree.value.size();
    EXPECT_EQ(recursive.size(), 4 * n);
    EXPECT_EQ(iterative.size(), 5 * n);
    EXPECT_EQ(morris.size(), 2 * n);

    TreeNode* root = Built(tree, rtree_createNode);
    EXPECT_EQ(recursive, Numbers(Captured([&] {
                rtree_preOrder(root);
                rtree_inOrder(root);
                rtree_postOrder(root);
                rtree_levelOrderRecursive(root);
              })));
    rtree_freeTree(root);

    root = Built(tree, itree_createNode);
    EXPECT_EQ(iterative, Numbers(Captured([&] {
                itree_preOrderIterative(root);
                itree_inOrderIterative(root);
                itree_postOrderIterativeTwoStacks(root);
                itree_postOrderIterativeOneStack(root);
                itree_levelOrderIterative(root);
              })));
    itree_freeTree(root);

    root = Built(tree, morris_newNode);
    EXPECT_EQ(morris, Numbers(Captured([&] {
                morris_morrisInorder(root);
                morris_morrisPreorder(root);
              })));
    morris_freeTree(root);
  }
}

}  // namespace
}  // namespace algoviz
