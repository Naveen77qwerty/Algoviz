#include "recorders/strings/strings.hpp"

#include <algorithm>
#include <utility>

#include "recorders/film.hpp"

namespace algoviz {
namespace {

std::string Ch(char c) { return c == ' ' ? "␣" : std::string(1, c); }  // a space, seen
std::string Num(int v) { return std::to_string(v); }

// Where it was found, for the last caption: "found at 2 and 9."
std::string FoundAt(const std::vector<int>& found) {
  if (found.empty()) return "Done: the pattern is not in the text.";
  std::string out = "Done: found at ";
  for (std::size_t k = 0; k < found.size(); ++k) {
    out += k == 0 ? "" : k + 1 == found.size() ? " and " : ", ";
    out += Num(found[k]);
  }
  if (out.size() + 1 > 49)  // too many for the line
    return "Done: found " + Num(static_cast<int>(found.size())) + " times, from " + Num(found.front()) + " to " +
           Num(found.back()) + ".";
  return out + ".";
}


// The text, with the pattern under it from `shift` on, and rows that move with the pattern under
// that. The column names are the last digit of the index, to count along.
struct Strip {
  const Strings& s;
  std::vector<Tone> text;     // a tone per letter of the text
  std::vector<Tone> pattern;  // and of the pattern
  int shift = 0;
  std::vector<std::pair<std::string, std::vector<Cell>>> under;

  explicit Strip(const Strings& strings)
      : s(strings), text(strings.text.size(), Tone::Plain), pattern(strings.pattern.size(), Tone::Plain) {}

