// Your own text and pattern for the three string matchers.
#include <algorithm>
#include <cctype>
#include <string>

#include "custom/form.hpp"
#include "custom/registry.hpp"
#include "recorders/strings/strings.hpp"

namespace algoviz {
namespace {

std::string S(int v) { return std::to_string(v); }

// A letter to a column, run together, after the row names: 42 fit across.
constexpr int kLongestText = 42;

enum class Matcher { Kmp, BoyerMoore, RabinKarp };

const char* Function(Matcher m) {
  return m == Matcher::Kmp ? "kmpSearch" : m == Matcher::BoyerMoore ? "boyerMoore" : "rabinKarp";
}

// In quotes when it would not read back as one value.
std::string Quoted(const std::string& s) {
  return s.empty() || s.find_first_of(" ,#") != std::string::npos ? "\"" + s + "\"" : s;
}

std::vector<int> Starts(const std::string& text, const std::string& pattern) {  // overlapping too
  std::vector<int> at;
  for (std::size_t k = text.find(pattern); !pattern.empty() && k != std::string::npos; k = text.find(pattern, k + 1))
    at.push_back(static_cast<int>(k));
  return at;
}

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

template <Matcher kWhich>
Outcome RunMatch(const std::string& text) {
  const char* function = Function(kWhich);
  Form f(text, {{"text", "the text to search; quote it to keep spaces, as \"GEEKS FOR GEEKS\""},
                {"pattern", "what to find in the text"}});
  const auto in = f.One("text", function);
  const auto pattern = f.One("pattern", function);
  if (!in || !pattern) return f.Refused();
  const int text_line = f.Find("text")->line, line = f.Find("pattern")->line;
  const int n = static_cast<int>(in->size()), m = static_cast<int>(pattern->size());
  if (n > kLongestText) {
    f.Refuse(text_line, "The text has " + S(n) + " letters; " + S(kLongestText) + " fit across, a letter to a column.");
    return f.Refused();
  }
  if (kWhich == Matcher::Kmp && m > 10) {
    f.Refuse(line, "The pattern has " + S(m) + " letters; lps keeps a number up to m-1 under each, and 10 letters keep "
                   "each to one digit, so they line up.");
    return f.Refused();
  }
  if (kWhich == Matcher::Kmp && n + m > kLongestText + 1) {
    f.Refuse(line, S(n) + " letters of text and " + S(m) + " of pattern: KMP can slide the pattern to hang m-1 past "
                   "the text's end, so together they fit in " + S(kLongestText + 1) + ".");
    return f.Refused();
  }
  if (kWhich == Matcher::BoyerMoore && m > 16) {
    f.Refuse(line, "The pattern has " + S(m) + " letters; the good suffix table has a column for each and one more, "
                   "and 16 letters is what fits across.");
    return f.Refused();
  }
  if (m > kLongestText) {
    f.Refuse(line, "The pattern has " + S(m) + " letters; " + S(kLongestText) + " fit across, a letter to a column.");
    return f.Refused();
  }
  const std::string name = function;
  if (m == 0)
    f.Note(line, "An empty pattern is in every text, at every place, but " + name + " returns 0 when m == 0, so "
                 "main prints \"Pattern not found\".");
  else if (m > n)
    f.Note(line, "The pattern is longer than the text, so " + name + " returns 0 before it looks, and main prints "
                 "\"Pattern not found\".");
  const std::vector<int> found = Starts(*in, *pattern);
  if (m > 0 && m <= n && found.empty() && !Starts(Lower(*in), Lower(*pattern)).empty())
    f.Note(line, "The pattern is there in other case, but C compares bytes, and 'a' (97) is not 'A' (65).");
  for (std::size_t k = 1; k < found.size(); ++k)
    if (found[k] - found[k - 1] < m) {
      f.Note(line, kWhich == Matcher::Kmp
                       ? "Finds overlap: after one, j = lps[m-1] keeps its border, so the next starts inside it."
                   : kWhich == Matcher::BoyerMoore
                       ? "Finds overlap: after one, shift[0] slides only as far as the pattern's own border allows."
                       : "Finds overlap: every window is hashed, one letter on from the last.");
      break;
    }
  if (kWhich == Matcher::RabinKarp && m > 0 && m <= n) {
    const auto hash = [](const std::string& s) {
      int h = 0;
      for (char c : s) h = (256 * h + static_cast<unsigned char>(c)) % 101;
      return h;
    };
    int alarms = 0;
    for (int i = 0; i + m <= n; ++i) {
      const std::string window = in->substr(static_cast<std::size_t>(i), static_cast<std::size_t>(m));
      alarms += hash(window) == hash(*pattern) && window != *pattern;
    }
    if (alarms)
      f.Note(line, S(alarms) + (alarms == 1 ? " window has" : " windows have") + " the pattern's hash, " +
                       S(hash(*pattern)) + ", but other letters: " + (alarms == 1 ? "a false alarm" : "false alarms") +
                       " strncmp catches.");
  }
  if ((*in + *pattern).find(' ') != std::string::npos)
    f.Note(text_line, "Spaces are drawn as ␣, so you can see them line up.");
  const Strings s{*in, *pattern};
  return f.Run(kWhich == Matcher::Kmp          ? FilmKmp(s)
               : kWhich == Matcher::BoyerMoore ? FilmBoyerMoore(s)
                                               : FilmRabinKarp(s));
}

std::string MatchText(const std::vector<int>& input) {
  const Strings s = MakeStrings(input);
  return "text: " + Quoted(s.text) + "\npattern: " + Quoted(s.pattern);
}

std::vector<Example> Examples(Matcher which) {
  std::vector<Example> all;
  if (which == Matcher::Kmp)
    all = {{"KMP.c's own strings", "text: ABABDABACDABABCABABABAB\npattern: ABABCABAB"},
           {"a border to fall back on", "text: AAAABAAAAAB\npattern: AAAAB"}};
  if (which == Matcher::BoyerMoore)
    all = {{"BoyerMoore.c's own strings", "text: ABAAABCDABAAABAAABAB\npattern: ABAAAB"},
           {"a letter not in the pattern skips far", "text: \"HERE IS A SIMPLE EXAMPLE\"\npattern: EXAMPLE"}};
  if (which == Matcher::RabinKarp)
    all = {{"RabinKarp.c's own strings", "text: \"GEEKS FOR GEEKS\"\npattern: GEEK"},
           {"BAG hashes like CAT: a false alarm", "text: \"BAG OF CATS\"\npattern: CAT"}};
  const std::vector<Example> more = {
      {"overlapping finds", "text: AAAAAA\npattern: AA"},
      {"not there", "text: ABCABCABC\npattern: CBA"},
      {"there, but in other case", "text: \"hello world\"\npattern: World"},
      {"an empty pattern", "text: ABC\npattern: \"\""},
      {"a pattern longer than the text", "text: AB\npattern: ABC"},
      {"spaces without quotes (refused)", "text: GEEKS FOR GEEKS\npattern: GEEK"},
      {"a letter like é (refused)", "text: café\npattern: é"},
      {"43 letters of text (refused)", "text: ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQ\npattern: A"}};
  all.insert(all.end(), more.begin(), more.end());
  if (which == Matcher::Kmp)
    all.push_back({"an 11-letter pattern (refused)", "text: ABABABABABABAB\npattern: ABABABABABA"});
  if (which == Matcher::BoyerMoore)
    all.push_back({"a 17-letter pattern (refused)", "text: ABABABABABABABABABAB\npattern: ABABABABABABABABA"});
  return all;
}

}  // namespace

void AddMatching(Customs& all) {
  const char* help = "text: up to 42 letters, quoted to keep spaces; pattern: what to find";
  all["Algorithms/Strings/KMP"] = {"text and pattern: 43 letters together, the pattern up to 10; quote to keep spaces",
                                   MatchText, RunMatch<Matcher::Kmp>, Examples(Matcher::Kmp)};
  all["Algorithms/Strings/BoyerMoore"] = {"text: up to 42 letters, quoted to keep spaces; pattern: up to 16", MatchText,
                                          RunMatch<Matcher::BoyerMoore>, Examples(Matcher::BoyerMoore)};
  all["Algorithms/Strings/RabinKarp"] = {help, MatchText, RunMatch<Matcher::RabinKarp>, Examples(Matcher::RabinKarp)};
}

}  // namespace algoviz
