#pragma once
#include <array>
#include <string>
#include <vector>

#include "core/step.hpp"
#include "recorders/dp/dp.hpp"
#include "recorders/graphs/net.hpp"

// The greedy programs in third_party/dsa/C/Algorithms/Greedy. Each Make* builds a problem from the
// input; where a C file sorts with qsort, which does not keep ties in order, the problems have no
// ties, so there is one right answer to check against.
namespace algoviz {

struct Activity {
  int start = 0;
  int finish = 0;
};
std::vector<Activity> MakeActivities(const std::vector<int>& input);  // no two finish together
// `chosen` receives start, finish of each activity taken, in the order printed.
Trace FilmActivitySelection(std::vector<Activity> activities, std::vector<int>* chosen = nullptr);

Coins MakeGreedyCoins(const std::vector<int>& input);  // sometimes greedy fails, or is not the best
// `used` receives each coin taken, then the count, or -1 if some amount is left over.
Trace FilmGreedyCoinChange(const Coins& coins, std::vector<int>* used = nullptr);

struct Item {
  int weight = 0;
  int value = 0;
};
struct Bag {
  std::vector<Item> items;
  int capacity = 0;
};
Bag MakeBag(const std::vector<int>& input);  // no two items worth the same per unit
Trace FilmFractionalKnapsack(const Bag& bag, double* value = nullptr);

std::vector<int> MakeGains(const std::vector<int>& input);  // -9 to 9
Trace FilmKadane(const std::vector<int>& gains, int* best = nullptr);

using Preferences = std::array<std::array<int, 4>, 8>;  // rows 0-3 the men's lists, 4-7 the women's
Preferences MakePreferences(const std::vector<int>& input);
Trace FilmGaleShapley(const Preferences& prefer, std::vector<int>* partner = nullptr);  // each woman's man

struct Frequencies {
  std::string chars;
  std::vector<int> counts;
};
Frequencies MakeFrequencies(const std::vector<int>& input);
Trace FilmHuffman(const Frequencies& letters, std::vector<std::string>* codes = nullptr);  // "a: 010"

Net MakeDistinctWeights(const std::vector<int>& input);  // for the three spanning trees
Net MakeRoads(const std::vector<int>& input);            // for Dijkstra
// `printed` receives the numbers the C function prints: the distances for Dijkstra (INT_MAX for a
// node it can't reach); for the spanning trees, from, to and weight of each edge taken, then the total.
Trace FilmDijkstra(const Net& net, std::vector<int>* printed = nullptr, int start = 0);
Trace FilmPrim(const Net& net, std::vector<int>* printed = nullptr);
Trace FilmKruskal(const Net& net, std::vector<int>* printed = nullptr);
Trace FilmBoruvka(const Net& net, std::vector<int>* printed = nullptr);

Trace RecordActivitySelection(std::vector<int> input);
Trace RecordGreedyCoinChange(std::vector<int> input);
Trace RecordFractionalKnapsack(std::vector<int> input);
Trace RecordKadane(std::vector<int> input);
Trace RecordGaleShapley(std::vector<int> input);
Trace RecordHuffman(std::vector<int> input);
Trace RecordDijkstra(std::vector<int> input);
Trace RecordPrim(std::vector<int> input);
Trace RecordKruskal(std::vector<int> input);
Trace RecordBoruvka(std::vector<int> input);

}  // namespace algoviz
