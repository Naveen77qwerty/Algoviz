#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <cstring>
#include <random>
#include <regex>
#include <sstream>
#include <vector>

#include "capture.hpp"
#include "core/input.hpp"
#include "core/player.hpp"
#include "fits.hpp"
#include "recorders/dp/dp.hpp"

// Your C functions, renamed per file so they can all be linked (see tests/CMakeLists.txt).
extern "C" {
long long fibonacci(int n);
extern long long fibv_memo[];
long long fibv_topDown(int n);
long long fibv_spaceOptimized(int n);
void fibv_fastDoubling(int n, long long* f, long long* g);
int coin_coinChange(int coins[], int n, int amount);
extern int coinv_memo[];
int coinv_topDown(int coins[], int n, int amount);
int coinv_bfs(int coins[], int n, int amount);
int knap_knapsack01(int weights[], int values[], int n, int capacity);
extern int knapv_memo[51][501];
int knapv_topDown(int wt[], int val[], int n, int i, int w);
int knapv_spaceOptimized(int wt[], int val[], int n, int capacity);
bool subsetSum(int set[], int n, int sum);
extern int subv_memo[51][501];
int subv_topDown(int arr[], int n, int i, int sum);
int subv_spaceOptimized(int arr[], int n, int target);
int lev_levenshtein(char* a, char* b);
extern int levv_memo[101][101];
int levv_topDown(const char* a, const char* b, int i, int j);
int levv_twoRow(const char* a, const char* b);
int lcs_lcs(char* a, char* b);
extern int lcsv_memo[101][101];
int lcsv_topDown(const char* a, const char* b, int i, int j);
int lcsv_twoRow(const char* a, const char* b);
int longestIncreasingSubsequence(int arr[], int n);
int lisv_topDown(int arr[], int n);
int lisv_patience(int arr[], int n);
int matrixChainMultiplication(int dims[], int n);
extern int mcmv_memo[20][20];
int mcmv_topDown(int dims[], int i, int j);
struct BellmanEdge {
  int src, dest, weight;
};
void bellmanFord(BellmanEdge edges[], int V, int E, int source);
void fw_floydWarshall(int graph[][4]);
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

TEST(DynamicProgramming, FibonacciMatchesYourCode) {
  for (int n = 2; n <= 16; ++n) {
    long long a = 0, b = 0, f = 0, g = 0;
    FilmFibonacci(n, &a);
    FilmFibonacciVariants(n, &b);
    for (int i = 0; i <= 91; ++i) fibv_memo[i] = -1;
    fibv_fastDoubling(n, &f, &g);
    EXPECT_EQ(a, fibonacci(n));
    EXPECT_EQ(b, fibv_topDown(n));
    EXPECT_EQ(b, fibv_spaceOptimized(n));
    EXPECT_EQ(b, f);
  }
}

TEST(DynamicProgramming, FibonacciRejectsOutOfRangeIndices) {
  long long answer = 0;
  FilmFibonacci(-3, &answer);
  EXPECT_EQ(answer, -1);
  FilmFibonacciVariants(92, &answer);
  EXPECT_EQ(answer, -1);
  EXPECT_EQ(fibonacci(-3), -1);
  EXPECT_EQ(fibonacci(93), -1);
  EXPECT_EQ(fibonacci(92), 7540113804746346429LL);
  for (int n : {-1, 92}) {
    long long f = 0, g = 0;
    EXPECT_EQ(fibv_topDown(n), -1);
    EXPECT_EQ(fibv_spaceOptimized(n), -1);
    fibv_fastDoubling(n, &f, &g);
    EXPECT_EQ(f, -1);
    EXPECT_EQ(g, -1);
  }
}

TEST(DynamicProgramming, CoinChangeMatchesYourCode) {
  int impossible = 0;
  for (const auto& input : Inputs()) {
    Coins p = MakeCoins(input);
    long long a = 0, b = 0;
    FilmCoinChange(p, &a);
    FilmCoinChangeVariants(p, &b);
    const int n = static_cast<int>(p.coins.size());
    EXPECT_EQ(a, coin_coinChange(p.coins.data(), n, p.amount));
    for (int i = 0; i <= 1000; ++i) coinv_memo[i] = -2;
    EXPECT_EQ(b, coinv_topDown(p.coins.data(), n, p.amount));
    EXPECT_EQ(b, coinv_bfs(p.coins.data(), n, p.amount));
    impossible += a < 0;
  }
  EXPECT_GT(impossible, 0);  // some amounts cannot be made
}

TEST(DynamicProgramming, CoinChangeSkipsNonpositiveCoinsAndChecksAmounts) {
  Coins p{{0, -2, 4, 3}, 6};
  long long answer = 0;
  FilmCoinChange(p, &answer);
  EXPECT_EQ(answer, 2);
  EXPECT_EQ(coin_coinChange(p.coins.data(), 4, 6), 2);
  EXPECT_EQ(coin_coinChange(p.coins.data(), 4, -1), -1);
  for (int amount : {-1, 1001}) {
    EXPECT_EQ(coinv_topDown(p.coins.data(), 4, amount), -1);
    EXPECT_EQ(coinv_bfs(p.coins.data(), 4, amount), -1);
  }
}

TEST(DynamicProgramming, KnapsackMatchesYourCode) {
  for (const auto& input : Inputs()) {
    Knapsack p = MakeKnapsack(input);
    long long a = 0, b = 0;
    FilmKnapsack(p, &a);
    FilmKnapsackVariants(p, &b);
    const int n = static_cast<int>(p.weights.size());
    EXPECT_EQ(a, knap_knapsack01(p.weights.data(), p.values.data(), n, p.capacity));
    std::memset(knapv_memo, -1, sizeof knapv_memo);
    EXPECT_EQ(b, knapv_topDown(p.weights.data(), p.values.data(), n, 0, p.capacity));
    EXPECT_EQ(b, knapv_spaceOptimized(p.weights.data(), p.values.data(), n, p.capacity));
  }
}

TEST(DynamicProgramming, SubsetSumMatchesYourCode) {
  int yes = 0;
  for (const auto& input : Inputs()) {
    Subset p = MakeSubset(input);
    long long a = 0, b = 0;
    FilmSubsetSum(p, &a);
    FilmSubsetSumVariants(p, &b);
    const int n = static_cast<int>(p.set.size());
    EXPECT_EQ(a, subsetSum(p.set.data(), n, p.sum));
    std::memset(subv_memo, -1, sizeof subv_memo);
    EXPECT_EQ(b, subv_topDown(p.set.data(), n, 0, p.sum));
    EXPECT_EQ(b, subv_spaceOptimized(p.set.data(), n, p.sum));
    yes += a == 1;
  }
  EXPECT_GT(yes, 0);
  EXPECT_LT(yes, 60);  // both answers come up
}

TEST(DynamicProgramming, EditDistanceAndLcsMatchYourCode) {
  for (const auto& input : Inputs()) {
    for (Words p : {MakeWords(input), MakeLetters(input)}) {
      long long a = 0, b = 0, c = 0, d = 0;
      FilmLevenshtein(p, &a);
      FilmLevenshteinVariants(p, &b);
      FilmLcs(p, &c);
      FilmLcsVariants(p, &d);
      EXPECT_EQ(a, lev_levenshtein(p.a.data(), p.b.data())) << p.a << " " << p.b;
      std::memset(levv_memo, -1, sizeof levv_memo);
      EXPECT_EQ(b, levv_topDown(p.a.c_str(), p.b.c_str(), 0, 0));
      EXPECT_EQ(b, levv_twoRow(p.a.c_str(), p.b.c_str()));
      EXPECT_EQ(c, lcs_lcs(p.a.data(), p.b.data())) << p.a << " " << p.b;
      std::memset(lcsv_memo, -1, sizeof lcsv_memo);
      EXPECT_EQ(d, lcsv_topDown(p.a.c_str(), p.b.c_str(), 0, 0));
      EXPECT_EQ(d, lcsv_twoRow(p.a.c_str(), p.b.c_str()));
    }
  }
}

TEST(DynamicProgramming, LisMatchesYourCode) {
  for (const auto& input : Inputs()) {
    std::vector<int> arr = MakeSequence(input);
    long long a = 0, b = 0;
    FilmLis(arr, &a);
    FilmLisVariants(arr, &b);
    const int n = static_cast<int>(arr.size());
    EXPECT_EQ(a, longestIncreasingSubsequence(arr.data(), n));
    EXPECT_EQ(b, lisv_topDown(arr.data(), n));
    EXPECT_EQ(b, lisv_patience(arr.data(), n));
  }
}

TEST(DynamicProgramming, MatrixChainMatchesYourCode) {
  for (const auto& input : Inputs()) {
    std::vector<int> dims = MakeDims(input);
    long long a = 0, b = 0;
    FilmMatrixChain(dims, &a);
    FilmMatrixChainVariants(dims, &b);
    const int n = static_cast<int>(dims.size());
    EXPECT_EQ(a, matrixChainMultiplication(dims.data(), n));
    std::memset(mcmv_memo, -1, sizeof mcmv_memo);
    EXPECT_EQ(b, mcmv_topDown(dims.data(), 1, n - 1));
  }
}

TEST(DynamicProgramming, BellmanFordEndsWithTheDistancesYourCodePrints) {
  int cycles = 0;
  for (const auto& input : Inputs()) {
    const Net net = MakeShortestPaths(input, 4, 7, true);
    std::vector<int> dist;
    FilmBellmanFord(net, &dist);
    std::vector<BellmanEdge> edges;
    for (const auto& arc : net.arcs) edges.push_back({arc.from, arc.to, arc.weight});
    const std::string out = Captured([&] { bellmanFord(edges.data(), net.n, static_cast<int>(edges.size()), 0); });
    if (out.find("negative weight cycle") != std::string::npos) {
      EXPECT_TRUE(dist.empty());
      ++cycles;
      continue;
    }
    std::vector<int> printed;
    static const std::regex line("Vertex \\d+: (-?\\d+)");
    for (auto it = std::sregex_iterator(out.begin(), out.end(), line); it != std::sregex_iterator(); ++it) {
      const long long v = std::stoll((*it)[1]);
      printed.push_back(v == INT_MAX ? kInfinity : static_cast<int>(v));
    }
    EXPECT_EQ(dist, printed) << out;
  }
  EXPECT_GT(cycles, 0);  // some graphs have a negative cycle to find
}

TEST(DynamicProgramming, FloydWarshallEndsWithTheMatrixYourCodePrints) {
  for (const auto& input : Inputs()) {
    const Net net = MakeShortestPaths(input, 4, 4, false);  // your file is fixed at V = 4
    std::vector<int> dist;
    FilmFloydWarshall(net, &dist);
    int graph[4][4];
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) graph[i][j] = i == j ? 0 : 99999;
    for (const auto& arc : net.arcs) graph[arc.from][arc.to] = arc.weight;
    std::istringstream out(Captured([&] { fw_floydWarshall(graph); }));
    std::vector<int> printed;
    for (std::string word; out >> word;) printed.push_back(word == "INF" ? kInfinity : std::stoi(word));
    EXPECT_EQ(dist, printed);
  }
}

