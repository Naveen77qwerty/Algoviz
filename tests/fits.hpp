#pragma once
// Whether a picture fits the room the screen gives it: drawn into far more room, the cells it
// marks must lie within width x height. Drawn into the room itself, what does not fit is cut off
// without a sign, which is why it is measured this way.
#include <string>
#include <utility>

#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/screen.hpp>

#include "core/scene.hpp"
#include "core/step.hpp"
#include "ui/canvas.hpp"
#include "ui/scene_view.hpp"

namespace algoviz {

// At 80 x 24 the picture gets 50 columns and 15 lines.
constexpr int kPictureWidth = 50;
constexpr int kPictureHeight = 15;

// The cells a picture marks, drawn at a zoom into far more room than width x height: how far
// across and down they reach, and the cells themselves when `drawn` is given.
inline std::pair<int, int> Extent(const Scene& scene, int width, int height, int zoom, std::string* drawn = nullptr) {
  const int w = width + 60, h = height + 40;
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(w), ftxui::Dimension::Fixed(h));
  ftxui::Render(screen, SceneView(scene, width, height, zoom));
  int top = h, bottom = -1, left = w, right = -1;
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const std::string& c = screen.PixelAt(x, y).character;
      if (c.empty() || c == " ") continue;
      top = std::min(top, y), bottom = std::max(bottom, y);
      left = std::min(left, x), right = std::max(right, x);
    }
  }
  if (bottom < 0) return {0, 0};
  if (drawn) {  // the cells drawn, without colours
    for (int y = top; y <= bottom; ++y) {
      for (int x = left; x <= right; ++x) {
        const std::string& c = screen.PixelAt(x, y).character;
        *drawn += c.empty() ? " " : c;
      }
      *drawn += "\n";
    }
  }
  return {right - left + 1, bottom - top + 1};
}

// Whether a picture at a zoom fits in width x height.
inline bool FitsIn(const Scene& scene, int width, int height, int zoom, std::string* why = nullptr) {
  std::string drawn;
  const auto [across, down] = Extent(scene, width, height, zoom, why ? &drawn : nullptr);
  if (across <= width && down <= height) return true;
  if (why) *why = std::to_string(across) + " x " + std::to_string(down) + " cells:\n" + drawn;
  return false;
}

inline bool Fits(const Scene& scene, std::string* why = nullptr) {
  return FitsIn(scene, kPictureWidth, kPictureHeight, 1, why);
}

// The first caption of a picture trace that is too long for its line (49 cells), or that is not
// last but starts "Done", or the last that does not; empty when all are sound.
inline std::string BadCaption(const Trace& trace) {
  for (std::size_t k = 0; k < trace.scenes.size(); ++k) {
    const std::string& c = trace.scenes[k].caption;
    const bool last = k + 1 == trace.scenes.size();
    if (Glyphs(c) > 49 || c.empty() || (c.rfind("Done", 0) == 0) != last) return c.empty() ? "(empty)" : c;
  }
  return "";
}

}  // namespace algoviz
