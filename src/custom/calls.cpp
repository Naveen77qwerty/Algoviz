#include "custom/calls.hpp"

#include <algorithm>
#include <cctype>
#include <deque>

namespace algoviz {
namespace {

std::string Lower(std::string s) {
  for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool LooksLikeANumber(const std::string& t) {
  const std::size_t digit = t[0] == '-' || t[0] == '+' ? 1 : 0;
  return digit < t.size() && std::isdigit(static_cast<unsigned char>(t[digit]));
}

const Signature* Find(const Calls& calls, const std::string& token) {
  for (const Signature& s : calls.signatures)
    if (Lower(s.name) == Lower(token)) return &s;
  return nullptr;
}

std::string Written(const Signature& s) {  // "insertAt p v"
  std::string out = s.name;
  for (const Param& p : s.params) out += std::string(" ") + p.name;
  return out;
}

// A call written out in full, to show how: the first one taking `value` if there is one, or its
// example value if `value` is empty.
std::string Like(const Calls& calls, const std::string& value) {
  for (const Signature& s : calls.signatures)
    if (s.params.size() == 1)
      return std::string(s.name) + " " + (value.empty() ? std::to_string(s.params[0].example) : value);
  const Signature& s = calls.signatures.front();
  std::string out = s.name;
  for (const Param& p : s.params) out += " " + std::to_string(p.example);
  return out;
}

std::string Takes(const Signature& s) {
  if (s.params.empty()) return "takes no value";
  return s.params.size() == 1 ? "takes 1 value" : "takes " + std::to_string(s.params.size()) + " values";
}

}  // namespace

std::string Listed(const Calls& calls) {
  std::string out;
  for (const Signature& s : calls.signatures) out += (out.empty() ? "" : ", ") + Written(s);
  return out;
}

std::string Script(const char* key, const std::vector<std::string>& calls) {
  std::string out = std::string(key) + ":";
  for (std::size_t k = 0; k < calls.size(); ++k) out += (k == 0 ? " " : k % 6 == 0 ? ",\n  " : ", ") + calls[k];
  return out;
}

const char* Kept(std::string text) {
  static std::deque<std::string> kept;  // a deque never moves what it holds
  return kept.emplace_back(std::move(text)).c_str();
}

std::optional<std::vector<Called>> ReadCalls(Form& f, const char* key, const Calls& calls) {
  const Form::Field* field = f.Need(key);
  if (!field) return std::nullopt;
  const auto& tokens = field->tokens;
  if (tokens.empty()) {
    f.Refuse(field->line, "`" + std::string(key) + ":` is empty. Say what to do, like `" + key + ": " +
                              Like(calls, "") + "`.");
    return std::nullopt;
  }
  const auto known = [&](const std::string& t) { return Find(calls, t) || calls.elsewhere.count(Lower(t)); };
  std::vector<Called> out;
  const Signature* before = nullptr;
  for (std::size_t k = 0; k < tokens.size(); ++k) {
    const Form::Token& t = tokens[k];
    const Signature* s = Find(calls, t.text);
    if (!s && LooksLikeANumber(t.text)) {
      const std::string shown = Shown(t.text);
      f.Refuse(t.line, (before ? std::string(before->name) + " " + Takes(*before) + ", so `" + shown + "` is left over."
                               : "`" + shown + "` has no call in front of it.") +
                           " Each call starts with its name, like `" + Like(calls, shown) + "`.");
      return std::nullopt;
    }
    if (!s) {
      const auto other = calls.elsewhere.find(Lower(t.text));
      f.Refuse(t.line, "`" + Shown(t.text) + "` " +
                           (other != calls.elsewhere.end() ? other->second + "." : std::string("is not a call here.")) +
                           " " + calls.file + " has: " + Listed(calls) + ".");
      return std::nullopt;
    }
    Called called{static_cast<std::size_t>(s - calls.signatures.data()), {}, t.line};
    for (const Param& p : s->params) {
      if (k + 1 == tokens.size() || known(tokens[k + 1].text)) {
        f.Refuse(t.line,
                 "`" + std::string(s->name) + "` needs " +
                     (s->params.size() == 1 ? std::string("a value") : std::to_string(s->params.size()) + " values") +
                     " after it, like `" + Like({calls.file, {*s}}, "") + "`.");
        return std::nullopt;
      }
      const auto value = f.Number(tokens[++k], p.lo, p.hi, p.why);
      if (!value) return std::nullopt;
      called.args.push_back(*value);
    }
    out.push_back(std::move(called));
    before = s;
  }
  return out;
}

}  // namespace algoviz
