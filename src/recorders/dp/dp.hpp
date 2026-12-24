#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"
#include "recorders/graphs/net.hpp"

// Dynamic programming, drawn as the table filling in. Each follows the matching file in
// third_party/dsa/C/Algorithms/DP; a Variants file shows its other ways one after another. The
// Film* versions take the problem as it is, which is what the tests use; `answer`, if given,
// receives what the C function returns.
namespace algoviz {

struct Coins {
  std::vector<int> coins;
  int amount = 0;
};
struct Knapsack {
  std::vector<int> weights;
  std::vector<int> values;
  int capacity = 0;
};
struct Subset {
  std::vector<int> set;
  int sum = 0;
};
struct Words {
  std::string a;
  std::string b;
};

Coins MakeCoins(const std::vector<int>& input);
Knapsack MakeKnapsack(const std::vector<int>& input);
Subset MakeSubset(const std::vector<int>& input);
Words MakeWords(const std::vector<int>& input);    // two real words, for edit distance
Words MakeLetters(const std::vector<int>& input);  // two strings of A to D, for LCS
std::vector<int> MakeDims(const std::vector<int>& input);  // n + 1 sizes for n matrices
std::vector<int> MakeSequence(const std::vector<int>& input);  // the first values of the input
Net MakeShortestPaths(const std::vector<int>& input, int least, int most, bool negative);

Trace FilmFibonacci(int n, long long* answer = nullptr);
Trace FilmFibonacciVariants(int n, long long* answer = nullptr);
Trace FilmCoinChange(const Coins& p, long long* answer = nullptr);
Trace FilmCoinChangeVariants(const Coins& p, long long* answer = nullptr);
Trace FilmKnapsack(const Knapsack& p, long long* answer = nullptr);
Trace FilmKnapsackVariants(const Knapsack& p, long long* answer = nullptr);
Trace FilmSubsetSum(const Subset& p, long long* answer = nullptr);
Trace FilmSubsetSumVariants(const Subset& p, long long* answer = nullptr);
Trace FilmLevenshtein(const Words& p, long long* answer = nullptr);
Trace FilmLevenshteinVariants(const Words& p, long long* answer = nullptr);
Trace FilmLcs(const Words& p, long long* answer = nullptr);
Trace FilmLcsVariants(const Words& p, long long* answer = nullptr);
Trace FilmLis(const std::vector<int>& arr, long long* answer = nullptr);
Trace FilmLisVariants(const std::vector<int>& arr, long long* answer = nullptr);
Trace FilmMatrixChain(const std::vector<int>& dims, long long* answer = nullptr);
Trace FilmMatrixChainVariants(const std::vector<int>& dims, long long* answer = nullptr);
// `dist` receives the distances from `start`, or is left empty if a negative cycle is found.
Trace FilmBellmanFord(const Net& net, std::vector<int>* dist = nullptr, int start = 0);
// `dist` receives the matrix row by row, kInfinity where there is no path.
Trace FilmFloydWarshall(const Net& net, std::vector<int>* dist = nullptr);

Trace RecordFibonacci(std::vector<int> input);
Trace RecordFibonacciVariants(std::vector<int> input);
Trace RecordCoinChange(std::vector<int> input);
Trace RecordCoinChangeVariants(std::vector<int> input);
Trace RecordKnapsack(std::vector<int> input);
Trace RecordKnapsackVariants(std::vector<int> input);
Trace RecordSubsetSum(std::vector<int> input);
Trace RecordSubsetSumVariants(std::vector<int> input);
Trace RecordLevenshtein(std::vector<int> input);
Trace RecordLevenshteinVariants(std::vector<int> input);
Trace RecordLcs(std::vector<int> input);
Trace RecordLcsVariants(std::vector<int> input);
Trace RecordLis(std::vector<int> input);
Trace RecordLisVariants(std::vector<int> input);
Trace RecordMatrixChain(std::vector<int> input);
Trace RecordMatrixChainVariants(std::vector<int> input);
Trace RecordBellmanFord(std::vector<int> input);
Trace RecordFloydWarshall(std::vector<int> input);

}  // namespace algoviz
