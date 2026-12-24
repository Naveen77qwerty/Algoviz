// Checks every program drawn as pictures, so each new one is held to the same rules.
#include <gtest/gtest.h>

#include <algorithm>
#include <regex>
#include <string>
#include <vector>

#include <ftxui/screen/screen.hpp>

#include "fits.hpp"
#include "ui/canvas.hpp"
#include "ui/scene_view.hpp"
#include "ui/screen.hpp"

namespace algoviz {
namespace {

const std::vector<Entry>& Catalog() {
  static const auto catalog = LoadCatalog(ALGOVIZ_SOURCE_DIR);
  return catalog;
}

std::vector<int> Pictures() {
  std::vector<int> found;
  for (std::size_t i = 0; i < Catalog().size(); ++i)
    if (Catalog()[i].animation && Catalog()[i].animation->shape == Shape::Picture) found.push_back(static_cast<int>(i));
  return found;
}

std::string Draw(int open, const Player& player) {
  const std::vector<std::string> source;
  auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
  ftxui::Render(screen, RenderScreen({Catalog(), open, open, Page::Animation, player, InputKind::Random, source, 0,
                                      false},
                                     80, 24));
  return std::regex_replace(screen.ToString(), std::regex("\x1b\\[[0-9;]*m"), "");
}

bool Has(const std::string& out, const std::string& needle) { return out.find(needle) != std::string::npos; }

TEST(Pictures, InfoPanelTitlesAreNotCut) {
  for (int entry : Pictures()) {
    const auto& animation = *Catalog()[entry].animation;
    Player p;
    p.Load(animation.record(MakeInput(InputKind::Random, 24, 2)));
    const std::string title = std::string("³ ") + animation.big_o + " · " + animation.traits + " ─";
    EXPECT_TRUE(Has(Draw(entry, p), title)) << title;
  }
}

// The caption line holds 49 cells at the smallest window.
TEST(Pictures, EveryCaptionFitsOnItsLineAndEveryStageDraws) {
  for (int entry : Pictures()) {
    const auto& name = Catalog()[entry].name;
    for (auto [kind, size] : {std::pair{InputKind::Random, 4}, {InputKind::Random, 24}, {InputKind::Random, 48},
                              {InputKind::FewUnique, 24}, {InputKind::Reversed, 48}}) {
      Player p;
      p.Load(Catalog()[entry].animation->record(MakeInput(kind, size, 5)));
      ASSERT_NE(p.Picture(), nullptr) << name;
      EXPECT_LE(p.Total(), 4000u) << name;  // every picture is kept, so not too many
      for (bool more = true; more; more = p.Forward()) {
        const std::string& caption = p.Picture()->caption;
        EXPECT_LE(Glyphs(caption), 49) << name << ": " << caption;
        EXPECT_FALSE(caption.empty()) << name << " step " << p.Position();
        if (p.Position() % 37 == 0 || p.Position() == p.Total()) {  // drawing is slow under the sanitizers
          EXPECT_TRUE(Has(Draw(entry, p), "[q] quit")) << name << " step " << p.Position();
          std::string why;
          EXPECT_TRUE(Fits(*p.Picture(), &why)) << name << " step " << p.Position() << ": " << why;
        }
      }
      EXPECT_EQ(p.Picture()->caption.rfind("Done", 0), 0u) << name << " ends on: " << p.Picture()->caption;
    }
  }
}

// On a bigger screen a picture is zoomed to fill more of it, the same zoom for the whole film:
// every picture must still fit, and the middle picture of the middle film fill `least` of the room
// across or down. Before zooming every picture stayed the size it is at 80 x 24.
void ExpectZoomedToFit(int width, int height, double least, bool every_one_zooms) {
  std::vector<double> fills;
  for (int entry : Pictures()) {
    const auto& name = Catalog()[entry].name;
    for (auto [kind, size] : {std::pair{InputKind::Random, 24}, {InputKind::FewUnique, 48}}) {
      Player p;
      p.Load(Catalog()[entry].animation->record(MakeInput(kind, size, 3)));
      const auto& scenes = p.Scenes();
      const int zoom = Zoom(scenes, width, height);
      if (every_one_zooms) {
        EXPECT_GE(zoom, 2) << name << " stays small";
      }
      std::vector<std::size_t> picked{scenes.size() - 1};  // the last, and 8 more: slow under sanitizers
      for (std::size_t k = 0; k + 1 < scenes.size(); k += std::max<std::size_t>(1, scenes.size() / 8))
        picked.push_back(k);
      std::vector<double> fill;
      for (const std::size_t k : picked) {
        const auto [across, down] = Extent(scenes[k], width, height, zoom);
        std::string why;
        if (across > width || down > height) FitsIn(scenes[k], width, height, zoom, &why);
        ASSERT_TRUE(why.empty()) << name << " picture " << k << " at zoom " << zoom << ": " << why;
        if (zoom > 1) {  // zoomed, it keeps a margin, so it does not look too big
          EXPECT_LE(across, width * 4 / 5) << name << " picture " << k << " at zoom " << zoom;
          EXPECT_LE(down, height * 5 / 6) << name << " picture " << k << " at zoom " << zoom;
        }
        fill.push_back(std::max(1.0 * across / width, 1.0 * down / height));
      }
      std::sort(fill.begin(), fill.end());
      fills.push_back(fill[fill.size() / 2]);
    }
  }
  std::sort(fills.begin(), fills.end());
  EXPECT_GE(fills[fills.size() / 2], least);
}

// the room a picture gets in windows of 80 x 24, 120 x 36, 160 x 45 and 200 x 55
TEST(Pictures, ZoomedTheyStillFitInTheSmallestWindow) { ExpectZoomedToFit(50, 15, 0.70, false); }
TEST(Pictures, ZoomedTheyFillMoreOfAWindowOf120By36) { ExpectZoomedToFit(90, 27, 0.60, false); }
TEST(Pictures, ZoomedTheyFillMoreOfAWindowOf160By45) { ExpectZoomedToFit(130, 36, 0.55, false); }
TEST(Pictures, EveryOneZoomsInAWindowOf200By55) { ExpectZoomedToFit(170, 46, 0.50, true); }

}  // namespace
}  // namespace algoviz
