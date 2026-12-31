#include "custom/form.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <sstream>

namespace algoviz {
namespace {

constexpr std::size_t kLongest = 4000;  // characters; far more than any program here can show

std::string Trim(const std::string& s) {
  const auto first = s.find_first_not_of(" \t\r");
  if (first == std::string::npos) return "";
  return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

// "values" from "values: 5 3", if the line starts with a word and a colon.
std::optional<std::string> KeyOf(const std::string& line, std::size_t* after) {
  std::size_t i = line.find_first_not_of(" \t");
  if (i == std::string::npos || !(std::isalpha(static_cast<unsigned char>(line[i])) || line[i] == '_'))
    return std::nullopt;
  const std::size_t start = i;
  while (i < line.size() && (std::isalnum(static_cast<unsigned char>(line[i])) || line[i] == '_')) ++i;
  const std::size_t end = i;
  while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
  if (i >= line.size() || line[i] != ':') return std::nullopt;
  *after = i + 1;
  return Lower(line.substr(start, end - start));
}

}  // namespace

std::string Shown(const std::string& token) {
  return token.size() <= 12 ? token : token.substr(0, 10) + "..";
}

Form::Form(const std::string& text, std::vector<Key> keys) : keys_(std::move(keys)) {
  if (text.size() > kLongest) {
    Refuse(0, "That is " + std::to_string(text.size()) + " characters; nothing here can show more than " +
                  std::to_string(kLongest) + ".");
    unread_ = true;
    return;
  }
  std::istringstream in(text);
  std::string raw;
  int number = 0;
  Field* current = nullptr;
  bool skipping = false;  // the lines after a key that was refused, or a line with no key, say nothing more
  while (std::getline(in, raw)) {
    ++number;
    const auto hash = raw.find('#');
    std::string line = hash == std::string::npos ? raw : raw.substr(0, hash);
    for (char& c : line)
      if (c == '\t') c = ' ';
    std::size_t after = 0;
    if (const auto key = KeyOf(line, &after)) {
      const auto known = std::find_if(keys_.begin(), keys_.end(), [&](const Key& k) { return *key == k.name; });
      if (known == keys_.end()) {
        std::string names;
        for (const Key& k : keys_) names += (names.empty() ? "" : ", ") + std::string(k.name);
        Refuse(number, "`" + Shown(*key) + "` is not something this program reads. It reads: " + names + ".");
        current = nullptr;
        skipping = true;
        continue;
      }
      if (const Field* before = Find(key->c_str())) {
        Refuse(number, "`" + *key + "` was already given on line " + std::to_string(before->line) +
                           ". Keep one of them.");
        current = nullptr;
        skipping = true;
        continue;
      }
      fields_.push_back({*key, number, {}, {}});
      current = &fields_.back();
      skipping = false;
      line = line.substr(after);
    } else if (Trim(line).empty()) {
      continue;
    } else if (!current) {
      if (!skipping) {
        const std::string hint = keys_.empty() ? "values" : std::string(keys_.front().name);
        Refuse(number, "`" + Shown(Trim(line)) + "` has no name in front. Start the line with one, like `" +
                           hint + ": " + Shown(Trim(line)) + "`.");
      }
      skipping = true;
      continue;
    }
    const std::string kept = Trim(line);
    if (kept.empty()) continue;
    current->lines.push_back({number, kept});
    std::string word;
    for (char c : kept + " ") {
      if (c == ' ' || c == ',') {
        if (!word.empty()) current->tokens.push_back({word, number});
        word.clear();
      } else {
        word += c;
      }
    }
  }
}

const Form::Field* Form::Find(const char* key) const {
  for (const Field& f : fields_)
    if (f.key == key) return &f;
  return nullptr;
}

const Form::Field* Form::Need(const char* key) {
  if (const Field* f = Find(key)) return f;
  if (unread_) return nullptr;  // it was never read, so it is not known to be missing
  const auto known = std::find_if(keys_.begin(), keys_.end(), [&](const Key& k) { return std::string(k.name) == key; });
  Refuse(0, "Add a line `" + std::string(key) + ": ...` with " +
                (known == keys_.end() ? std::string("its values") : std::string(known->holds)) + ".");
  return nullptr;
}

std::optional<int> Form::Number(const Token& token, int lo, int hi, const std::string& why) {
  const std::string& t = token.text;
  const auto refuse_number = [&](std::string message) {
    const Field* field = nullptr;
    for (const Field& f : fields_) {
      if (f.line == token.line || std::any_of(f.lines.begin(), f.lines.end(),
                                             [&](const auto& line) { return line.first == token.line; })) {
        field = &f;
        break;
      }
    }
    if (field) {
      const auto bad = std::make_pair(field->key, t);
      if (std::find(refused_numbers_.begin(), refused_numbers_.end(), bad) != refused_numbers_.end()) return;
      refused_numbers_.push_back(bad);
    }
    Refuse(token.line, std::move(message));
  };
  std::size_t i = (t[0] == '-' || t[0] == '+') ? 1 : 0;
  const bool digits = i < t.size() && std::all_of(t.begin() + static_cast<long>(i), t.end(),
                                                  [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
  if (!digits) {
    const bool decimal = t.find('.') != std::string::npos && std::any_of(t.begin(), t.end(), [](char c) {
                           return std::isdigit(static_cast<unsigned char>(c));
                         });
    refuse_number(decimal ? "`" + Shown(t) + "` is not a whole number. Only whole numbers are used here."
                               : "`" + Shown(t) + "` is not a number.");
    return std::nullopt;
  }
  long long value = 0;
  for (; i < t.size(); ++i) {
    value = value * 10 + (t[i] - '0');
    if (value > INT_MAX) break;
  }
  if (t[0] == '-') value = -value;
  if (value < lo || value > hi) {
    refuse_number(Shown(t) + " is not between " + std::to_string(lo) + " and " + std::to_string(hi) + ": " +
                           why + ".");
    return std::nullopt;
  }
  return static_cast<int>(value);
}

std::optional<int> Form::Int(const char* key, int lo, int hi, const std::string& why) {
  const Field* f = Need(key);
  if (!f) return std::nullopt;
  if (f->tokens.size() != 1) {
    Refuse(f->line, "`" + std::string(key) + "` takes one number, not " + std::to_string(f->tokens.size()) + ".");
    return std::nullopt;
  }
  return Number(f->tokens[0], lo, hi, why);
}

std::optional<std::vector<int>> Form::Ints(const char* key, int lo, int hi, const std::string& why, int fewest,
                                           int most, const std::string& why_count) {
  const Field* f = Need(key);
  if (!f) return std::nullopt;
  const int count = static_cast<int>(f->tokens.size());
  if (count == 0 && fewest > 0) {  // why_count explains the most, which says nothing about none
    Refuse(f->line, "`" + std::string(key) + "` is empty: give at least " + std::to_string(fewest) +
                        (fewest == 1 ? " value." : " values."));
    return std::nullopt;
  }
  if (count < fewest || count > most) {
    const std::string limit = count < fewest ? "at least " + std::to_string(fewest) + " needed"
                                             : "at most " + std::to_string(most) + " allowed";
    Refuse(f->line, std::to_string(count) + (count == 1 ? " value" : " values") + " given, " + limit + ": " +
                        why_count + ".");
    return std::nullopt;
  }
  std::vector<int> out;
  bool all = true;
  for (const Token& t : f->tokens) {
    const auto v = Number(t, lo, hi, why);
    if (v) out.push_back(*v);
    all = all && v.has_value();
  }
  if (!all) return std::nullopt;
  return out;
}

std::optional<std::vector<std::string>> Form::Texts(const char* key, const char* counts_bytes) {
  const Field* f = Need(key);
  if (!f) return std::nullopt;
  std::vector<std::string> out;
  for (const auto& [line, typed] : f->lines) {
    for (std::size_t k = 0; k < typed.size();) {
      const char c = typed[k];
      if (c == ' ' || c == ',') {
        ++k;
      } else if (c == '"') {
        const auto end = typed.find('"', k + 1);
        if (end == std::string::npos) {
          Refuse(line, "A quote is not closed. (A # starts a comment, so it cannot be inside one.)");
          return std::nullopt;
        }
        out.push_back(typed.substr(k + 1, end - k - 1));
        k = end + 1;
      } else {
        const auto end = typed.find_first_of(" ,\"", k);
        out.push_back(typed.substr(k, end == std::string::npos ? std::string::npos : end - k));
        k = end == std::string::npos ? typed.size() : end;
      }
    }
    if (!counts_bytes) continue;
    for (const auto& text : out) {
      if (std::all_of(text.begin(), text.end(), [](char c) { return c >= ' ' && c <= '~'; })) continue;
      Refuse(line, "`" + Shown(text) + "` is not plain ASCII. " + counts_bytes + " counts bytes, and a letter like é "
                   "is two of them, so its lengths and indices would not match the letters you see.");
      return std::nullopt;
    }
  }
  return out;
}

std::optional<std::string> Form::One(const char* key, const char* counts_bytes) {
  const auto texts = Texts(key, counts_bytes);
  if (!texts) return std::nullopt;
  if (texts->size() <= 1) return texts->empty() ? "" : texts->front();
  std::string joined;
  for (const auto& t : *texts) joined += (joined.empty() ? "" : " ") + t;
  Refuse(Find(key)->line, "`" + std::string(key) + "` holds " + std::to_string(texts->size()) +
                              " pieces: put it in quotes to keep its spaces, as \"" +
                              (joined.size() <= 30 ? joined : joined.substr(0, 28) + "..") + "\".");
  return std::nullopt;
}

std::optional<std::vector<std::vector<int>>> Form::Rows(const char* key, int lo, int hi, const std::string& why,
                                                         int most_rows, int most_cols, const std::string& why_size) {
  const Field* f = Need(key);
  if (!f) return std::nullopt;
  std::vector<std::vector<int>> rows;
  std::vector<int> lines;
  for (const Token& t : f->tokens) {
    if (lines.empty() || lines.back() != t.line) {
      rows.emplace_back();
      lines.push_back(t.line);
    }
    const auto v = Number(t, lo, hi, why);
    rows.back().push_back(v.value_or(lo));
  }
  if (rows.empty()) {
    Refuse(f->line, "`" + std::string(key) + "` has no rows. Put one row of numbers on each line under it.");
    return std::nullopt;
  }
  const int count = static_cast<int>(rows.size()), width = static_cast<int>(rows[0].size());
  if (count > most_rows || width > most_cols) {
    Refuse(f->line, std::to_string(count) + (count == 1 ? " row of " : " rows of ") + std::to_string(width) +
                        " is too big: at most " +
                        std::to_string(most_rows) + " rows of " + std::to_string(most_cols) + ", " + why_size + ".");
    return std::nullopt;
  }
  for (std::size_t r = 1; r < rows.size(); ++r) {
    if (static_cast<int>(rows[r].size()) != width) {
      Refuse(lines[r], "This row has " + std::to_string(rows[r].size()) + " numbers but the first has " +
                           std::to_string(width) + ". Every row must be as long as the first.");
    }
  }
  if (!Ok()) return std::nullopt;
  return rows;
}

void Form::Refuse(int line, std::string text) { refused_.push_back({line, std::move(text)}); }
void Form::Note(int line, std::string text) { notes_.push_back({line, std::move(text)}); }

Outcome Form::Run(Trace trace, const std::string& why_long) const {
  if (!Ok()) return Refused();
  if (trace.steps.size() > static_cast<std::size_t>(kMostSteps)) {
    std::string text = "That makes " + std::to_string(trace.steps.size()) + " steps; a run keeps at most " +
                       std::to_string(kMostSteps) + ".";
    return {std::nullopt, {{0, text + (why_long.empty() ? "" : " " + why_long)}}, {}};
  }
  return {std::move(trace), {}, notes_};
}

Outcome Form::TooLong(const std::string& why_long) const {
  return {std::nullopt, {{0, "That makes more than " + std::to_string(kMostSteps) + " steps; a run keeps at most " +
                                 std::to_string(kMostSteps) + ". " + why_long}}, {}};
}

Outcome Form::Refused() const { return {std::nullopt, refused_, {}}; }

std::string Join(const std::vector<int>& values) {
  std::string out;
  for (int v : values) out += (out.empty() ? "" : " ") + std::to_string(v);
  return out;
}

}  // namespace algoviz
