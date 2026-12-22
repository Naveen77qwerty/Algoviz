#include <gtest/gtest.h>

#include "core/input.hpp"
#include "core/player.hpp"
#include "recorders/sorting/sorts.hpp"

namespace algoviz {
namespace {

TEST(Player, StopsAtBothEnds) {
  Player p;
  p.Load(RecordBubbleSort({2, 1}));
  EXPECT_FALSE(p.Back());
  p.ToEnd();
  EXPECT_FALSE(p.Forward());
  EXPECT_EQ(p.Position(), p.Total());
}

TEST(Player, AdvanceFollowsSpeedAndStopsAtEnd) {
  Player p;
  p.Load(RecordBubbleSort(MakeInput(InputKind::Reversed, 16, 1)));
  EXPECT_FALSE(p.Advance(10));  // paused
  p.TogglePlay();
  p.Advance(1.0);
  EXPECT_EQ(p.Position(), static_cast<std::size_t>(p.Speed()));
  p.Advance(1000);
  EXPECT_EQ(p.Position(), p.Total());
  EXPECT_FALSE(p.Playing());
  p.TogglePlay();  // play at the end starts over
  EXPECT_EQ(p.Position(), 0u);
  EXPECT_TRUE(p.Playing());
}

TEST(Player, SpeedIsClamped) {
  Player p;
  for (int k = 0; k < 20; ++k) p.Faster();
  EXPECT_EQ(p.Speed(), Player::kSpeeds.back());
  for (int k = 0; k < 20; ++k) p.Slower();
  EXPECT_EQ(p.Speed(), Player::kSpeeds.front());
}

TEST(Player, ListStepsGrowAndShrinkTheValuesAndUndo) {
  Player p;
  p.Load({{}, {{Op::Insert, 0, -1, 3, 0}, {Op::Insert, 1, -1, 5, 0}, {Op::Remove, 0, -1, 3, 0}}});
  p.ToEnd();
  EXPECT_EQ(p.Values(), (std::vector<int>{5}));
  EXPECT_EQ(p.Writes(), 3);
  p.Back();
  EXPECT_EQ(p.Values(), (std::vector<int>{3, 5}));
  p.ToStart();
  EXPECT_TRUE(p.Values().empty());
}

TEST(Player, TreeStepsMakeNodesAndLinkThemAndUndo) {
  Player p;  // 5 at the root, 8 on its right, then the root pointer moves to 8
  p.Load({{},
          {{Op::Grow, 0, -1, 5, 0}, {Op::Link, -1, 0, 0, -1}, {Op::Grow, 1, -1, 8, 0},
           {Op::Link, 0, 1, 1, -1}, {Op::Link, -1, 1, 0, 0}}});
  p.ToEnd();
  EXPECT_EQ(p.Root(), 1);
  EXPECT_EQ(p.Right(0), 1);
  EXPECT_EQ(p.Values(), (std::vector<int>{5, 8}));
  p.Back();
  EXPECT_EQ(p.Root(), 0);
  while (p.Back()) {}
  EXPECT_EQ(p.Root(), -1);
  EXPECT_TRUE(p.Values().empty());
}

TEST(Input, SameSeedSameArray) {
  for (int k = 0; k < 4; ++k) {
    const auto kind = static_cast<InputKind>(k);
    EXPECT_EQ(MakeInput(kind, 32, 9), MakeInput(kind, 32, 9));
  }
}

}  // namespace
}  // namespace algoviz
