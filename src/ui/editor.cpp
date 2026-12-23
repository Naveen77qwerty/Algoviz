#include "ui/editor.hpp"

#include <algorithm>

namespace algoviz {

void Editor::Set(const std::string& text) {
  lines_.assign(1, "");
  for (char c : text) {
    if (c == '\n') lines_.emplace_back();
    else if (c >= ' ' && c <= '~') lines_.back() += c;
  }
  row_ = static_cast<int>(lines_.size()) - 1;
  column_ = static_cast<int>(lines_.back().size());
}

std::string Editor::Text() const {
  std::string out;
  for (std::size_t i = 0; i < lines_.size(); ++i) out += (i ? "\n" : "") + lines_[i];
  return out;
}

bool Editor::Type(char c) {
  if (c < ' ' || c > '~') return false;
  lines_[row_].insert(lines_[row_].begin() + column_, c);
  ++column_;
  return true;
}

void Editor::Enter() {
  std::string rest = lines_[row_].substr(column_);
  lines_[row_].erase(column_);
  lines_.insert(lines_.begin() + row_ + 1, std::move(rest));
  ++row_;
  column_ = 0;
}

void Editor::Backspace() {
  if (column_ > 0) {
    lines_[row_].erase(--column_, 1);
  } else if (row_ > 0) {
    column_ = static_cast<int>(lines_[row_ - 1].size());
    lines_[row_ - 1] += lines_[row_];
    lines_.erase(lines_.begin() + row_);
    --row_;
  }
}

void Editor::Delete() {
  if (column_ < static_cast<int>(lines_[row_].size())) {
    lines_[row_].erase(column_, 1);
  } else if (row_ + 1 < static_cast<int>(lines_.size())) {
    lines_[row_] += lines_[row_ + 1];
    lines_.erase(lines_.begin() + row_ + 1);
  }
}

void Editor::Left() {
  if (column_ > 0) {
    --column_;
  } else if (row_ > 0) {
    --row_;
    column_ = static_cast<int>(lines_[row_].size());
  }
}

void Editor::Right() {
  if (column_ < static_cast<int>(lines_[row_].size())) {
    ++column_;
  } else if (row_ + 1 < static_cast<int>(lines_.size())) {
    ++row_;
    column_ = 0;
  }
}

void Editor::Up() {
  if (row_ == 0) return Home();
  --row_;
  column_ = std::min(column_, static_cast<int>(lines_[row_].size()));
}

void Editor::Down() {
  if (row_ + 1 == static_cast<int>(lines_.size())) return End();
  ++row_;
  column_ = std::min(column_, static_cast<int>(lines_[row_].size()));
}

void Editor::Home() { column_ = 0; }
void Editor::End() { column_ = static_cast<int>(lines_[row_].size()); }

}  // namespace algoviz
