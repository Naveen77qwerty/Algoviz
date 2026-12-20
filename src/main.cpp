#include <algorithm>
#include <chrono>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <ftxui/component/component.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

using namespace ftxui;

namespace {
enum class Kind { Compare, Swap };
struct Step { Kind kind; int left; int right; };
struct Trace { std::vector<int> values; std::vector<Step> steps; };

// Adapted from third_party/dsa/C++/sorting_algorithms/linear/Bubble_sort.cpp.
Trace RecordBubbleSort(std::vector<int> values) {
  Trace trace{values, {}};
  const int size = static_cast<int>(values.size());
  for (int i = 0; i < size - 1; ++i) {
    bool swapped = false;
    for (int j = 0; j < size - i - 1; ++j) {
      trace.steps.push_back({Kind::Compare, j, j + 1});
      if (values[j] > values[j + 1]) {
        std::swap(values[j], values[j + 1]);
        trace.steps.push_back({Kind::Swap, j, j + 1});
        swapped = true;
      }
    }
    if (!swapped) break;
  }
  return trace;
}

class AppState {
 public:
  AppState() { NewInput(); }
  void NewInput() {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, 99);
    std::vector<int> values(24);
    for (int& value : values) value = dist(rng);
    trace_ = RecordBubbleSort(std::move(values));
    frame_ = 0;
    playing_ = false;
  }
  void Forward() { if (frame_ < trace_.steps.size()) ++frame_; }
  void Back() { if (frame_ > 0) --frame_; }
  void Toggle() { playing_ = !playing_; }
  void Tick() { if (playing_) Forward(); }
  void Faster() { delay_ms_ = std::max(10, delay_ms_ - 10); }
  void Slower() { delay_ms_ = std::min(500, delay_ms_ + 10); }
  int Delay() const { return delay_ms_; }
  bool Playing() const { return playing_; }
  size_t Frame() const { return frame_; }
  size_t Total() const { return trace_.steps.size(); }
  const std::vector<int>& Values() const { return trace_.values; }
  const Step* Current() const { return frame_ ? &trace_.steps[frame_ - 1] : nullptr; }
 private:
  Trace trace_;
  size_t frame_ = 0;
  bool playing_ = false;
  int delay_ms_ = 80;
};

Element Bars(const AppState& state) {
  Elements bars;
  const auto* step = state.Current();
  const int maximum = *std::max_element(state.Values().begin(), state.Values().end());
  for (size_t i = 0; i < state.Values().size(); ++i) {
    const bool active = step && (static_cast<int>(i) == step->left || static_cast<int>(i) == step->right);
    bars.push_back(gaugeUp(static_cast<float>(state.Values()[i]) / maximum) |
                   color(active ? (step->kind == Kind::Swap ? Color::Red : Color::Yellow) : Color::RGB(70, 170, 235)) |
                   size(WIDTH, EQUAL, 3));
  }
  return hbox(std::move(bars)) | center;
}

Element Render(const AppState& state) {
  const auto* step = state.Current();
  std::string explanation = "Ready. Space plays or pauses; arrows step through the trace.";
  if (step) explanation = step->kind == Kind::Compare ? "Compare adjacent values" : "Swap out-of-order values";
  auto title = text(" ALGORITHM VISUALIZER  /  BUBBLE SORT ") | bold | color(Color::Cyan);
  auto stats = text("Step " + std::to_string(state.Frame()) + " / " + std::to_string(state.Total()) +
                    "     " + (state.Playing() ? "PLAYING" : "PAUSED")) | color(Color::Green);
  auto footer = text(" space play/pause   ← → step   r shuffle   +/- speed   q quit ") | color(Color::GrayLight);
  return vbox({title, separator(), Bars(state) | flex, separator(), text("  " + explanation), stats, footer}) |
         borderRounded | color(Color::White);
}
}  // namespace

int main() {
  AppState state;
  auto screen = App::Fullscreen();
  auto component = Renderer([&] { return Render(state); });
  component |= CatchEvent([&](Event event) {
    if (event == Event::Character("q")) { screen.Exit(); return true; }
    if (event == Event::Character(" ")) { state.Toggle(); return true; }
    if (event == Event::ArrowRight || event == Event::Character("l")) { state.Forward(); return true; }
    if (event == Event::ArrowLeft || event == Event::Character("h")) { state.Back(); return true; }
    if (event == Event::Character("r")) { state.NewInput(); return true; }
    if (event == Event::Character("+")) { state.Faster(); return true; }
    if (event == Event::Character("-")) { state.Slower(); return true; }
    return false;
  });
  Loop loop(&screen, component);
  auto last_step = std::chrono::steady_clock::now();
  while (!loop.HasQuitted()) {
    if (!state.Playing()) {
      loop.RunOnceBlocking();
      last_step = std::chrono::steady_clock::now();
      continue;
    }
    const auto now = std::chrono::steady_clock::now();
    if (now - last_step >= std::chrono::milliseconds(state.Delay())) {
      state.Tick();
      last_step = now;
      screen.RequestAnimationFrame();
    }
    loop.RunOnce();
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
}
