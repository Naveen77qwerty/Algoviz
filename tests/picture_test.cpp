// Checks every program drawn as pictures, so each new one is held to the same rules.
#include <gtest/gtest.h>

#include <regex>
#include <string>

#include <ftxui/screen/screen.hpp>

#include "fits.hpp"
#include "ui/canvas.hpp"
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

}  // namespace
}  // namespace algoviz
