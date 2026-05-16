#include <gtest/gtest.h>

#include "core/game.hpp"

// Use getBoard().placeStone() to set up 4 stones directly, then makeMove() for the 5th.
// All tests use BLACK unless noted; WHITE tests use switchPlayer() to set up the turn.

class GameWinTest : public ::testing::Test {
protected:
    Game game;
};

TEST_F(GameWinTest, HorizontalWin) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getWinInfo()->winner, Player::BLACK);
    EXPECT_FALSE(game.getWinInfo()->byCaptureWin);
}

TEST_F(GameWinTest, VerticalWin) {
    game.getBoard().placeStone({9, 5}, Player::BLACK);
    game.getBoard().placeStone({9, 6}, Player::BLACK);
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, DiagonalWin_TopLeftBottomRight) {
    game.getBoard().placeStone({5, 5}, Player::BLACK);
    game.getBoard().placeStone({6, 6}, Player::BLACK);
    game.getBoard().placeStone({7, 7}, Player::BLACK);
    game.getBoard().placeStone({8, 8}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, DiagonalWin_TopRightBottomLeft) {
    game.getBoard().placeStone({9, 5}, Player::BLACK);
    game.getBoard().placeStone({8, 6}, Player::BLACK);
    game.getBoard().placeStone({7, 7}, Player::BLACK);
    game.getBoard().placeStone({6, 8}, Player::BLACK);

    auto result = game.makeMove({5, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// 6 in a row wins (win condition is 5 OR MORE, not exactly 5).
TEST_F(GameWinTest, SixInARow_StillWins) {
    game.getBoard().placeStone({4, 9}, Player::BLACK);
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// Exactly 4 in a row is NOT a win.
TEST_F(GameWinTest, FourInARow_NoWin) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);

    auto result = game.makeMove({8, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_FALSE(game.getWinInfo().has_value());
}

// Win with alignment at row 0 (board edge).
TEST_F(GameWinTest, WinNearBoardEdge_TopRow) {
    game.getBoard().placeStone({0, 0}, Player::BLACK);
    game.getBoard().placeStone({1, 0}, Player::BLACK);
    game.getBoard().placeStone({2, 0}, Player::BLACK);
    game.getBoard().placeStone({3, 0}, Player::BLACK);

    auto result = game.makeMove({4, 0});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// Win with alignment at column 18 (rightmost column).
TEST_F(GameWinTest, WinNearBoardEdge_RightColumn) {
    game.getBoard().placeStone({18, 0}, Player::BLACK);
    game.getBoard().placeStone({18, 1}, Player::BLACK);
    game.getBoard().placeStone({18, 2}, Player::BLACK);
    game.getBoard().placeStone({18, 3}, Player::BLACK);

    auto result = game.makeMove({18, 4});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// White can also win.
TEST_F(GameWinTest, WhiteWins_HorizontalWin) {
    game.getBoard().placeStone({5, 9}, Player::WHITE);
    game.getBoard().placeStone({6, 9}, Player::WHITE);
    game.getBoard().placeStone({7, 9}, Player::WHITE);
    game.getBoard().placeStone({8, 9}, Player::WHITE);
    game.getBoard().switchPlayer();  // make it W's turn

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::WHITE_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getWinInfo()->winner, Player::WHITE);
}

// WinInfo stores the winning stones with the correct positions.
TEST_F(GameWinTest, WinInfo_StoresCorrectPositions) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.makeMove({9, 9});

    ASSERT_TRUE(game.getWinInfo().has_value());
    const auto& stones = game.getWinInfo()->stones;
    ASSERT_EQ(stones.size(), 5u);
    for (const auto& s : stones) EXPECT_EQ(s.y, 9);
}

// No move is accepted after the game is over.
TEST_F(GameWinTest, NoMoveAfterGameOver) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.makeMove({9, 9});  // B wins

    auto result = game.makeMove({0, 0});
    EXPECT_FALSE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// A gap in what looks like a run is not a win.
TEST_F(GameWinTest, GapInRun_NoWin) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    // gap at (7,9)
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({9, 9}, Player::BLACK);

    auto result = game.makeMove({10, 9});  // 4 consecutive, not 5

    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}
