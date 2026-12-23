#pragma once
#include <optional>
#include <string>
#include <vector>

#include "core/step.hpp"

// Your own input for an animation: the problem it shows is written out as text you can change,
// and the text is read back, checked, and animated.
namespace algoviz {

// Something to learn from what was typed: why it cannot run, or what to notice while it does.
struct Lesson {
  int line = 0;      // 1-based line of the text it is about; 0 for the input as a whole
  std::string text;  // a sentence or two, saying why
  bool operator==(const Lesson&) const = default;
};

struct Outcome {
  std::optional<Trace> trace;  // empty when the input was refused
  std::vector<Lesson> refused;  // why it cannot run; empty when it runs
  std::vector<Lesson> notes;    // it runs, but this is worth knowing
};

// An input picked to show something: an edge case, a worst case, a mistake to learn from.
struct Example {
  const char* name;  // what it shows, a few words
  const char* text;
};

struct Custom {
  const char* help;  // what the text holds and its limits, one or two short lines
  std::string (*text)(const std::vector<int>& input);  // the problem record(input) shows, as text
  Outcome (*run)(const std::string& text);
  std::vector<Example> examples = {};
};

}  // namespace algoviz
