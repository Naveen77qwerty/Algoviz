#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

namespace algoviz {

enum class InputKind { Random, Reversed, NearlySorted, FewUnique };

// Values are 1..99. The same seed always gives the same array.
std::vector<int> MakeInput(InputKind kind, int size, std::uint32_t seed);
std::string_view Name(InputKind kind);

}  // namespace algoviz
