#include <gtest/gtest.h>

#include "core/game.hpp"
#include "test_helpers.hpp"

// Positions are set up directly on a Board, then the move under test goes through Game::makeMove.

class GameCaptureTest : public ::testing::Test {
protected:
    Board board;
};

// B(0,9) W(1,9) W(2,9) → B plays (3,9): flanks the pair from the right.
TEST_F(GameCaptureTest, HorizontalCapture) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);

    auto result = game.makeMove({3, 9});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);
}

TEST_F(GameCaptureTest, VerticalCapture) {
    place(board, Player::BLACK, {{9, 0}});
    place(board, Player::WHITE, {{9, 1}, {9, 2}});
    Game game(board);

    auto result = game.makeMove({9, 3});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({9, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({9, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);
}

TEST_F(GameCaptureTest, DiagonalCapture_TopLeftBottomRight) {
    place(board, Player::BLACK, {{0, 0}});
    place(board, Player::WHITE, {{1, 1}, {2, 2}});
    Game game(board);

    auto result = game.makeMove({3, 3});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({1, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);
}

TEST_F(GameCaptureTest, DiagonalCapture_TopRightBottomLeft) {
    place(board, Player::BLACK, {{3, 0}});
    place(board, Player::WHITE, {{2, 1}, {1, 2}});
    Game game(board);

    auto result = game.makeMove({0, 3});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({2, 1}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({1, 2}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);
}

// One move flanks two pairs in two directions.
// Vertical: B(9,6) W(9,7) W(9,8). Horizontal: W(10,9) W(11,9) B(12,9). B plays (9,9).
TEST_F(GameCaptureTest, SimultaneousCaptureTwoDirections) {
    place(board, Player::BLACK, {{9, 6}, {12, 9}});
    place(board, Player::WHITE, {{9, 7}, {9, 8}, {10, 9}, {11, 9}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({9, 7}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({9, 8}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({10, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({11, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 4);
}

// Only pairs can be captured: flanking three stones does nothing.
TEST_F(GameCaptureTest, NoCaptureForThreeOpponentStones) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}, {3, 9}});
    Game game(board);

    auto result = game.makeMove({4, 9});

    EXPECT_TRUE(result.success());
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 0);
}

TEST_F(GameCaptureTest, NoCaptureForSingleOpponentStone) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}});
    Game game(board);

    auto result = game.makeMove({2, 9});

    EXPECT_TRUE(result.success());
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 0);
}

// Moving between two opponent stones is safe: a capture is never retroactive.
TEST_F(GameCaptureTest, MoveIntoFlankedPosition_IsSafe) {
    place(board, Player::WHITE, {{7, 9}, {9, 9}});
    Game game(board);

    auto result = game.makeMove({8, 9});

    EXPECT_TRUE(result.success());
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({8, 9}), Cell::BLACK);
}

// W(7,9) B(8,9): W plays (9,9). A single stone is not a pair, so B(8,9) survives.
TEST_F(GameCaptureTest, CaptureIsNotRetroactive) {
    place(board, Player::WHITE, {{7, 9}});
    place(board, Player::BLACK, {{8, 9}});
    Game game(board, Player::WHITE);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success());
    EXPECT_FALSE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({8, 9}), Cell::BLACK);
}

TEST_F(GameCaptureTest, BothPlayersCanCapture) {
    place(board, Player::BLACK, {{0, 9}, {1, 5}, {2, 5}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}, {0, 5}});
    Game game(board);

    game.makeMove({3, 9});  // B captures (1,9)(2,9)
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);

    auto result = game.makeMove({3, 5});  // W captures (1,5)(2,5)

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCaptures(Player::WHITE), 2);
}

// Reaching 10 captured stones (5 pairs) wins immediately.
TEST_F(GameCaptureTest, CaptureWinAt10Stones) {
    board.addCaptures(Player::BLACK, 8);
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);

    auto result = game.makeMove({3, 9});

    EXPECT_TRUE(result.success());
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 10);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_TRUE(game.getWinInfo()->byCaptureWin);
}

TEST_F(GameCaptureTest, WhiteCaptureWinAt10Stones) {
    board.addCaptures(Player::WHITE, 8);
    place(board, Player::WHITE, {{0, 9}});
    place(board, Player::BLACK, {{1, 9}, {2, 9}});
    Game game(board, Player::WHITE);

    auto result = game.makeMove({3, 9});

    EXPECT_TRUE(result.success());
    EXPECT_EQ(game.getStatus(), GameStatus::WHITE_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_TRUE(game.getWinInfo()->byCaptureWin);
}

// 8 captured stones are not enough: the threshold is 10.
TEST_F(GameCaptureTest, EightCaptures_NoWin) {
    board.addCaptures(Player::BLACK, 6);
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);

    game.makeMove({3, 9});

    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 8);
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}
