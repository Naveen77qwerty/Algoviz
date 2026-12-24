#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/step.hpp"

namespace algoviz {

// Replays a trace. Every step can be applied and undone, so no snapshots are kept.
class Player {
 public:
  static constexpr std::array<int, 9> kSpeeds{1, 2, 4, 8, 15, 30, 60, 120, 240};

  void Load(Trace trace);
  bool Forward();
  bool Back();
  void ToStart();
  void ToEnd();
  void TogglePlay();
  void Pause() { playing_ = false; }
  // Applies as many steps as `seconds` allows at the current speed. Returns true if any.
  bool Advance(double seconds);
  void Faster();
  void Slower();

  bool Playing() const { return playing_; }
  std::size_t Position() const { return position_; }
  std::size_t Total() const { return trace_.steps.size(); }
  const std::vector<int>& Values() const { return values_; }
  const std::vector<int>& Aux() const { return aux_; }  // kEmpty where unused
  bool IsSorted(std::size_t index) const { return sorted_[index]; }
  int Mark() const { return mark_; }  // -1 if none
  int RangeFirst() const { return first_; }  // -1 if none
  int RangeLast() const { return last_; }
  int Target() const { return target_; }  // kEmpty if this is not a search
  int Found() const { return found_; }    // kNotYet while searching, -1 if absent, else the slot
  // A tree is the values, which are its nodes in the order they were made, and links between them.
  int Root() const { return root_; }  // -1 if empty
  int Left(int node) const { return left_[node]; }
  int Right(int node) const { return right_[node]; }
  // The picture on show, for programs drawn as pictures; nullptr for the others.
  const Scene* Picture() const {
    return scene_ < 0 ? nullptr : &trace_.scenes[static_cast<std::size_t>(scene_)];
  }
  // Every picture of the film, for what has to suit all of them.
  const std::vector<Scene>& Scenes() const { return trace_.scenes; }
  // A number no other film loaded since the program started has had.
  std::uint64_t Film() const { return film_; }
  // The last applied step, or nullptr at the start.
  const Step* Current() const { return position_ ? &trace_.steps[position_ - 1] : nullptr; }
  int Compares() const { return compares_; }
  int Swaps() const { return swaps_; }
  int Writes() const { return writes_; }
  int Speed() const { return kSpeeds[speed_]; }

 private:
  void Apply(const Step& step, int direction);

  Trace trace_;
  std::uint64_t film_ = 0;
  std::vector<int> values_;
  std::vector<int> aux_;
  std::vector<bool> sorted_;
  std::vector<int> left_;
  std::vector<int> right_;
  int root_ = -1;
  int scene_ = -1;
  std::size_t position_ = 0;
  std::size_t speed_ = 4;
  double owed_ = 0;
  bool playing_ = false;
  int compares_ = 0;
  int swaps_ = 0;
  int writes_ = 0;
  int mark_ = -1;
  int first_ = -1;
  int last_ = -1;
  int target_ = kEmpty;
  int found_ = kNotYet;
};

}  // namespace algoviz