// Any arcs on n nodes, both ways round or one, weighing -9 to 99, one in six of them negative.
Net AnyArcs(std::mt19937& rng, int n) {
  Net net;
  net.n = n;
  net.directed = net.weighted = true;
  const int percent = std::vector<int>{0, 15, 35, 70, 100}[rng() % 5];
  for (int a = 0; a < n; ++a)
    for (int b = 0; b < n; ++b)
      if (a != b && static_cast<int>(rng() % 100) < percent)
        net.arcs.push_back({a, b, rng() % 6 ? static_cast<int>(rng() % 100) : -1 - static_cast<int>(rng() % 9)});
  std::shuffle(net.arcs.begin(), net.arcs.end(), rng);
  Place(net);
  return net;
}

TEST(DynamicProgramming, BellmanFordMatchesYourCodeOnAnyGraphFromAnyStart) {
  std::mt19937 rng(47);
  int cycles = 0, apart = 0;
  for (int round = 0; round < 300; ++round) {
    const int n = 1 + static_cast<int>(rng() % 9);
    const Net net = AnyArcs(rng, n);
    const int start = static_cast<int>(rng() % static_cast<unsigned>(n));
    const std::string what = "round " + std::to_string(round) + ", from " + std::to_string(start);
    std::vector<int> dist;
    EXPECT_EQ(BadCaption(FilmBellmanFord(net, &dist, start)), "") << what;
    std::vector<BellmanEdge> edges;
    for (const auto& arc : net.arcs) edges.push_back({arc.from, arc.to, arc.weight});
    const std::string out = Captured([&] { bellmanFord(edges.data(), n, static_cast<int>(edges.size()), start); });
    if (out.find("negative weight cycle") != std::string::npos) {
      EXPECT_TRUE(dist.empty()) << what;
      ++cycles;
      continue;
    }
    std::vector<int> printed;
    static const std::regex line("Vertex \\d+: (-?\\d+)");
    for (auto it = std::sregex_iterator(out.begin(), out.end(), line); it != std::sregex_iterator(); ++it) {
      const long long v = std::stoll((*it)[1]);
      printed.push_back(v == INT_MAX ? kInfinity : static_cast<int>(v));
    }
    EXPECT_EQ(dist, printed) << what << "\n" << out;
    apart += std::count(dist.begin(), dist.end(), kInfinity) > 0;
  }
  EXPECT_GT(cycles, 0);
  EXPECT_GT(apart, 0);
}

