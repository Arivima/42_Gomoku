#include <gtest/gtest.h>

#include "core/game.hpp"
#include "test_helpers.hpp"

// Four stones are set up on the board, the fifth goes through Game::makeMove.
// No opponent stone can capture anything here, so every five wins immediately.

class GameWinTest : public ::testing::Test {
protected:
    Board board;
};

TEST_F(GameWinTest, HorizontalWin) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
    EXPECT_FALSE(result.endgameCaptureActive);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getWinInfo()->winner, Player::BLACK);
    EXPECT_FALSE(game.getWinInfo()->byCaptureWin);
}

TEST_F(GameWinTest, VerticalWin) {
    place(board, Player::BLACK, {{9, 5}, {9, 6}, {9, 7}, {9, 8}});
    Game game(board);

    game.makeMove({9, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, DiagonalWin_TopLeftBottomRight) {
    place(board, Player::BLACK, {{5, 5}, {6, 6}, {7, 7}, {8, 8}});
    Game game(board);

    game.makeMove({9, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, DiagonalWin_TopRightBottomLeft) {
    place(board, Player::BLACK, {{9, 5}, {8, 6}, {7, 7}, {6, 8}});
    Game game(board);

    game.makeMove({5, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

// The win condition is five OR MORE.
TEST_F(GameWinTest, SixInARow_StillWins) {
    place(board, Player::BLACK, {{4, 9}, {5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);

    game.makeMove({9, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    EXPECT_EQ(game.getWinInfo()->stones.size(), 6u);
}

TEST_F(GameWinTest, FourInARow_NoWin) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}});
    Game game(board);

    game.makeMove({8, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_FALSE(game.getWinInfo().has_value());
}

TEST_F(GameWinTest, WinNearBoardEdge_TopRow) {
    place(board, Player::BLACK, {{0, 0}, {1, 0}, {2, 0}, {3, 0}});
    Game game(board);

    game.makeMove({4, 0});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, WinNearBoardEdge_RightColumn) {
    place(board, Player::BLACK, {{18, 0}, {18, 1}, {18, 2}, {18, 3}});
    Game game(board);

    game.makeMove({18, 4});

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, WhiteWins_HorizontalWin) {
    place(board, Player::WHITE, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board, Player::WHITE);

    game.makeMove({9, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::WHITE_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getWinInfo()->winner, Player::WHITE);
}

TEST_F(GameWinTest, WinInfo_StoresTheWinningLine) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);

    game.makeMove({9, 9});

    ASSERT_TRUE(game.getWinInfo().has_value());
    const auto& stones = game.getWinInfo()->stones;
    ASSERT_EQ(stones.size(), 5u);
    for (const auto& s : stones) EXPECT_EQ(s.y, 9);
}

TEST_F(GameWinTest, NoMoveAfterGameOver) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);
    game.makeMove({9, 9});

    auto result = game.makeMove({0, 0});

    EXPECT_FALSE(result.success());
    EXPECT_EQ(result.failReason, MoveFailReason::GAME_OVER);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameWinTest, GapInRun_NoWin) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {8, 9}, {9, 9}});  // gap at (7,9)
    Game game(board);

    game.makeMove({10, 9});

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}
