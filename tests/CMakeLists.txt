find_package(GTest REQUIRED)
include(GoogleTest)

# Your unmodified files. Names are renamed per file so they can all be linked together.
set(dsa ${PROJECT_SOURCE_DIR}/third_party/dsa)
set(refs)
function(add_reference name file)
  add_library(${name} STATIC ${dsa}/${file})
  target_compile_definitions(${name} PRIVATE main=${name}_main print=${name}_print ${ARGN})
  target_compile_options(${name} PRIVATE -w)  # not ours to fix here
  set(refs ${refs} ${name} PARENT_SCOPE)
endfunction()

set(n sorting_algorithms/non-linear)
set(l sorting_algorithms/linear)
add_reference(bubble_c C/${l}/Bubble_sort.c)
add_reference(insertion_c C/${l}/InsertionSort.c)
add_reference(selection_c C/${l}/SelectionSort.c)
add_reference(merge_c C/${n}/Merge_sort.c)
add_reference(quick_c C/${n}/Quick_sort.c)
add_reference(heap_c C/${n}/Heap_sort.c swap=heap_c_swap)
add_reference(counting_c C/${n}/Counting_sort.c get_max=counting_c_max get_min=counting_c_min)
add_reference(radix_c C/${n}/Radix_sort.c get_max=radix_c_max counting_sort_by_digit=radix_c_pass)
add_reference(bucket_c C/${n}/Bucket_sort.c insertion_sort=bucket_c_insertion)
add_reference(counting_cpp C++/${n}/Counting_sort.cpp counting_sort=counting_sort_cpp)
add_reference(radix_cpp C++/${n}/Radix_sort.cpp radix_sort=radix_sort_cpp get_max=radix_cpp_max
              counting_sort_by_digit=radix_cpp_pass)
add_reference(bucket_cpp C++/${n}/Bucket_sort.cpp bucket_sort=bucket_sort_cpp)
add_reference(bubble_cpp C++/${l}/Bubble_sort.cpp bubble_sort=bubble_sort_cpp)
add_reference(insertion_cpp C++/${l}/InsertionSort.cpp insertion_sort=insertion_sort_cpp)
add_reference(selection_cpp C++/${l}/SelectionSort.cpp selection_sort=selection_sort_cpp)
add_reference(merge_cpp C++/${n}/Merge_sort.cpp merge_sort=merge_sort_cpp)
add_reference(quick_cpp C++/${n}/Quick_sort.cpp quick_sort=quick_sort_cpp)
add_reference(heap_cpp C++/${n}/Heap_sort.cpp heap_sort=heap_sort_cpp)

# The five sorts added later. C++ entry points are renamed so the C and C++ copies can't meet.
add_reference(tree_c C/${n}/TreeSort.c)
add_reference(bottom_up_c C/${n}/BottomUpMergeSort.c merge=bottom_up_c_merge)
add_reference(iterative_quick_c C/${n}/IterativeQuickSort.c swap=iterative_quick_c_swap
              partition=iterative_quick_c_partition)
add_reference(threaded_c C/${n}/MultithreadedMergeSort.c merge=threaded_c_merge
              mergeSort=threaded_c_merge_sort)
add_reference(recursive_c C/${l}/RecursiveSimpleSorts.c swap=recursive_c_swap)
add_reference(tree_cpp C++/${n}/TreeSort.cpp treeSort=tree_sort_cpp)
add_reference(bottom_up_cpp C++/${n}/BottomUpMergeSort.cpp bottomUpMergeSort=bottom_up_merge_sort_cpp)
add_reference(iterative_quick_cpp C++/${n}/IterativeQuickSort.cpp
              iterativeQuickSort=iterative_quick_sort_cpp)
add_reference(threaded_cpp C++/${n}/MultithreadedMergeSort.cpp mergeSort=threaded_merge_sort_cpp)
add_reference(recursive_cpp C++/${l}/RecursiveSimpleSorts.cpp insertionSort=insertion_sort_rec_cpp)

# Searches. Names are renamed so that the several binarySearch and linearSearch can all be linked.
set(c Searching_algorithms)
add_reference(linear_search_c C/${c}/LinearSearch.c linearSearch=linear_search_c_fn)
add_reference(binary_search_c C/${c}/BinarySearch.c binarySearch=binary_search_c_fn)
add_reference(jump_search_c C/${c}/JumpSearch.c jumpSearch=jump_search_c_fn)
add_reference(order_agnostic_c C/${c}/OrderAgnosticBinarySearch.c orderAgnosticSearch=order_agnostic_c_fn)
add_reference(recursive_search_c C/${c}/RecursiveSearch.c binarySearch=recursive_binary_c_fn
              linearSearch=recursive_linear_c_fn)
add_reference(divide_search_c C/Algorithms/DivideAndConquer/BinarySearch.c binarySearch=divide_binary_c_fn)
add_reference(linear_search_cpp C++/${c}/LinearSearch.cpp linearSearch=linear_search_cpp_fn)
add_reference(binary_search_cpp C++/${c}/BinarySearch.cpp binarySearch=binary_search_cpp_fn)
add_reference(jump_search_cpp C++/${c}/JumpSearch.cpp jumpSearch=jump_search_cpp_fn)
add_reference(order_agnostic_cpp C++/${c}/OrderAgnosticBinarySearch.cpp orderAgnosticSearch=order_agnostic_cpp_fn)
add_reference(recursive_search_cpp C++/${c}/RecursiveSearch.cpp binarySearch=recursive_binary_cpp_fn
              linearSearch=recursive_linear_cpp_fn)
add_reference(divide_search_cpp C++/Algorithms/DivideAndConquer/BinarySearch.cpp
              binarySearch=divide_binary_cpp_fn)

find_package(Threads REQUIRED)
add_executable(algoviz_tests sort_test.cpp search_test.cpp player_test.cpp screen_test.cpp)
target_link_libraries(algoviz_tests PRIVATE algoviz_lib ${refs} Threads::Threads m GTest::gtest_main)
target_compile_options(algoviz_tests PRIVATE ${ALGOVIZ_WARNINGS})
target_compile_definitions(algoviz_tests PRIVATE ALGOVIZ_SOURCE_DIR="${dsa}")
gtest_discover_tests(algoviz_tests)