TEST(DynamicProgramming, FloydWarshallMatchesYourCodeOnAnyFourNodes) {
  std::mt19937 rng(53);
  int below = 0;
  for (int round = 0; round < 300; ++round) {
    const Net net = AnyArcs(rng, 4);  // your file is fixed at V = 4
    std::vector<int> dist;
    const Trace trace = FilmFloydWarshall(net, &dist);
    EXPECT_EQ(BadCaption(trace), "") << round;
    int graph[4][4];
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) graph[i][j] = i == j ? 0 : 99999;
    for (const auto& arc : net.arcs) graph[arc.from][arc.to] = arc.weight;
    std::istringstream out(Captured([&] { fw_floydWarshall(graph); }));
    std::vector<int> printed;
    for (std::string word; out >> word;) printed.push_back(word == "INF" ? kInfinity : std::stoi(word));
    EXPECT_EQ(dist, printed) << round;
    const bool cycle = dist[0] < 0 || dist[5] < 0 || dist[10] < 0 || dist[15] < 0;
    EXPECT_EQ(trace.scenes.back().caption.find("negative cycle") != std::string::npos, cycle) << round;
    below += cycle;
  }
  EXPECT_GT(below, 0);
}

TEST(DynamicProgramming, TheTableShowsWhichCellsACellIsMadeFrom) {
  Player p;
  p.Load(FilmLcs({"AB", "B"}));
  p.ToEnd();
  EXPECT_EQ(p.Picture()->caption, "Done: the longest common subsequence has 1.");
  p.Back();
  EXPECT_EQ(p.Picture()->caption, "B = B: the diagonal + 1 = 1.");
  const auto& grid = std::get<GridPanel>(p.Picture()->panels[0]);
  EXPECT_EQ(grid.cells[2][1].tone, Tone::Change);  // the cell being made
  EXPECT_EQ(grid.cells[1][0].tone, Tone::Look);    // the diagonal it comes from
}

