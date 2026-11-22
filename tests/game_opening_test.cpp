#include <gtest/gtest.h>

#include "core/game.hpp"

// Opening rules (subject bonus). Pro: Black's first stone on the centre, Black's second stone
// at least 3 intersections away from it; White and every later move are free.

namespace {

constexpr Position CENTER = Rules::BOARD_CENTER;

Game proGame() { return Game(Board{}, Player::BLACK, OpeningRule::PRO); }

}  // namespace

TEST(GameOpeningTest, Standard_FirstStoneAnywhere) {
    Game game;
    EXPECT_TRUE(game.makeMove({0, 0}).success());
}

TEST(GameOpeningTest, Pro_FirstStoneOnTheCentre) {
    Game game = proGame();

    EXPECT_EQ(game.makeMove({3, 3}).failReason, MoveFailReason::PRO_CENTER);
    EXPECT_TRUE(game.makeMove(CENTER).success());
}

TEST(GameOpeningTest, Pro_WhiteFirstStoneAnywhere) {
    Game game = proGame();
    game.makeMove(CENTER);

    EXPECT_TRUE(game.makeMove(CENTER.moved({1, 0})).success());
}

TEST(GameOpeningTest, Pro_SecondBlackStoneAwayFromTheCentre) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.makeMove({0, 0});

    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({1, 1}, 2)), MoveFailReason::PRO_TOO_CLOSE);
    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({0, -1}, 2)), MoveFailReason::PRO_TOO_CLOSE);
    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({1, 0}, 3)), MoveFailReason::NONE);
    EXPECT_TRUE(game.makeMove(CENTER.moved({-1, 1}, 3)).success());
}

TEST(GameOpeningTest, Pro_FreeAfterTheOpening) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.makeMove({0, 0});
    game.makeMove(CENTER.moved({1, 0}, 3));

    EXPECT_TRUE(game.makeMove(CENTER.moved({0, 1})).success());
    EXPECT_TRUE(game.makeMove(CENTER.moved({1, 1})).success());
}

TEST(GameOpeningTest, Pro_UndoBringsTheRestrictionBack) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.undoMove();

    EXPECT_EQ(game.checkMoveValidity({3, 3}), MoveFailReason::PRO_CENTER);
}

TEST(GameOpeningTest, FindLegalMoveNear_RespectsTheOpening) {
    Game game = proGame();
    EXPECT_EQ(game.findLegalMoveNear({0, 0}), CENTER);

    game.makeMove(CENTER);
    game.makeMove({0, 0});
    const std::optional<Position> move = game.findLegalMoveNear(CENTER);

    ASSERT_TRUE(move.has_value());
    EXPECT_EQ(std::max(std::abs(move->x - CENTER.x), std::abs(move->y - CENTER.y)), Rules::PRO_MIN_DISTANCE);
}
