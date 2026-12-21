#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "core/step.hpp"

namespace algoviz {

struct Animation {
  const char* big_o;
  const char* traits;
  const char* mark;  // what Op::Mark points at
  Trace (*record)(std::vector<int>);
  const char* aux = nullptr;  // name of the second array, if it uses one
  const char* key = "";       // what it counts by
};

struct Entry {
  std::string family;
  std::string name;
  std::filesystem::path c_file;
  std::filesystem::path cpp_file;
  const Animation* animation = nullptr;  // null: source only, for now
};

// Indices of the entries whose name or family contains `query`, ignoring case, spaces and
// punctuation. An empty query matches everything.
std::vector<int> Matches(const std::vector<Entry>& catalog, const std::string& query);

// Every program found under root/C, grouped by family.
std::vector<Entry> LoadCatalog(const std::filesystem::path& root);
std::vector<std::string> ReadLines(const std::filesystem::path& file);

}  // namespace algoviz
