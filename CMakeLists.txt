cmake_minimum_required(VERSION 3.22)  # Ubuntu 22.04
project(algoviz VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(ALGOVIZ_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if(ALGOVIZ_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -g)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v7.0.3
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ftxui)
# FTXUI's headers as system headers, so our warnings stay off them. (FetchContent's SYSTEM does
# this from CMake 3.25.)
foreach(part screen dom component)
  get_target_property(headers ${part} INTERFACE_INCLUDE_DIRECTORIES)
  set_target_properties(${part} PROPERTIES INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${headers}")
endforeach()

# Warnings are errors here and in CI. The installer turns that off: a new compiler's new warning (or
# GCC 12's false ones in its own <string> at -O2) shouldn't stop someone installing.
option(ALGOVIZ_WERROR "Treat warnings as errors" ON)
set(ALGOVIZ_WARNINGS -Wall -Wextra -Wpedantic)
if(ALGOVIZ_WERROR)
  list(APPEND ALGOVIZ_WARNINGS -Werror)
endif()

add_library(algoviz_lib
  src/core/catalog.cpp
  src/core/input.cpp
  src/core/player.cpp
  src/custom/calls.cpp
  src/custom/form.cpp
  src/custom/graphs.cpp
  src/custom/lists.cpp
  src/custom/matching.cpp
  src/custom/greedy.cpp
  src/custom/dp.cpp
  src/custom/backtracking.cpp
  src/custom/branch_bound.cpp
  src/custom/divide.cpp
  src/custom/registry.cpp
  src/custom/searching.cpp
  src/custom/sorting.cpp
  src/custom/structures.cpp
  src/custom/trees.cpp
  src/custom/hashing.cpp
  src/custom/weighted_graphs.cpp
  src/custom/net_text.cpp
  src/custom/traversals.cpp
  src/recorders/backtracking/backtracking.cpp
  src/recorders/branch_bound/branch_bound.cpp
  src/recorders/divide/divide.cpp
  src/recorders/dp/dp_graphs.cpp
  src/recorders/dp/dp_tables.cpp
  src/recorders/dp/dp_variants.cpp
  src/recorders/film.cpp
  src/recorders/graphs/disjoint_set.cpp
  src/recorders/graphs/net.cpp
  src/recorders/graphs/representations.cpp
  src/recorders/graphs/traversal.cpp
  src/recorders/graphs/tree_walks.cpp
  src/recorders/greedy/greedy_arrays.cpp
  src/recorders/greedy/greedy_graphs.cpp
  src/recorders/hashing/hashes.cpp
  src/recorders/lists/lists.cpp
  src/recorders/searching/matrix_search.cpp
  src/recorders/searching/searches.cpp
  src/recorders/sorting/bubble.cpp
  src/recorders/sorting/sorts.cpp
  src/recorders/strings/strings.cpp
  src/recorders/structures/structures.cpp
  src/recorders/trees/bsp_tree.cpp
  src/recorders/trees/multiway_trees.cpp
  src/recorders/trees/range_trees.cpp
  src/recorders/trees/search_trees.cpp
  src/recorders/trees/text_trees.cpp
  src/ui/editor.cpp
  src/ui/scene_view.cpp
  src/ui/screen.cpp
)
target_include_directories(algoviz_lib PUBLIC src)
target_link_libraries(algoviz_lib PUBLIC ftxui::component ftxui::dom ftxui::screen)
target_compile_options(algoviz_lib PRIVATE ${ALGOVIZ_WARNINGS})

add_executable(algoviz src/main.cpp)
target_link_libraries(algoviz PRIVATE algoviz_lib)
# The app reads your source files from here at run time.
target_compile_definitions(algoviz PRIVATE ALGOVIZ_SOURCE_DIR="${PROJECT_SOURCE_DIR}/third_party/dsa")
target_compile_options(algoviz PRIVATE ${ALGOVIZ_WARNINGS})

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