// Any problem the C files can take: from none or nothing to the most their arrays hold, with items
// that weigh nothing, values that repeat and amounts no coin makes.
std::vector<int> Any(std::mt19937& rng, int fewest, int most, int least, int largest) {
  const int n = fewest + static_cast<int>(rng() % static_cast<unsigned>(most - fewest + 1));
  std::vector<int> out(static_cast<std::size_t>(n));
  for (int& v : out) v = least + static_cast<int>(rng() % static_cast<unsigned>(largest - least + 1));
  return out;
}

std::string AnyWord(std::mt19937& rng, int most) {
  static const std::string kAlphabets[] = {"AB", "ABCD", "abcdefghijklmnopqrstuvwxyz", "a b"};
  const std::string& abc = kAlphabets[rng() % 4];
  std::string out(rng() % static_cast<unsigned>(most + 1), ' ');
  for (char& c : out) c = abc[rng() % abc.size()];
  return out;
}

TEST(DynamicProgramming, EveryTableMatchesYourCodeOnAnyProblem) {
  std::mt19937 rng(71);
  for (int n = 0; n <= 91; ++n) {
    long long a = 0, b = 0, f = 0, g = 0;
    const Trace bottom_up = FilmFibonacci(n, &a), variants = FilmFibonacciVariants(n, &b);
    if (n <= 20) {  // past F(20) the numbers outgrow a caption
      EXPECT_EQ(BadCaption(bottom_up), "") << n;
      EXPECT_EQ(BadCaption(variants), "") << n;
    }
    for (int i = 0; i <= 91; ++i) fibv_memo[i] = -1;
    fibv_fastDoubling(n, &f, &g);
    EXPECT_EQ(a, fibonacci(n)) << n;
    EXPECT_EQ(b, fibv_topDown(n)) << n;
    EXPECT_EQ(b, f) << n;
  }
  for (int round = 0; round < 200; ++round) {
    const std::string what = "round " + std::to_string(round);
    long long a = 0, b = 0;

    Coins coins{Any(rng, 0, 5, 1, 20), static_cast<int>(rng() % 31)};
    EXPECT_EQ(BadCaption(FilmCoinChange(coins, &a)), "") << what;
    const int k = static_cast<int>(coins.coins.size());
    EXPECT_EQ(a, coin_coinChange(coins.coins.data(), k, coins.amount)) << what;
    coins.coins.push_back(0);
    coins.coins.push_back(-1);
    EXPECT_EQ(BadCaption(FilmCoinChangeVariants(coins, &b)), "") << what;
    EXPECT_EQ(a, b) << what;  // neither extra denomination changes the optimum
    for (int i = 0; i <= 1000; ++i) coinv_memo[i] = -2;
    EXPECT_EQ(b, coinv_topDown(coins.coins.data(), k + 2, coins.amount)) << what;
    EXPECT_EQ(b, coinv_bfs(coins.coins.data(), k + 2, coins.amount)) << what;

    Knapsack bag{Any(rng, 0, 6, 0, 8), {}, static_cast<int>(rng() % 16)};
    bag.values = Any(rng, static_cast<int>(bag.weights.size()), static_cast<int>(bag.weights.size()), 0, 20);
    EXPECT_EQ(BadCaption(FilmKnapsack(bag, &a)), "") << what;
    EXPECT_EQ(BadCaption(FilmKnapsackVariants(bag, &b)), "") << what;
    const int items = static_cast<int>(bag.weights.size());
    EXPECT_EQ(a, knap_knapsack01(bag.weights.data(), bag.values.data(), items, bag.capacity)) << what;
    std::memset(knapv_memo, -1, sizeof knapv_memo);
    EXPECT_EQ(b, knapv_topDown(bag.weights.data(), bag.values.data(), items, 0, bag.capacity)) << what;
    EXPECT_EQ(b, knapv_spaceOptimized(bag.weights.data(), bag.values.data(), items, bag.capacity)) << what;

    Subset subset{Any(rng, 0, 7, 0, 12), static_cast<int>(rng() % 21)};
    EXPECT_EQ(BadCaption(FilmSubsetSum(subset, &a)), "") << what;
    EXPECT_EQ(BadCaption(FilmSubsetSumVariants(subset, &b)), "") << what;
    const int count = static_cast<int>(subset.set.size());
    EXPECT_EQ(a, subsetSum(subset.set.data(), count, subset.sum)) << what;
    std::memset(subv_memo, -1, sizeof subv_memo);
    EXPECT_EQ(b, subv_topDown(subset.set.data(), count, 0, subset.sum)) << what;
    EXPECT_EQ(b, subv_spaceOptimized(subset.set.data(), count, subset.sum)) << what;

    Words words{AnyWord(rng, 9), AnyWord(rng, 9)};
    const std::string pair = what + " \"" + words.a + "\" \"" + words.b + "\"";
    long long c = 0, d = 0;
    EXPECT_EQ(BadCaption(FilmLevenshtein(words, &a)), "") << pair;
    EXPECT_EQ(BadCaption(FilmLevenshteinVariants(words, &b)), "") << pair;
    EXPECT_EQ(BadCaption(FilmLcs(words, &c)), "") << pair;
    EXPECT_EQ(BadCaption(FilmLcsVariants(words, &d)), "") << pair;
    EXPECT_EQ(a, lev_levenshtein(words.a.data(), words.b.data())) << pair;
    std::memset(levv_memo, -1, sizeof levv_memo);
    EXPECT_EQ(b, levv_topDown(words.a.c_str(), words.b.c_str(), 0, 0)) << pair;
    EXPECT_EQ(b, levv_twoRow(words.a.c_str(), words.b.c_str())) << pair;
    EXPECT_EQ(c, lcs_lcs(words.a.data(), words.b.data())) << pair;
    std::memset(lcsv_memo, -1, sizeof lcsv_memo);
    EXPECT_EQ(d, lcsv_topDown(words.a.c_str(), words.b.c_str(), 0, 0)) << pair;
    EXPECT_EQ(d, lcsv_twoRow(words.a.c_str(), words.b.c_str())) << pair;

    std::vector<int> arr = Any(rng, 0, 12, rng() % 2 ? -9 : 1, rng() % 2 ? 9 : 999);
    if (round == 0) arr.clear();
    EXPECT_EQ(BadCaption(FilmLis(arr, &a)), "") << what;
    EXPECT_EQ(BadCaption(FilmLisVariants(arr, &b)), "") << what;
    const int length = static_cast<int>(arr.size());
    EXPECT_EQ(a, longestIncreasingSubsequence(arr.data(), length)) << what;
    EXPECT_EQ(b, lisv_topDown(arr.data(), length)) << what;
    EXPECT_EQ(b, lisv_patience(arr.data(), length)) << what;
    EXPECT_EQ(a, b) << what;

    std::vector<int> dims = Any(rng, 2, 8, 1, 30);
    EXPECT_EQ(BadCaption(FilmMatrixChain(dims, &a)), "") << what;
    EXPECT_EQ(BadCaption(FilmMatrixChainVariants(dims, &b)), "") << what;
    const int sizes = static_cast<int>(dims.size());
    EXPECT_EQ(a, matrixChainMultiplication(dims.data(), sizes)) << what;
    std::memset(mcmv_memo, -1, sizeof mcmv_memo);
    EXPECT_EQ(b, mcmv_topDown(dims.data(), 1, sizes - 1)) << what;
  }
}

