#include <gtest/gtest.h>

#include <regex>
#include <string>
#include <vector>

#include "capture.hpp"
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