  GridPanel Panel(bool with_text = true) const {
    GridPanel grid;
    grid.gap = 0;  // the letters run together, so the text reads as words
    const int width = with_text ? static_cast<int>(s.text.size()) : static_cast<int>(s.pattern.size());
    for (int i = 0; i < width; ++i) grid.columns.push_back(Num(i % 10));
    if (with_text) {
      grid.rows.push_back("text");
      grid.cells.emplace_back();
      for (std::size_t i = 0; i < s.text.size(); ++i) grid.cells.back().push_back({Ch(s.text[i]), text[i]});
    }
    grid.rows.push_back("pattern");
    grid.cells.emplace_back(static_cast<std::size_t>(shift), Cell{});
    for (std::size_t j = 0; j < s.pattern.size(); ++j) grid.cells.back().push_back({Ch(s.pattern[j]), pattern[j]});
    for (const auto& [name, cells] : under) {
      grid.rows.push_back(name);
      grid.cells.emplace_back(static_cast<std::size_t>(shift), Cell{});
      grid.cells.back().insert(grid.cells.back().end(), cells.begin(), cells.end());
    }
    return grid;
  }
};

// Letters of earlier finds stay green; letters the pattern has passed are dimmed.
std::vector<Tone> TextTones(const Strings& s, const std::vector<int>& found, int shift) {
  std::vector<Tone> tones(s.text.size(), Tone::Plain);
  for (int i = 0; i < shift && i < static_cast<int>(tones.size()); ++i) tones[i] = Tone::Dim;
  for (int at : found)
    for (std::size_t k = 0; k < s.pattern.size(); ++k) tones[at + k] = Tone::Done;
  return tones;
}

// All three return 0 before they look when the pattern is empty or longer than the text: one
// picture says so.
bool Early(const Strings& s, Film& film, std::vector<int>* found_out) {
  const std::size_t n = s.text.size(), m = s.pattern.size();
  if (m != 0 && m <= n) return false;
  Strip strip(s);
  film.Shot({strip.Panel()}, m == 0 ? "Done: m == 0, so it returns 0 before looking."
                                    : "Done: m > n, so it returns 0 before looking.");
  if (found_out) found_out->clear();
  return true;
}

}  // namespace

Strings MakeStrings(const std::vector<int>& input) {
  auto rng = Seeded(input);
  const auto letter = [&] { return rng() % 8 == 0 ? 'C' : static_cast<char>('A' + rng() % 2); };
  // a pattern that often ends the way it starts, so it has a border for KMP to use
  Strings s;
  const int m = 3 + static_cast<int>(rng() % 3);
  for (int k = 0; k < m; ++k) s.pattern += letter();
  if (rng() % 3 != 0) s.pattern.back() = s.pattern.front();
  // a text made of pieces of the pattern and odd letters, so there are near misses to recover from
  const auto n = static_cast<std::size_t>(Sized(input, 10, 20));
  while (s.text.size() < n) {
    if (rng() % 2) s.text += s.pattern.substr(0, 1 + rng() % static_cast<unsigned>(m));
    else s.text += letter();
  }
  s.text.resize(n);
  if (s.text.find(s.pattern) == std::string::npos) {
    s.text.replace(rng() % (n - static_cast<std::size_t>(m) + 1), static_cast<std::size_t>(m), s.pattern);
  }
  return s;
}

// ---- KMP ----

Trace FilmKmp(const Strings& s, std::vector<int>* found_out) {
  Film film;
  if (Early(s, film, found_out)) return film.Take();
  const int n = static_cast<int>(s.text.size()), m = static_cast<int>(s.pattern.size());
  std::vector<int> lps(static_cast<std::size_t>(m), -1), found;
  const auto lps_row = [&](int lit, Tone tone) {
    std::vector<Cell> cells;
    for (int k = 0; k < m; ++k)
      cells.push_back({lps[k] < 0 ? "" : Num(lps[k]), k == lit ? tone : Tone::Plain});
    return std::pair{std::string("lps"), cells};
  };

  // lps[i]: how long the longest prefix of pattern[0..i] is that is also a suffix of it
  Strip strip(s);
  strip.under = {lps_row(-1, Tone::Plain)};
  film.Shot({strip.Panel(false)}, "First, lps: the longest border of each prefix.");
  lps[0] = 0;
  strip.under = {lps_row(0, Tone::Change)};
  film.Shot({strip.Panel(false)}, "lps[0] = 0: one letter has no border.");
  for (int i = 1, len = 0; i < m;) {
    ++film.Count("compares");
    strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
    const bool same = s.pattern[i] == s.pattern[len];
    strip.pattern[i] = strip.pattern[len] = same ? Tone::Look : Tone::Change;
    const std::string what = "pattern[" + Num(i) + "] " + Ch(s.pattern[i]) + (same ? " = " : " ≠ ") +
                             "pattern[" + Num(len) + "] " + Ch(s.pattern[len]);
    if (same) {
      lps[i] = ++len;
      strip.under = {lps_row(i, Tone::Change)};
      film.Shot({strip.Panel(false)}, what + ": lps[" + Num(i) + "] = " + Num(len) + ".");
      ++i;
    } else if (len > 0) {
      strip.under = {lps_row(len - 1, Tone::Look)};
      film.Shot({strip.Panel(false)}, what + ": len = lps[" + Num(len - 1) + "] = " + Num(lps[len - 1]) + ".");
      len = lps[len - 1];
    } else {
      lps[i] = 0;
      strip.under = {lps_row(i, Tone::Change)};
      film.Shot({strip.Panel(false)}, what + ": lps[" + Num(i) + "] = 0.");
      ++i;
    }
  }

  // the search: on a mismatch the pattern slides so that its border lines up with the text
  for (int i = 0, j = 0; i < n;) {
    ++film.Count("compares");
    strip.shift = i - j;
    strip.under = {lps_row(-1, Tone::Plain)};
    strip.text = TextTones(s, found, i - j);
    strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
    for (int k = 0; k < j; ++k) strip.pattern[k] = strip.text[i - j + k] = Tone::Done;
    const bool same = s.text[i] == s.pattern[j];
    strip.text[i] = strip.pattern[j] = same ? Tone::Look : Tone::Change;
    const std::string what = "text[" + Num(i) + "] " + Ch(s.text[i]) + (same ? " = " : " ≠ ") + "pattern[" +
                             Num(j) + "] " + Ch(s.pattern[j]);
    if (same) {
      ++i;
      ++j;
      if (j == m) {
        found.push_back(i - j);
        film.Shot({strip.Panel()}, "Found at " + Num(i - j) + ". Go on from j = lps[" + Num(j - 1) + "] = " +
                                       Num(lps[j - 1]) + ".");
        j = lps[j - 1];
      } else {
        film.Shot({strip.Panel()}, what + ": match.");
      }
    } else if (j > 0) {
      strip.under = {lps_row(j - 1, Tone::Look)};
      film.Shot({strip.Panel()}, what + ": j = lps[" + Num(j - 1) + "] = " + Num(lps[j - 1]) + ".");
      j = lps[j - 1];
    } else {
      film.Shot({strip.Panel()}, what + ": next letter.");
      ++i;
    }
  }
  strip.text = TextTones(s, found, 0);
  strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
  strip.shift = found.empty() ? 0 : found.back();
  strip.under = {lps_row(-1, Tone::Plain)};
  film.Shot({strip.Panel()}, FoundAt(found));
  if (found_out) *found_out = found;
  return film.Take();
}

// ---- Boyer-Moore ----

Trace FilmBoyerMoore(const Strings& s, std::vector<int>* found_out) {
  Film film;
  if (Early(s, film, found_out)) return film.Take();
  const int n = static_cast<int>(s.text.size()), m = static_cast<int>(s.pattern.size());
  // the two tables, as buildBadChar and buildGoodSuffix make them
  std::vector<int> last(256, -1);
  for (int i = 0; i < m; ++i) last[static_cast<unsigned char>(s.pattern[i])] = i;
  std::vector<int> shift(static_cast<std::size_t>(m + 1), 0), border(static_cast<std::size_t>(m + 1), 0);
  {
    int i = m, j = m + 1;
    border[i] = j;
    while (i > 0) {
      while (j <= m && s.pattern[i - 1] != s.pattern[j - 1]) {
        if (shift[j] == 0) shift[j] = j - i;
        j = border[j];
      }
      --i;
      --j;
      border[i] = j;
    }
    j = border[0];
    for (i = 0; i <= m; ++i) {
      if (shift[i] == 0) shift[i] = j;
      if (i == j) j = border[j];
    }
  }
  // the bad character table's columns: the pattern's letters, then … for every other letter
  std::string letters;
  for (char c : s.pattern)
    if (letters.find(c) == std::string::npos) letters += c;
  std::sort(letters.begin(), letters.end());
  const bool others = s.text.find_first_not_of(letters) != std::string::npos;
  const auto tables = [&](char lit_letter, int lit_shift) {
    GridPanel bad{others ? "bad char: last place in pattern, … if none" : "bad char: last place in pattern", {}, {},
                  {{}}};
    for (char c : letters) {
      bad.columns.push_back(Ch(c));
      bad.cells[0].push_back({Num(last[static_cast<unsigned char>(c)]), c == lit_letter ? Tone::Look : Tone::Plain});
    }
    if (others) {
      bad.columns.push_back("…");
      bad.cells[0].push_back({"-1", lit_letter && letters.find(lit_letter) == std::string::npos ? Tone::Look
                                                                                                 : Tone::Plain});
    }
    GridPanel good{"good suffix: shift[j]", {}, {}, {{}}};
    for (int k = 0; k <= m; ++k) {
      good.columns.push_back(Num(k));
      good.cells[0].push_back({Num(shift[k]), k == lit_shift ? Tone::Look : Tone::Plain});
    }
    return std::pair{bad, good};
  };

  std::vector<int> found;
  Strip strip(s);
  {
    auto [bad, good] = tables(0, -1);
    film.Shot({strip.Panel(), bad, good}, "Compare from the right end of the pattern.");
  }
  for (int at = 0; at <= n - m;) {
    strip.shift = at;
    int j = m - 1;
    const auto paint = [&](int upto) {  // matched letters from j + 1 on are green
      strip.text = TextTones(s, found, at);
      strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
      for (int k = upto + 1; k < m; ++k) strip.pattern[k] = strip.text[at + k] = Tone::Done;
    };
    while (j >= 0) {
      ++film.Count("compares");
      paint(j);
      const bool same = s.pattern[j] == s.text[at + j];
      strip.text[at + j] = strip.pattern[j] = same ? Tone::Look : Tone::Change;
      if (!same) break;
      auto [bad, good] = tables(0, -1);
      film.Shot({strip.Panel(), bad, good},
                "text[" + Num(at + j) + "] " + Ch(s.text[at + j]) + " = pattern[" + Num(j) + "]: go left.");
      --j;
    }
    if (j < 0) {
      found.push_back(at);
      paint(-1);
      auto [bad, good] = tables(0, 0);
      film.Shot({strip.Panel(), bad, good}, "Found at " + Num(at) + ". Slide shift[0] = " + Num(shift[0]) + ".");
      at += shift[0];
    } else {
      const char c = s.text[at + j];
      const int bad_char = j - last[static_cast<unsigned char>(c)], good_suffix = shift[j + 1];
      auto [bad, good] = tables(c, j + 1);
      film.Shot({strip.Panel(), bad, good}, Ch(c) + " ≠ " + Ch(s.pattern[j]) + ": bad char " + Num(bad_char) +
                                                ", good suffix " + Num(good_suffix) + ", slide " +
                                                Num(std::max(bad_char, good_suffix)) + ".");
      at += std::max(bad_char, good_suffix);
    }
  }
  strip.text = TextTones(s, found, 0);
  strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
  strip.shift = found.empty() ? 0 : found.back();
  auto [bad, good] = tables(0, -1);
  film.Shot({strip.Panel(), bad, good}, FoundAt(found));
  if (found_out) *found_out = found;
  return film.Take();
}

// ---- Rabin-Karp ----

Trace FilmRabinKarp(const Strings& s, std::vector<int>* found_out) {
  constexpr int kBase = 256, kPrime = 101;  // as RabinKarp.c defines them
  Film film;
  if (Early(s, film, found_out)) return film.Take();
  const int n = static_cast<int>(s.text.size()), m = static_cast<int>(s.pattern.size());
  int high = 1;
  for (int i = 0; i < m - 1; ++i) high = (high * kBase) % kPrime;
  int pattern_hash = 0, window_hash = 0;
  for (int i = 0; i < m; ++i) {
    pattern_hash = (kBase * pattern_hash + static_cast<unsigned char>(s.pattern[i])) % kPrime;
    window_hash = (kBase * window_hash + static_cast<unsigned char>(s.text[i])) % kPrime;
  }
  const auto hashes = [&](Tone tone) {
    return GridPanel{
        "hash mod 101", {"pattern", "window"}, {}, {{{Num(pattern_hash), tone}, {Num(window_hash), tone}}}};
  };

  std::vector<int> found;
  Strip strip(s);
  for (int i = 0; i <= n - m; ++i) {
    ++film.Count("hash checks");
    strip.shift = i;
    strip.text = TextTones(s, found, i);
    strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
    for (int k = 0; k < m; ++k)
      if (strip.text[i + k] != Tone::Done) strip.text[i + k] = Tone::Look;
    const bool equal = pattern_hash == window_hash;
    const std::string compared = Num(window_hash) + (equal ? " = " : " ≠ ") + Num(pattern_hash);
    const std::string how = i == 0 ? "First window: hash " : "Drop " + Ch(s.text[i - 1]) + ", add " +
                                                                 Ch(s.text[i + m - 1]) + ": hash ";
    film.Shot({strip.Panel(), hashes(equal ? Tone::Look : Tone::Plain)},
              how + compared + (equal ? ", check letters." : ", slide on."));
    if (equal) {  // a hash match is only a hint: strncmp checks the letters
      int k = 0;
      for (; k < m; ++k) {
        ++film.Count("letter checks");
        const bool same = s.text[i + k] == s.pattern[k];
        strip.text[i + k] = strip.pattern[k] = same ? Tone::Done : Tone::Change;
        if (!same) break;
      }
      if (k == m) {
        found.push_back(i);
        film.Shot({strip.Panel(), hashes(Tone::Done)}, "All " + Num(m) + " letters match: found at " + Num(i) + ".");
      } else {
        film.Shot({strip.Panel(), hashes(Tone::Change)}, "Letter " + Num(k) + " differs: a false alarm.");
      }
    }
    if (i < n - m) {  // roll the hash one letter on
      window_hash = (kBase * (window_hash - static_cast<unsigned char>(s.text[i]) * high) +
                     static_cast<unsigned char>(s.text[i + m])) % kPrime;
      if (window_hash < 0) window_hash += kPrime;
    }
  }
  strip.text = TextTones(s, found, 0);
  strip.pattern.assign(static_cast<std::size_t>(m), Tone::Plain);
  strip.shift = found.empty() ? 0 : found.back();
  film.Shot({strip.Panel(), hashes(Tone::Plain)}, FoundAt(found));
  if (found_out) *found_out = found;
  return film.Take();
}

Trace RecordKmp(std::vector<int> input) { return FilmKmp(MakeStrings(input)); }
Trace RecordBoyerMoore(std::vector<int> input) { return FilmBoyerMoore(MakeStrings(input)); }
Trace RecordRabinKarp(std::vector<int> input) { return FilmRabinKarp(MakeStrings(input)); }

}  // namespace algoviz