TEST(DynamicProgramming, MatrixChainWithNoMatricesCostsZero) {
  int size = 5;
  EXPECT_EQ(matrixChainMultiplication(&size, 1), 0);
  EXPECT_EQ(matrixChainMultiplication(nullptr, 0), 0);
  for (const auto& dims : {std::vector<int>{}, std::vector<int>{5}}) {
    long long answer = -1;
    EXPECT_EQ(BadCaption(FilmMatrixChain(dims, &answer)), "");
    EXPECT_EQ(answer, 0);
  }
}

}  // namespace
}  // namespace algoviz

TEST(DynamicProgrammingSafety, NegativeItemsAndFixedBounds) {
  int items[] = {-1, 2}, values[] = {100, 3};
  EXPECT_EQ(knap_knapsack01(items, values, 2, 2), 3);
  for (auto& row : knapv_memo) std::fill(std::begin(row), std::end(row), -1);
  EXPECT_EQ(knapv_topDown(items, values, 2, 0, 2), 3);
  EXPECT_EQ(knapv_spaceOptimized(items, values, 2, 2), 3);
  EXPECT_EQ(knapv_topDown(items, values, 51, 0, 2), -1);
  EXPECT_EQ(knapv_spaceOptimized(items, values, 2, 501), -1);
  EXPECT_TRUE(subsetSum(items, 2, 2));
  for (auto& row : subv_memo) std::fill(std::begin(row), std::end(row), -1);
  EXPECT_EQ(subv_topDown(items, 2, 0, 2), 1);
  EXPECT_EQ(subv_spaceOptimized(items, 2, 2), 1);
  EXPECT_EQ(subv_topDown(items, 51, 0, 2), -1);
  EXPECT_EQ(subv_spaceOptimized(items, 2, 501), -1);
  long long answer = -1;
  algoviz::FilmKnapsack({{-1, 2}, {100, 3}, 2}, &answer);
  EXPECT_EQ(answer, 3);
  algoviz::FilmKnapsackVariants({{-1, 2}, {100, 3}, 2}, &answer);
  EXPECT_EQ(answer, 3);
  algoviz::FilmSubsetSum({{-1, 2}, 2}, &answer);
  EXPECT_EQ(answer, 1);
  algoviz::FilmSubsetSumVariants({{-1, 2}, 2}, &answer);
  EXPECT_EQ(answer, 1);
}

TEST(DynamicProgrammingSafety, LevenshteinRejectsLongStrings) {
  const std::string long_word(101, 'a');
  EXPECT_EQ(levv_topDown(long_word.c_str(), "a", 0, 0), -1);
  EXPECT_EQ(levv_twoRow("a", long_word.c_str()), -1);
}
