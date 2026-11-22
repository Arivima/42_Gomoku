#include "core/game.hpp"

#include <gtest/gtest.h>

#include "test_helpers.hpp"

// Endgame capture rule (subject):
//  - a five wins only if the opponent cannot break it by capturing a pair;
//  - if the opponent already has 8 captured stones and can capture one more pair, they win by capture.
// When either is possible, the opponent gets exactly one turn to do it.

class GameEndgameTest : public ::testing::Test {
protected:
    Board board;

    // Black has (5,9)..(8,9) and plays (9,9) for five. B(7,10) forms a vertical pair with
    // B(7,9) flanked by W(7,8): White can play (7,11) to capture it and break the five.
    void setUpBreakableFive() {
        place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {7, 10}});
        place(board, Player::WHITE, {{7, 8}});
    }
};

TEST_F(GameEndgameTest, FullBoard_Draw) {
    for (int y = 0; y < Gomoku::BOARD_SIZE; ++y)
        for (int x = 0; x < Gomoku::BOARD_SIZE; ++x)
            if (x != 0 || y != 0) board.setCell({x, y}, Cell::WHITE);
    Game game(board);

    auto result = game.makeMove({0, 0});

    EXPECT_TRUE(result.success());
    EXPECT_EQ(game.getStatus(), GameStatus::DRAW);
}

TEST_F(GameEndgameTest, BreakableFive_GivesOpponentOneTurn) {
    setUpBreakableFive();
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.endgameCaptureActive);
    EXPECT_TRUE(game.isEndgamePending());
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
}

TEST_F(GameEndgameTest, OpponentBreaksFive_GameContinues) {
    setUpBreakableFive();
    Game game(board);
    game.makeMove({9, 9});

    auto result = game.makeMove({7, 11});  // W captures (7,10)(7,9)

    EXPECT_TRUE(result.captureOccurred);
    EXPECT_FALSE(game.isEndgamePending());
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_EQ(game.getBoard().getCell({7, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
}

TEST_F(GameEndgameTest, OpponentDoesNotBreak_AlignerWins) {
    setUpBreakableFive();
    Game game(board);
    game.makeMove({9, 9});

    game.makeMove({0, 0});  // W plays elsewhere

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getWinInfo()->stones.size(), 5u);
}

// White already has 8 captured stones: any capture makes 10, even one that leaves the five intact.
TEST_F(GameEndgameTest, OpponentWithEightCaptures_WinsByCapture) {
    board.addCaptures(Player::WHITE, 8);
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {2, 2}, {3, 2}});
    place(board, Player::WHITE, {{1, 2}});
    Game game(board);

    auto aligned = game.makeMove({9, 9});
    EXPECT_TRUE(aligned.endgameCaptureActive);

    game.makeMove({4, 2});  // W captures (2,2)(3,2) → 10

    EXPECT_EQ(game.getStatus(), GameStatus::WHITE_WINS);
    ASSERT_TRUE(game.getWinInfo().has_value());
    EXPECT_TRUE(game.getWinInfo()->byCaptureWin);
}

// A five with no possible answer wins at once.
TEST_F(GameEndgameTest, UnbreakableFive_WinsImmediately) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    place(board, Player::WHITE, {{0, 0}, {18, 18}});
    Game game(board);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.endgameCaptureActive);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}

TEST_F(GameEndgameTest, UndoRestoresPendingState) {
    setUpBreakableFive();
    Game game(board);
    game.makeMove({9, 9});
    game.makeMove({7, 11});

    game.undoMove();  // back to White's answer turn
    EXPECT_TRUE(game.isEndgamePending());
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
    EXPECT_EQ(game.getBoard().getCell({7, 9}), Cell::BLACK);

    game.undoMove();  // before the five
    EXPECT_FALSE(game.isEndgamePending());
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);

    game.redoMove();
    game.redoMove();
    EXPECT_FALSE(game.isEndgamePending());
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(game.getBoard().getCell({7, 9}), Cell::EMPTY);
}
