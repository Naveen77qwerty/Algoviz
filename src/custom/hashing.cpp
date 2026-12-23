// Your own words for the Bloom filter.
#include <algorithm>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/hashing/hashes.hpp"

namespace algoviz {
namespace {

constexpr std::size_t kLongestItem = 12;  // "add(...): bits 123, 245 and 200 are 1." fits
constexpr int kMostAdded = 40;            // enough to fill the 256 bits and see false positives

std::string Quote(const std::string& s) { return "\"" + s + "\""; }

std::string BloomText(const std::vector<int>& input) {
  const BloomScript s = MakeBloomScript(input);
  std::string add = "add:", check = "check:";
  for (const auto& item : s.added) add += " " + item;
  for (const auto& item : s.queries) check += " " + item;
  return add + "\n" + check;
}

Outcome RunBloom(const std::string& text) {
  Form f(text, {{"add", "the items put in the filter; quote any with spaces"},
                {"check", "items to ask mightContain about", false}});
  const auto added = f.Texts("add");
  const auto queries = f.Find("check") ? f.Texts("check") : std::optional<std::vector<std::string>>(
                                                                std::vector<std::string>{});
  if (!added || !queries) return f.Refused();
  const int line = f.Find("add")->line, check_line = f.Find("check") ? f.Find("check")->line : 0;
  if (added->empty() || static_cast<int>(added->size()) > kMostAdded) {
    f.Refuse(line, std::to_string(added->size()) + " items given; give 1 to 40, enough to fill most of the 256 "
                   "bits.");
    return f.Refused();
  }
  if (queries->size() > 8) {
    f.Refuse(check_line, std::to_string(queries->size()) + " items given; 8 checks are plenty.");
    return f.Refused();
  }
  for (const auto* list : {&*added, &*queries})
    for (const auto& item : *list)
      if (item.size() > kLongestItem) {
        f.Refuse(list == &*added ? line : check_line,
                 Quote(item) + " is " + std::to_string(item.size()) + " letters; 12 fit in the captions.");
        return f.Refused();
      }
  std::vector<int> out;  // mightContain of each check, then the 32 bytes
  Trace trace = FilmBloom({*added, *queries}, &out);
  for (std::size_t k = 0; k < added->size(); ++k) {
    const auto& item = (*added)[k];
    if (std::find(added->begin(), added->begin() + static_cast<long>(k), item) != added->begin() + static_cast<long>(k)) {
      f.Note(line, "Adding " + Quote(item) + " again sets the same 3 bits, so nothing changes.");
      break;
    }
  }
  int set = 0;
  for (std::size_t b = queries->size(); b < out.size(); ++b) set += __builtin_popcount(static_cast<unsigned>(out[b]));
  if (set > 128)
    f.Note(line, std::to_string(set) + " of the 256 bits are 1: the fuller the filter, the likelier a word never added "
                 "finds all 3 of its bits set.");
  for (std::size_t q = 0; q < queries->size(); ++q) {
    const auto& item = (*queries)[q];
    if (out[q] && std::find(added->begin(), added->end(), item) == added->end()) {
      f.Note(check_line, Quote(item) + " was never added, yet its 3 bits are all 1, set by other items: a false "
                         "positive. A Bloom filter can say \"probably\" wrongly, but never \"absent\" wrongly.");
      break;
    }
  }
  return f.Run(std::move(trace));
}

}  // namespace

void AddHashing(Customs& all) {
  all["data_structures/non-linear/Hashing/BloomFilter"] = {
      "add: 1 to 40 items; check: items to ask about (quote any with spaces)",
      BloomText, RunBloom,
      {{"the C's own example", "add: apple banana cherry\ncheck: apple banana cherry grape mango"},
       {"an item added twice", "add: fig fig date\ncheck: fig"},
       {"a false positive", "add: w0 w1 w2 w3 w4 w5 w6 w7 w8 w9 w10 w11 w12 w13 w14 w15 w16 w17 w18 w19 w20 w21 w22 "
                            "w23 w24 w25 w26 w27 w28 w29 w30 w31 w32 w33 w34 w35 w36 w37 w38 w39\ncheck: w5 hen cat ram dog"},
       {"words with spaces", "add: \"new york\" paris\ncheck: \"new york\" york"},
       {"the most: 40 items", "add: a b c d e f g h i j k l m n o p q r s t u v w x y z aa bb cc dd ee ff gg hh ii "
                              "jj kk ll mm nn\ncheck: a zz"},
       {"no items (refused)", "add:\ncheck: apple"}}};
}

}  // namespace algoviz
