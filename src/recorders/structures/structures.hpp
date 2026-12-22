#pragma once
#include <cstddef>
#include <vector>

#include "core/step.hpp"

// Stacks, queues and priority queues. They are not run on an array: a script of actions is run on
// them. Each recorder follows the matching third_party/dsa file. The Record* versions make a
// script up from the generated input (every value is added, with some removals mixed in, or for
// the priority queues a peek and a few extractions at the end). The *Run versions take the script
// exactly as it is, which is what the tests use.
namespace algoviz {

struct Action {
  enum class Kind { Add, Remove, Peek };
  Kind kind;
  int value = 0;       // Add: what is stored
  bool front = false;  // lists: work at the front (the head), not at the back
};

// The scripts the Record* versions run. Lists: every value is added, and after every third one a
// node is taken out (never the last). Priority queues: all the values (at most `most`), a peek,
// then a quarter of them extracted (at least two).
enum class Ends { Stack, Queue, Deque };  // which ends of the list the script works on
std::vector<Action> ListScript(const std::vector<int>& input, Ends ends);
std::vector<Action> PriorityScript(const std::vector<int>& input, std::size_t most = ~std::size_t{0});

Trace RecordStack(std::vector<int> input);
Trace RecordQueue(std::vector<int> input);
Trace RecordCircularQueue(std::vector<int> input);
Trace RecordDeque(std::vector<int> input);
Trace RecordArrayPriorityQueue(std::vector<int> input);
Trace RecordHeapPriorityQueue(std::vector<int> input);
Trace RecordBstPriorityQueue(std::vector<int> input);

// Remove from a priority queue takes out the largest value; a Peek looks at it.
Trace StackRun(const std::vector<Action>& script);
Trace QueueRun(const std::vector<Action>& script);
Trace CircularQueueRun(const std::vector<Action>& script);
Trace DequeRun(const std::vector<Action>& script);
Trace ArrayPriorityQueueRun(const std::vector<Action>& script);
Trace HeapPriorityQueueRun(const std::vector<Action>& script);
Trace BstPriorityQueueRun(const std::vector<Action>& script);

}  // namespace algoviz
