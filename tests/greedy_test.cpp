#include <gtest/gtest.h>

#include <cstdlib>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "recorders/greedy/greedy.hpp"

#if defined(__SANITIZE_ADDRESS__)
#define ALGOVIZ_LSAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ALGOVIZ_LSAN 1
#endif
#endif
#ifdef ALGOVIZ_LSAN
#include <sanitizer/lsan_interface.h>
#endif

// Your greedy files, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
struct CActivity {
  int start, finish;
};
void act_activitySelection(CActivity activities[], int n);
void gcoin_coinChange(int coins[], int n, int amount);
struct CItem {
  int weight, value;
};
double frac_fractionalKnapsack(CItem items[], int n, int capacity);
int kad_kadane(int arr[], int n);
void gale_stableMarriage(int prefer[8][4]);
void huff_huffmanCoding(char chars[], int freq[], int n);
void* dij_createGraph(int n);
void dij_addEdge(void* graph, int a, int b, int weight);
void dij_dijkstra(void* graph, int src);
void* prim_createGraph(int n);
void prim_addEdge(void* graph, int a, int b, int weight);
void prim_prim(void* graph);
void* krus_createGraph(int n);
void krus_addEdge(void* graph, int a, int b, int weight);
void krus_kruskal(void* graph);
void* bor_createGraph(int n);
void bor_addEdge(void* graph, int a, int b, int weight);
void bor_boruvka(void* graph);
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
  std::vector<int> out;
  const std::regex number("-?[0-9]+");
  for (auto it = std::sregex_iterator(text.begin(), text.end(), number); it != std::sregex_iterator(); ++it)
    out.push_back(std::stoi(it->str()));
  return out;
}

TEST(Greedy, ActivitySelectionMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const auto acts = MakeActivities(input);
    std::vector<int> chosen;
    FilmActivitySelection(acts, &chosen);
    std::vector<CActivity> theirs;
    for (const auto& a : acts) theirs.push_back({a.start, a.finish});
    EXPECT_EQ(chosen, Numbers(Captured([&] { act_activitySelection(theirs.data(), static_cast<int>(theirs.size())); })));
  }
}

TEST(Greedy, CoinChangeMatchesYourCode) {
  int failed = 0, worse = 0;
  for (const auto& input : Inputs()) {
    const Coins coins = MakeGreedyCoins(input);
    std::vector<int> used;
    const Trace trace = FilmGreedyCoinChange(coins, &used);
    std::vector<int> theirs = coins.coins;
    const std::string printed =
        Captured([&] { gcoin_coinChange(theirs.data(), static_cast<int>(theirs.size()), coins.amount); });
    std::vector<int> expected = Numbers(printed);
    if (printed.find("No solution") != std::string::npos) {
      expected.push_back(-1);
      ++failed;
    }
    EXPECT_EQ(used, expected) << printed;
    worse += trace.scenes.back().caption.find("would do") != std::string::npos;
  }
  EXPECT_GT(failed, 0);  // both lessons come up: greedy can fail, and can be beaten
  EXPECT_GT(worse, 0);
}

TEST(Greedy, FractionalKnapsackMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Bag bag = MakeBag(input);
    double value = 0;
    FilmFractionalKnapsack(bag, &value);
    std::vector<CItem> theirs;
    for (const auto& item : bag.items) theirs.push_back({item.weight, item.value});
    EXPECT_DOUBLE_EQ(value, frac_fractionalKnapsack(theirs.data(), static_cast<int>(theirs.size()), bag.capacity));
  }
}

TEST(Greedy, KadaneMatchesYourCode) {
  for (const auto& input : Inputs()) {
    std::vector<int> gains = MakeGains(input);
    int best = 0;
    FilmKadane(gains, &best);
    EXPECT_EQ(best, kad_kadane(gains.data(), static_cast<int>(gains.size())));
  }
}

TEST(Greedy, GaleShapleyMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Preferences prefer = MakePreferences(input);
    std::vector<int> partner;
    FilmGaleShapley(prefer, &partner);
    int theirs[8][4];
    for (int r = 0; r < 8; ++r)
      for (int c = 0; c < 4; ++c) theirs[r][c] = prefer[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
    const std::vector<int> printed = Numbers(Captured([&] { gale_stableMarriage(theirs); }));
    std::vector<int> men;
    for (std::size_t k = 1; k < printed.size(); k += 2) men.push_back(printed[k]);  // " woman\tman"
    EXPECT_EQ(partner, men);
  }
}

TEST(Greedy, HuffmanMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Frequencies letters = MakeFrequencies(input);
    std::vector<std::string> codes;
    FilmHuffman(letters, &codes);
    std::string chars = letters.chars;
    std::vector<int> counts = letters.counts;
#ifdef ALGOVIZ_LSAN
    __lsan_disable();  // HuffmanCoding.c never frees its tree
#endif
    const std::string printed =
        Captured([&] { huff_huffmanCoding(chars.data(), counts.data(), static_cast<int>(counts.size())); });
#ifdef ALGOVIZ_LSAN
    __lsan_enable();
#endif
    std::string ours;
    for (const auto& line : codes) ours += line + "\n";
    EXPECT_EQ(ours, printed);
  }
}

// Weighted adjacency lists, laid out as WeightedAdjacencyListGraph.c has them, to be freed.
struct WeightedNode {
  int vertex, weight;
  WeightedNode* next;
};
struct WeightedLists {
  int numVertices;
  WeightedNode* lists[100];
};

TEST(Greedy, DijkstraMatchesYourCode) {
  for (const auto& input : Inputs()) {
    const Net net = MakeRoads(input);
    std::vector<int> dist;
    FilmDijkstra(net, &dist);
    void* g = dij_createGraph(net.n);
    for (const auto& arc : net.arcs) dij_addEdge(g, arc.from, arc.to, arc.weight);
    const std::vector<int> printed = Numbers(Captured([&] { dij_dijkstra(g, 0); }));
    std::vector<int> theirs;
    for (std::size_t k = 1; k < printed.size(); k += 2) theirs.push_back(printed[k]);  // "vertex \t distance"
    EXPECT_EQ(dist, theirs);
    auto* lists = static_cast<WeightedLists*>(g);
    for (int v = 0; v < net.n; ++v)
      for (WeightedNode* node = lists->lists[v]; node;) {
        WeightedNode* next = node->next;
        std::free(node);
        node = next;
      }
    std::free(g);
  }
}

TEST(Greedy, SpanningTreesMatchYourCode) {
  for (const auto& input : Inputs()) {
    const Net net = MakeDistinctWeights(input);
    std::vector<int> prim, kruskal, boruvka;
    FilmPrim(net, &prim);
    FilmKruskal(net, &kruskal);
    FilmBoruvka(net, &boruvka);
    const auto run = [&](void* (*create)(int), void (*add)(void*, int, int, int), void (*solve)(void*)) {
      void* g = create(net.n);
      for (const auto& arc : net.arcs) add(g, arc.from, arc.to, arc.weight);
      const std::string printed = Captured([&] { solve(g); });
      std::free(g);
      return Numbers(printed);
    };
    EXPECT_EQ(prim, run(prim_createGraph, prim_addEdge, prim_prim));
    EXPECT_EQ(kruskal, run(krus_createGraph, krus_addEdge, krus_kruskal));
    EXPECT_EQ(boruvka, run(bor_createGraph, bor_addEdge, bor_boruvka));
    EXPECT_EQ(prim.back(), kruskal.back());  // one minimum, found three ways
    EXPECT_EQ(prim.back(), boruvka.back());
  }
}

}  // namespace
}  // namespace algoviz
