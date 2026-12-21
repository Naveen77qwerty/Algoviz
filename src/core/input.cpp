#include "core/input.hpp"

#include <algorithm>
#include <functional>
#include <random>
#include <utility>

namespace algoviz {

std::vector<int> MakeInput(InputKind kind, int size, std::uint32_t seed) {
  std::mt19937 rng(seed);
  std::vector<int> values(size);
  for (int& v : values) v = 1 + static_cast<int>(rng() % 99);
  if (kind == InputKind::Reversed) std::sort(values.begin(), values.end(), std::greater<>());
  if (kind == InputKind::NearlySorted && size > 1) {
    std::sort(values.begin(), values.end());
    for (int k = 0; k < std::max(1, size / 10); ++k) {
      const int at = static_cast<int>(rng() % (size - 1));
      std::swap(values[at], values[at + 1]);
    }
  }
  if (kind == InputKind::FewUnique) {
    for (int& v : values) v = 20 * (1 + v % 4);
  }
  return values;
}

std::string_view Name(InputKind kind) {
  switch (kind) {
    case InputKind::Random: return "random";
    case InputKind::Reversed: return "reversed";
    case InputKind::NearlySorted: return "nearly sorted";
    case InputKind::FewUnique: return "few unique";
  }
  return "";
}

}  // namespace algoviz
