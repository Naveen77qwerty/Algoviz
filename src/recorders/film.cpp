#include "recorders/film.hpp"

#include <algorithm>
#include <cstdint>

namespace algoviz {

Film::Film(std::vector<int> input) { trace_.input = std::move(input); }

void Film::Shot(std::vector<Panel> panels, std::string caption) {
  std::string tally;
  for (const auto& [name, count] : counts_) tally += (tally.empty() ? "" : "  ") + name + " " + std::to_string(count);
  const int index = static_cast<int>(trace_.scenes.size());
  if (index > 0) trace_.steps.push_back({Op::Show, index, -1, 0, index - 1});
  trace_.scenes.push_back({std::move(panels), std::move(caption), std::move(tally)});
}

int& Film::Count(const std::string& name) {
  for (auto& [have, count] : counts_)
    if (have == name) return count;
  return counts_.emplace_back(name, 0).second;
}

Trace Film::Take() { return std::move(trace_); }

std::mt19937 Seeded(const std::vector<int>& input) {
  std::uint32_t seed = 2166136261u;  // FNV-1a over the values
  for (int v : input) seed = (seed ^ static_cast<std::uint32_t>(v)) * 16777619u;
  return std::mt19937(seed);
}

int Sized(const std::vector<int>& input, int lo, int hi) {
  const int n = std::clamp(static_cast<int>(input.size()), 4, 48);
  return lo + ((hi - lo) * (n - 4) + 22) / 44;
}

}  // namespace algoviz
