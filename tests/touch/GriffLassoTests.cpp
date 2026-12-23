// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. Source-available; see LICENSE.
// Griff Enhanced's lasso (moho/ui/GriffLasso.h): which lines are one, and what they go around.

#include <cmath>
#include <numbers>
#include <vector>
#include <gtest/gtest.h>

#include "moho/ui/GriffLasso.h"

namespace
{
  using moho::griff::lasso::Line;

  constexpr float kLeast = 30;

  /// A part of a circle's line, from its right-most place on, clockwise on the screen or the other way.
  [[nodiscard]] Line Arc(
    const float part,
    const float turn = 1,
    const float radius = 100
  )
  {
    Line line(kLeast);
    const int steps = static_cast<int>(64 * part);
    for (int at = 0; at <= steps; ++at) {
      const float angle = turn * 2 * std::numbers::pi_v<float> * static_cast<float>(at) / 64;
      line.Add(500 + (radius * std::cos(angle)), 400 + (radius * std::sin(angle)));
    }
    return line;
  }

  [[nodiscard]] Line Through(
    const std::vector<moho::griff::lasso::Point>& corners
  )
  {
    // As a finger draws them, a place every few pixels.
    Line line(kLeast);
    for (std::size_t at = 0; at + 1 < corners.size(); ++at) {
      for (int step = 0; step < 20; ++step) {
        const float part = static_cast<float>(step) / 20;
        line.Add(
          corners[at].x + (part * (corners[at + 1].x - corners[at].x)),
          corners[at].y + (part * (corners[at + 1].y - corners[at].y))
        );
      }
    }
    line.Add(corners.back().x, corners.back().y);
    return line;
  }
} // namespace

TEST(
  GriffLasso,
  ALineThatComesBackAroundUnitsIsOne
)
{
  EXPECT_FALSE(Arc(0.25f).Loops());
  EXPECT_FALSE(Arc(0.5f).Loops()) << "half a circle is still far from its start";
  EXPECT_TRUE(Arc(0.8f).Loops()) << "the finger need not close it";
  EXPECT_TRUE(Arc(1).Loops());
  EXPECT_TRUE(Arc(1, -1).Loops()) << "the other way round";
  EXPECT_TRUE(Arc(2).Loops()) << "twice around";
  // Around a row of units: flat, and at an angle.
  EXPECT_TRUE(Through({{100, 100}, {600, 100}, {600, 160}, {100, 160}, {100, 110}}).Loops());
  EXPECT_TRUE(Through({{100, 100}, {500, 500}, {460, 560}, {60, 160}, {90, 110}}).Loops());
}

// What a finger does that draws a box: straight, around a corner, and back to make it smaller.
TEST(
  GriffLasso,
  ABoxsDragIsNone
)
{
  EXPECT_FALSE(Through({{100, 100}, {500, 400}}).Loops());
  EXPECT_FALSE(Through({{100, 100}, {500, 100}, {500, 400}}).Loops());
  EXPECT_FALSE(Through({{100, 100}, {500, 400}, {220, 190}}).Loops());
  EXPECT_FALSE(Through({{100, 100}, {500, 400}, {480, 420}, {180, 200}}).Loops()) << "back beside its way";
  // A lasso that goes on to somewhere else is a box again.
  EXPECT_FALSE(Through({{100, 100}, {300, 100}, {300, 300}, {100, 300}, {100, 120}, {900, 700}}).Loops());
  // A finger's wobble, however long, and a press.
  EXPECT_FALSE(Arc(1, 1, 25).Loops());
  EXPECT_FALSE(Arc(5, 1, 25).Loops());
  EXPECT_FALSE(Line(kLeast).Loops());
  Line press(kLeast);
  press.Add(100, 100);
  press.Add(100, 100);
  EXPECT_FALSE(press.Loops());
  EXPECT_EQ(press.Points().size(), 1u);
}

TEST(
  GriffLasso,
  ItHoldsWhatItsClosedLineGoesAround
)
{
  for (const float turn : {1.0f, -1.0f}) {
    const Line circle = Arc(0.8f, turn);
    EXPECT_TRUE(circle.GoesAround(500, 400));
    EXPECT_TRUE(circle.GoesAround(420, 400));
    EXPECT_FALSE(circle.GoesAround(380, 400));
    // In its bounds' corner, where a box would take it.
    EXPECT_FALSE(circle.GoesAround(425, 325));
    EXPECT_FALSE(circle.GoesAround(500, 600));
  }
  EXPECT_TRUE(Arc(2).GoesAround(500, 400)) << "twice around is around";
  // A bay the finger left out.
  const Line bay = Through({{100, 100}, {500, 100}, {500, 500}, {300, 200}, {100, 500}, {100, 110}});
  EXPECT_TRUE(bay.Loops());
  EXPECT_TRUE(bay.GoesAround(130, 300));
  EXPECT_TRUE(bay.GoesAround(470, 300));
  EXPECT_FALSE(bay.GoesAround(300, 400));
  EXPECT_EQ(bay.Box().left, 100);
  EXPECT_EQ(bay.Box().top, 100);
  EXPECT_EQ(bay.Box().right, 500);
  EXPECT_EQ(bay.Box().bottom, 500);
}
