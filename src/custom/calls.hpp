#pragma once
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "custom/form.hpp"

namespace algoviz {

// A script of calls named as in a C file, `ops: push 5, pop, insertAt 2 7`: each call is its name,
// then the numbers it takes.
struct Param {
  const char* name;  // "v", "p": how the help and the lessons write it
  int lo, hi;
  const char* why;  // where the limits come from
  int example = 5;  // what a lesson shows it with
};
struct Signature {
  const char* name;  // as in the C file; typed in any case
  std::vector<Param> params = {};
};
struct Calls {
  const char* file;  // "Stack.c"
  std::vector<Signature> signatures;
  // Names this file has not got, and whose they are: {"push", "is what a stack does"}. Lower case.
  std::map<std::string, std::string> elsewhere = {};
};
struct Called {
  std::size_t which;  // into Calls::signatures
  std::vector<int> args;
  int line;
};

// The calls in field `key`, or nothing, with the reason refused, if they cannot be read.
std::optional<std::vector<Called>> ReadCalls(Form& f, const char* key, const Calls& calls);

// "push v, pop"
std::string Listed(const Calls& calls);

// The calls as text, six to a line: "ops: push 5, pop".
std::string Script(const char* key, const std::vector<std::string>& calls);

// Text made once, for an example: examples hold plain pointers, so the text is kept for good.
const char* Kept(std::string text);

}  // namespace algoviz
