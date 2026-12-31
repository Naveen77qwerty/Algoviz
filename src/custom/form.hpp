#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "custom/custom.hpp"

namespace algoviz {

inline constexpr int kMostSteps = 4000;  // a run keeps every step, and a picture for each one

// The text you type, read as fields: `key: values` on a line, and a key's values may carry on over
// the lines after it, up to the next key. Values are split by spaces or commas, and `#` starts a
// comment. Whatever cannot be read is refused with the line it is on and the reason.
class Form {
 public:
  struct Token {
    std::string text;
    int line;
  };
  struct Field {
    std::string key;
    int line = 0;                // where the key is
    std::vector<Token> tokens;   // every value, over all its lines
    std::vector<std::pair<int, std::string>> lines;  // the same lines as typed, without the key
  };
  struct Key {
    const char* name;
    const char* holds;  // what it holds, said when it is missing: "the numbers to sort"
    bool needed = true;
  };

  Form(const std::string& text, std::vector<Key> keys);

  const Field* Find(const char* key) const;  // null if it is not there
  const Field* Need(const char* key);        // refuses when it is not there

  // A whole number from lo to hi. `why` says where the limits come from.
  std::optional<int> Number(const Token& token, int lo, int hi, const std::string& why);
  // A field holding exactly one number.
  std::optional<int> Int(const char* key, int lo, int hi, const std::string& why);
  // A field holding `fewest` to `most` numbers, each from lo to hi.
  std::optional<std::vector<int>> Ints(const char* key, int lo, int hi, const std::string& why, int fewest,
                                       int most, const std::string& why_count);

  // A field's values read as text: "quoted, with spaces" or bare words, split by spaces or commas
  // outside quotes; "" is the empty text. `counts_bytes` names a C file that counts bytes, so only
  // plain ASCII is taken from it, and says why.
  std::optional<std::vector<std::string>> Texts(const char* key, const char* counts_bytes = nullptr);
  // A field holding one text, as Texts reads it; refused, saying to quote it, if it was typed as several.
  std::optional<std::string> One(const char* key, const char* counts_bytes = nullptr);

  // A field holding a table: one row per line, every row as long as the first, at most
  // most_rows by most_cols. Values may also start on the key's own line.
  std::optional<std::vector<std::vector<int>>> Rows(const char* key, int lo, int hi, const std::string& why,
                                                    int most_rows, int most_cols, const std::string& why_size);

  void Refuse(int line, std::string text);
  void Note(int line, std::string text);
  bool Ok() const { return refused_.empty(); }
  // The trace and any notes if nothing was refused, else the reasons. A trace too long to keep is
  // refused too, and `why_long` says what made it long.
  Outcome Run(Trace trace, const std::string& why_long = "") const;
  // Refused as longer than kMostSteps, for a search found to run past it before it was filmed.
  Outcome TooLong(const std::string& why_long) const;
  Outcome Refused() const;

 private:
  std::vector<Key> keys_;
  std::vector<Field> fields_;
  std::vector<Lesson> refused_, notes_;
  std::vector<std::pair<std::string, std::string>> refused_numbers_;
  bool unread_ = false;  // too long to read at all
};

// "5 3 8"
std::string Join(const std::vector<int>& values);

// A token as a lesson quotes it: cut short if it is long, so the lesson stays short.
std::string Shown(const std::string& token);

}  // namespace algoviz
