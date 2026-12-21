#include "core/catalog.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <tuple>
#include <map>

#include "recorders/sorting/sorts.hpp"

namespace algoviz {
namespace {
namespace fs = std::filesystem;

const std::map<std::string, Animation>& Animations() {
  static const std::map<std::string, Animation> all{
      {"sorting_algorithms/linear/Bubble_sort", {"O(n²)", "stable", "", RecordBubbleSort}},
      {"sorting_algorithms/linear/InsertionSort", {"O(n²)", "stable", "", RecordInsertionSort}},
      {"sorting_algorithms/linear/SelectionSort", {"O(n²)", "not stable", "smallest so far", RecordSelectionSort}},
      {"sorting_algorithms/non-linear/Merge_sort", {"O(n log n)", "stable", "", RecordMergeSort}},
      {"sorting_algorithms/non-linear/Quick_sort", {"O(n log n) average", "not stable", "pivot", RecordQuickSort}},
      {"sorting_algorithms/non-linear/Heap_sort", {"O(n log n)", "not stable", "", RecordHeapSort}},
      {"sorting_algorithms/non-linear/Counting_sort",
       {"O(n + k)", "stable", "smallest / largest so far", RecordCountingSort, "output", "value"}},
      {"sorting_algorithms/non-linear/Radix_sort",
       {"O(d(n + k))", "stable", "largest so far", RecordRadixSort, "output", "digit"}},
      {"sorting_algorithms/non-linear/Bucket_sort",
       {"O(n + k) average", "stable", "", RecordBucketSort, "buckets", "bucket"}},
  };
  return all;
}

std::string Family(const std::string& folder) {
  static const std::map<std::string, std::string> names{
      {"sorting_algorithms", "Sorting"}, {"Searching_algorithms", "Searching"},
      {"linked_lists", "Linked lists"},  {"stack_&_queues", "Stacks & queues"},
      {"Priority_Queue", "Priority queues"}, {"BranchAndBound", "Branch & bound"},
      {"DivideAndConquer", "Divide & conquer"}, {"DP", "Dynamic programming"}};
  const auto it = names.find(folder);
  return it == names.end() ? folder : it->second;
}

// "InsertionSort" and "Bubble_sort" become "Insertion Sort" and "Bubble Sort".
std::string Pretty(const std::string& stem) {
  std::string out;
  for (std::size_t i = 0; i < stem.size(); ++i) {
    const char c = stem[i];
    if (i && std::isupper(static_cast<unsigned char>(c)) &&
        std::islower(static_cast<unsigned char>(stem[i - 1])))
      out += ' ';
    if (c == '_') out += ' ';
    else if (i && stem[i - 1] == '_') out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    else out += c;
  }
  return out;
}

// "Linked lists" and "linkedlist" should meet in the middle.
std::string Plain(const std::string& in) {
  std::string out;
  for (unsigned char c : in)
    if (std::isalnum(c)) out += static_cast<char>(std::tolower(c));
  return out;
}

}  // namespace

std::vector<int> Matches(const std::vector<Entry>& catalog, const std::string& query) {
  const std::string wanted = Plain(query);
  std::vector<int> found;
  for (std::size_t i = 0; i < catalog.size(); ++i) {
    if (Plain(catalog[i].name).find(wanted) != std::string::npos ||
        Plain(catalog[i].family).find(wanted) != std::string::npos) {
      found.push_back(static_cast<int>(i));
    }
  }
  return found;
}

std::vector<Entry> LoadCatalog(const fs::path& root) {
  std::vector<Entry> entries;
  std::error_code error;
  for (const auto& item : fs::recursive_directory_iterator(root / "C", error)) {
    if (item.path().extension() != ".c") continue;
    fs::path relative = fs::relative(item.path(), root / "C");
    relative.replace_extension();
    const bool sorting = *relative.begin() == "sorting_algorithms";
    const std::string folder = (sorting ? *relative.begin() : relative.parent_path().filename()).string();
    Entry entry{Family(folder), Pretty(relative.filename().string()), item.path(),
                root / "C++" / relative, nullptr};
    entry.cpp_file += ".cpp";
    const auto found = Animations().find(relative.generic_string());
    if (found != Animations().end()) entry.animation = &found->second;
    entries.push_back(std::move(entry));
  }
  // Sorting first (it is animated), then the rest by family and name.
  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    const auto key = [](const Entry& e) { return std::tuple(e.family != "Sorting", e.family, e.name); };
    return key(a) < key(b);
  });
  return entries;
}

std::vector<std::string> ReadLines(const fs::path& file) {
  std::ifstream in(file);
  std::vector<std::string> lines;
  for (std::string line; std::getline(in, line);) {
    std::string clean;
    for (char c : line) {
      if (c == '\t') clean += "    ";
      else if (c != '\r') clean += c;
    }
    lines.push_back(std::move(clean));
  }
  return lines;
}

}  // namespace algoviz
