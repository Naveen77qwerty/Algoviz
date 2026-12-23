#pragma once
// Whether a picture fits the room the screen gives it: drawn into far more room, the cells it
// marks must lie within width x height. Drawn into the room itself, what does not fit is cut off
// without a sign, which is why it is measured this way.
#include <string>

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

inline bool Fits(const Scene& scene, std::string* why = nullptr) {
  const int w = kPictureWidth + 60, h = kPictureHeight + 40;
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(w), ftxui::Dimension::Fixed(h));
  ftxui::Render(screen, SceneView(scene, kPictureWidth, kPictureHeight));
  int top = h, bottom = -1, left = w, right = -1;
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      const std::string& c = screen.PixelAt(x, y).character;
      if (c.empty() || c == " ") continue;
      top = std::min(top, y), bottom = std::max(bottom, y);
      left = std::min(left, x), right = std::max(right, x);
    }
  }
  const int across = right - left + 1, down = bottom - top + 1;
  if (bottom < 0 || (across <= kPictureWidth && down <= kPictureHeight)) return true;
  if (why) {  // the cells drawn, without colours
    *why = std::to_string(across) + " x " + std::to_string(down) + " cells:\n";
    for (int y = top; y <= bottom; ++y) {
      for (int x = left; x <= right; ++x) {
        const std::string& c = screen.PixelAt(x, y).character;
        *why += c.empty() ? " " : c;
      }
      *why += "\n";
    }
  }
  return false;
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
