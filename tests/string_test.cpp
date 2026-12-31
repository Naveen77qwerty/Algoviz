#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
#include "fits.hpp"
#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/strings/strings.hpp"

extern "C" {
int kmpSearch(const char* text, const char* pattern);
int boyerMoore(const char* text, const char* pattern);
int rabinKarp(const char* text, const char* pattern);
}
std::vector<int> kmp_search_cpp(const std::string& text, const std::string& pattern);
std::vector<int> boyer_moore_cpp(const std::string& text, const std::string& pattern);
std::vector<int> rabin_karp_cpp(const std::string& text, const std::string& pattern);

namespace algoviz {
namespace {

// "Pattern found at index 3" lines, as your C files print them
std::vector<int> Printed(const std::string& out) {
  std::vector<int> at;
  static const std::regex line("found at index (\\d+)");
  for (auto it = std::sregex_iterator(out.begin(), out.end(), line); it != std::sregex_iterator(); ++it)
    at.push_back(std::stoi((*it)[1]));
  return at;
}

std::vector<Strings> Problems() {
  std::vector<Strings> all;
  for (std::uint32_t seed = 1; seed <= 60; ++seed)
    for (InputKind kind : {InputKind::Random, InputKind::FewUnique})
      all.push_back(MakeStrings(MakeInput(kind, 4 + static_cast<int>(seed % 12) * 4, seed)));
  // your own example
  all.push_back({"ABABDABACDABABCABABABAB", "ABABCABAB"});
  all.push_back({"AAAAAA", "AA"});  // overlapping finds
  return all;
}

using Film = Trace (*)(const Strings&, std::vector<int>*);
using C = int (*)(const char*, const char*);
using Cpp = std::vector<int> (*)(const std::string&, const std::string&);

void ExpectSameFinds(Film film, C c, Cpp cpp) {
  for (const Strings& s : Problems()) {
    std::vector<int> found;
    film(s, &found);
    int count = 0;
    const auto printed = Printed(Captured([&] { count = c(s.text.c_str(), s.pattern.c_str()); }));
    EXPECT_EQ(found, printed) << s.text << " / " << s.pattern;
    EXPECT_EQ(static_cast<int>(found.size()), count);
    EXPECT_EQ(found, cpp(s.text, s.pattern)) << s.text << " / " << s.pattern;
  }
}

// Any text and pattern: two letters or twenty-six, spaces, bytes past 127, an empty pattern, one
// longer than the text. The truth is every place the pattern starts, overlaps too, and none for
// an empty pattern, as the C files have it.
TEST(Strings, AllThreeMatchYourCodeOnAnyText) {
  std::mt19937 rng(59);
  const std::string alphabets[] = {"AB", "ABC", "abcdefghijklmnopqrstuvwxyz", "a b", "01", "\xc3\xa9t", "xyz\xe9"};
  int empty = 0, longer = 0, many = 0;
  for (int round = 0; round < 600; ++round) {
    const std::string& abc = alphabets[rng() % std::size(alphabets)];
    const auto word = [&](std::size_t length) {
      std::string w;
      while (w.size() < length) w += abc[rng() % abc.size()];
      return w;
    };
    Strings s;
    s.text = word(rng() % 22);
    switch (rng() % 6) {
      case 0: break;  // empty
      case 1: s.pattern = word(s.text.size() + 1 + rng() % 3); break;
      case 2:
        if (!s.text.empty()) {
          const std::size_t at = rng() % s.text.size();
          s.pattern = s.text.substr(at, 1 + rng() % (s.text.size() - at));
          break;
        }
        [[fallthrough]];
      default: s.pattern = word(1 + rng() % 5);
    }
    std::vector<int> truth;
    for (std::size_t at = s.text.find(s.pattern); !s.pattern.empty() && at != std::string::npos;
         at = s.text.find(s.pattern, at + 1))
      truth.push_back(static_cast<int>(at));
    const bool ascii = std::all_of(s.text.begin(), s.text.end(), [](char c) { return c > 0; }) &&
                       std::all_of(s.pattern.begin(), s.pattern.end(), [](char c) { return c > 0; });
    const std::string what = "\"" + s.text + "\" / \"" + s.pattern + "\"";
    // addresses, not names: GCC 13 deduces a tuple of function types from bare names
    for (const auto& [film, c, cpp] : {std::tuple{&FilmKmp, &kmpSearch, &kmp_search_cpp},
                                       std::tuple{&FilmBoyerMoore, &boyerMoore, &boyer_moore_cpp},
                                       std::tuple{&FilmRabinKarp, &rabinKarp, &rabin_karp_cpp}}) {
      std::vector<int> found;
      const Trace trace = film(s, &found);
      if (ascii) {  // the app takes only ASCII, one letter to a cell
        EXPECT_EQ(BadCaption(trace), "") << what;
      }
      EXPECT_EQ(found, truth) << what;
      int count = -1;
      const auto run = c;  // a copy: Clang 14 can't capture a structured binding in a lambda
      EXPECT_EQ(Printed(Captured([&] { count = run(s.text.c_str(), s.pattern.c_str()); })), truth) << what;
      EXPECT_EQ(count, static_cast<int>(truth.size())) << what;
      EXPECT_EQ(cpp(s.text, s.pattern), truth) << what;
    }
    empty += s.pattern.empty();
    longer += s.pattern.size() > s.text.size();
    many += truth.size() > 5;
  }
  EXPECT_GT(empty, 0);
  EXPECT_GT(longer, 0);
  EXPECT_GT(many, 0);
}

TEST(Strings, KmpFindsWhatYourCodeFinds) { ExpectSameFinds(FilmKmp, kmpSearch, kmp_search_cpp); }
TEST(Strings, BoyerMooreFindsWhatYourCodeFinds) { ExpectSameFinds(FilmBoyerMoore, boyerMoore, boyer_moore_cpp); }
TEST(Strings, RabinKarpFindsWhatYourCodeFinds) { ExpectSameFinds(FilmRabinKarp, rabinKarp, rabin_karp_cpp); }

TEST(Strings, ThePatternIsAlwaysInTheTextAndTheTextGrowsWithTheInput) {
  for (int size : {4, 24, 48}) {
    const Strings s = MakeStrings(MakeInput(InputKind::Random, size, 7));
    EXPECT_NE(s.text.find(s.pattern), std::string::npos);
    EXPECT_LE(s.text.size(), 20u);
  }
  EXPECT_EQ(MakeStrings(MakeInput(InputKind::Random, 4, 7)).text.size(), 10u);
}

TEST(Strings, KmpBuildsTheLpsTableBeforeItSearches) {
  Player p;
  p.Load(FilmKmp({"ABABCABAB", "ABAB"}));
  EXPECT_EQ(p.Picture()->caption, "First, lps: the longest border of each prefix.");
  p.ToEnd();
  EXPECT_EQ(p.Picture()->caption, "Done: found at 0 and 5.");
}

TEST(Strings, RabinKarpChecksTheLettersOnlyWhenTheHashesMatch) {
  Player p;
  p.Load(FilmRabinKarp({"ABCAB", "AB"}));
  p.ToEnd();
  EXPECT_EQ(p.Picture()->tally, "hash checks 4  letter checks 4");  // two hits of two letters
}

}  // namespace
}  // namespace algoviz
