#pragma once
#include <vector>

#include "core/step.hpp"

// Each recorder follows the loops in the matching third_party/dsa file.
namespace algoviz {

Trace RecordBubbleSort(std::vector<int> input);
Trace RecordInsertionSort(std::vector<int> input);
Trace RecordSelectionSort(std::vector<int> input);
Trace RecordMergeSort(std::vector<int> input);
Trace RecordQuickSort(std::vector<int> input);
Trace RecordHeapSort(std::vector<int> input);

}  // namespace algoviz
