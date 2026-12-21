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
Trace RecordCountingSort(std::vector<int> input);
Trace RecordRadixSort(std::vector<int> input);   // values must not be negative
Trace RecordBucketSort(std::vector<int> input);  // values 0..99, read as 0.00..0.99

}  // namespace algoviz
