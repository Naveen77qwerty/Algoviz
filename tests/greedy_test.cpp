#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <random>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "fits.hpp"
#include "recorders/greedy/greedy.hpp"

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
void dij_freeGraph(void* graph);
void* prim_createGraph(int n);
void prim_addEdge(void* graph, int a, int b, int weight);
void prim_prim(void* graph);
void prim_freeGraph(void* graph);
void* krus_createGraph(int n);
void krus_addEdge(void* graph, int a, int b, int weight);
void krus_kruskal(void* graph);
void krus_freeGraph(void* graph);
void* bor_createGraph(int n);
void bor_addEdge(void* graph, int a, int b, int weight);
void bor_boruvka(void* graph);
void bor_freeGraph(void* graph);
}

namespace algoviz {
namespace {

std::vector<std::vector<int>> Inputs() {
  std::vector<std::vector<int>> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    all.push_back(
        MakeInput(seed % 3 ? InputKind::Random : InputKind::FewUnique, 4 + static_cast<int>(seed % 12) * 4, seed));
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
    EXPECT_EQ(chosen,
              Numbers(Captured([&] { act_activitySelection(theirs.data(), static_cast<int>(theirs.size())); })));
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
    const std::string printed =
        Captured([&] { huff_huffmanCoding(chars.data(), counts.data(), static_cast<int>(counts.size())); });
    std::string ours;
    for (const auto& line : codes) ours += line + "\n";
    EXPECT_EQ(ours, printed);
  }
}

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
    dij_freeGraph(g);
  }
}

TEST(Greedy, SpanningTreesMatchYourCode) {
  for (const auto& input : Inputs()) {
    const Net net = MakeDistinctWeights(input);
    std::vector<int> prim, kruskal, boruvka;
    FilmPrim(net, &prim);
    FilmKruskal(net, &kruskal);
    FilmBoruvka(net, &boruvka);
    const auto run = [&](void* (*create)(int), void (*add)(void*, int, int, int), void (*solve)(void*),
                         void (*release)(void*)) {
      void* g = create(net.n);
      for (const auto& arc : net.arcs) add(g, arc.from, arc.to, arc.weight);
      const std::string printed = Captured([&] { solve(g); });
      release(g);
      return Numbers(printed);
    };
    EXPECT_EQ(prim, run(prim_createGraph, prim_addEdge, prim_prim, prim_freeGraph));
    EXPECT_EQ(kruskal, run(krus_createGraph, krus_addEdge, krus_kruskal, krus_freeGraph));
    EXPECT_EQ(boruvka, run(bor_createGraph, bor_addEdge, bor_boruvka, bor_freeGraph));
    EXPECT_EQ(prim.back(), kruskal.back());  // one minimum, found three ways
    EXPECT_EQ(prim.back(), boruvka.back());
  }
}

// Any graph of up to 9 nodes: whole or in pieces, sparse or full, each edge written either way
// round, in any order, weighing least to most, and now and then from a narrow range, for ties.
Net AnyRoads(std::mt19937& rng, int n, int least, int most) {
  Net net;
  net.n = n;
  net.weighted = true;
  const int percent = std::vector<int>{0, 15, 35, 70, 100}[rng() % 5];
  const auto span = static_cast<unsigned>(rng() % 3 ? most - least + 1 : 3);
  for (int a = 0; a < n; ++a)
    for (int b = a + 1; b < n; ++b) {
      if (static_cast<int>(rng() % 100) >= percent) continue;
      const int w = least + static_cast<int>(rng() % span);
      if (rng() % 2) net.arcs.push_back({a, b, w});
      else net.arcs.push_back({b, a, w});
    }
  std::shuffle(net.arcs.begin(), net.arcs.end(), rng);
  Place(net);
  return net;
}

TEST(Greedy, DijkstraMatchesYourCodeOnAnyGraphFromAnyStart) {
  std::mt19937 rng(41);
  int apart = 0;
  for (int round = 0; round < 300; ++round) {
    const int n = 1 + static_cast<int>(rng() % 9);
    const Net net = AnyRoads(rng, n, 0, 99);
    const int start = static_cast<int>(rng() % static_cast<unsigned>(n));
    const std::string what = "round " + std::to_string(round) + ", from " + std::to_string(start);
    std::vector<int> dist;
    EXPECT_EQ(BadCaption(FilmDijkstra(net, &dist, start)), "") << what;
    void* g = dij_createGraph(n);
    for (const auto& arc : net.arcs) dij_addEdge(g, arc.from, arc.to, arc.weight);
    const std::vector<int> printed = Numbers(Captured([&] { dij_dijkstra(g, start); }));
    dij_freeGraph(g);
    std::vector<int> theirs;
    for (std::size_t k = 1; k < printed.size(); k += 2) theirs.push_back(printed[k]);  // "vertex \t distance"
    EXPECT_EQ(dist, theirs) << what;
    apart += std::count(dist.begin(), dist.end(), INT_MAX) > 0;
  }
  EXPECT_GT(apart, 0);  // some nodes can't be reached, and both print INT_MAX for them
}

TEST(Greedy, SpanningTreesMatchYourCodeOnAnyGraph) {
  std::mt19937 rng(43);
  int apart = 0, tied = 0;
  for (int round = 0; round < 300; ++round) {
    const int n = 1 + static_cast<int>(rng() % 9);
    const Net net = AnyRoads(rng, n, -9, 99);
    const std::string what = "round " + std::to_string(round);
    const auto run = [&](void* (*create)(int), void (*add)(void*, int, int, int), void (*solve)(void*),
                         void (*release)(void*)) {
      void* g = create(n);
      for (const auto& arc : net.arcs) add(g, arc.from, arc.to, arc.weight);
      const std::string printed = Captured([&] { solve(g); });
      release(g);
      return Numbers(printed);
    };
    std::vector<int> prim, kruskal, boruvka;
    EXPECT_EQ(BadCaption(FilmPrim(net, &prim)), "") << what;
    EXPECT_EQ(BadCaption(FilmKruskal(net, &kruskal)), "") << what;
    EXPECT_EQ(BadCaption(FilmBoruvka(net, &boruvka)), "") << what;
    EXPECT_EQ(prim, run(prim_createGraph, prim_addEdge, prim_prim, prim_freeGraph)) << what;
    EXPECT_EQ(boruvka, run(bor_createGraph, bor_addEdge, bor_boruvka, bor_freeGraph)) << what;
    const std::vector<int> theirs = run(krus_createGraph, krus_addEdge, krus_kruskal, krus_freeGraph);
    std::set<int> weights;
    for (const auto& arc : net.arcs) weights.insert(arc.weight);
    if (weights.size() == net.arcs.size()) {
      EXPECT_EQ(kruskal, theirs) << what;
    } else {  // qsort may put equal edges in any order, so the C may take another edge of the same weight
      ++tied;
      EXPECT_EQ(kruskal.size(), theirs.size()) << what;
      EXPECT_EQ(kruskal.back(), theirs.back()) << what;
    }
    EXPECT_EQ(kruskal.back(), boruvka.back()) << what;  // a graph's least forest has one weight
    if (prim.size() == static_cast<std::size_t>(3 * (n - 1) + 1)) EXPECT_EQ(prim.back(), kruskal.back()) << what;
    else ++apart;  // Prim grows only 0's piece
  }
  EXPECT_GT(apart, 0);
  EXPECT_GT(tied, 0);
}

}  // namespace
}  // namespace algoviz
