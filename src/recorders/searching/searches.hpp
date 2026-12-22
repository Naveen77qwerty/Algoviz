#pragma once
#include <vector>

#include "core/step.hpp"

// Each recorder follows the loops in the matching third_party/dsa file. The ones without a
// target take the generated input, put it in the order the search needs, and pick a target
// from it (about one time in five a value that is not there). The *For versions take the
// array exactly as it is and a target, which is what the tests use.
namespace algoviz {

Trace RecordLinearSearch(std::vector<int> input);
Trace RecordBinarySearch(std::vector<int> input);
Trace RecordJumpSearch(std::vector<int> input);
Trace RecordOrderAgnosticSearch(std::vector<int> input);  // sorted up or down
Trace RecordRecursiveBinarySearch(std::vector<int> input);

Trace LinearSearchFor(std::vector<int> array, int target);
Trace BinarySearchFor(std::vector<int> sorted, int target);
Trace JumpSearchFor(std::vector<int> sorted, int target);
Trace OrderAgnosticSearchFor(std::vector<int> sorted, int target);
Trace RecursiveBinarySearchFor(std::vector<int> sorted, int target);

}  // namespace algoviz
