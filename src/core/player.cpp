#include "core/player.hpp"

#include <utility>

namespace algoviz {

void Player::Load(Trace trace) {
  trace_ = std::move(trace);
  ToStart();
}

void Player::Apply(const Step& step, int direction) {
  switch (step.op) {
    case Op::Compare:
    case Op::CompareValues:
      compares_ += direction;
      break;
    case Op::Swap:  // swapping twice restores, so undo is the same swap
      std::swap(values_[step.i], values_[step.j]);
      swaps_ += direction;
      break;
    case Op::Write:
      values_[step.i] = direction > 0 ? step.value : step.old;
      writes_ += direction;
      break;
    case Op::Mark:
      mark_ = direction > 0 ? step.i : step.old;
      break;
    case Op::Range:
      first_ = direction > 0 ? step.i : step.value;
      last_ = direction > 0 ? step.j : step.old;
      break;
    case Op::Sorted:
      sorted_[step.i] = direction > 0;
      break;
    case Op::Count:
    case Op::Prefix:
      break;
    case Op::Aux:
      aux_[step.i] = direction > 0 ? step.value : step.old;
      writes_ += direction;
      break;
    case Op::CompareAux:
      compares_ += direction;
      break;
    case Op::Take:
      values_[step.i] = direction > 0 ? step.value : step.old;
      aux_[step.i] = direction > 0 ? kEmpty : step.value;
      writes_ += direction;
      break;
    case Op::Target:
      target_ = direction > 0 ? step.value : step.old;
      break;
    case Op::Found:
      found_ = direction > 0 ? step.i : step.old;
      break;
  }
}

bool Player::Forward() {
  if (position_ == Total()) return false;
  Apply(trace_.steps[position_++], 1);
  return true;
}

bool Player::Back() {
  if (position_ == 0) return false;
  Apply(trace_.steps[--position_], -1);
  return true;
}

void Player::ToStart() {
  values_ = trace_.input;
  aux_.assign(values_.size(), kEmpty);
  sorted_.assign(values_.size(), false);
  position_ = 0;
  compares_ = swaps_ = writes_ = 0;
  mark_ = first_ = last_ = -1;
  target_ = kEmpty;
  found_ = kNotYet;
  owed_ = 0;
  playing_ = false;
}

void Player::ToEnd() {
  while (Forward()) {}
  playing_ = false;
}

void Player::TogglePlay() {
  if (!playing_ && position_ == Total()) ToStart();
  playing_ = !playing_;
  owed_ = 0;
}

bool Player::Advance(double seconds) {
  if (!playing_) return false;
  owed_ += seconds * Speed();
  bool moved = false;
  for (; owed_ >= 1; owed_ -= 1) {
    if (!Forward()) break;
    moved = true;
  }
  if (position_ == Total()) playing_ = false;
  return moved;
}

void Player::Faster() {
  if (speed_ + 1 < kSpeeds.size()) ++speed_;
}

void Player::Slower() {
  if (speed_ > 0) --speed_;
}

}  // namespace algoviz
