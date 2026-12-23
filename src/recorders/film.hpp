#pragma once
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "core/step.hpp"

namespace algoviz {

// Records a program drawn as pictures: one Shot per step, each with a caption saying what just
// happened. The first shot is shown before any step. Counters raised with Count() are shown under
// every shot taken after.
class Film {
 public:
  explicit Film(std::vector<int> input = {});
  void Shot(std::vector<Panel> panels, std::string caption);
  int& Count(const std::string& name);  // shown in the order they were first used
  Trace Take();

 private:
  Trace trace_;
  std::vector<std::pair<std::string, int>> counts_;
};

// The same input always makes the same problem.
std::mt19937 Seeded(const std::vector<int>& input);
// How big to make a problem: `lo` for the fewest values (4), `hi` for the most (48).
int Sized(const std::vector<int>& input, int lo, int hi);

}  // namespace algoviz
