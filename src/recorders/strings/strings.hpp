#pragma once
#include <string>
#include <vector>

#include "core/step.hpp"

// String matching, drawn as the text with the pattern sliding along under it. Each follows the
// matching file in third_party/dsa/C/Algorithms/Strings.
namespace algoviz {

// A text of A, B and C, and a pattern copied from somewhere in it, so it is found at least once.
struct Strings {
  std::string text;
  std::string pattern;
};
Strings MakeStrings(const std::vector<int>& input);

// `found`, if given, receives where the pattern starts in the text, as the C files print it.
Trace FilmKmp(const Strings& s, std::vector<int>* found = nullptr);
Trace FilmBoyerMoore(const Strings& s, std::vector<int>* found = nullptr);
Trace FilmRabinKarp(const Strings& s, std::vector<int>* found = nullptr);

Trace RecordKmp(std::vector<int> input);
Trace RecordBoyerMoore(std::vector<int> input);
Trace RecordRabinKarp(std::vector<int> input);

}  // namespace algoviz
