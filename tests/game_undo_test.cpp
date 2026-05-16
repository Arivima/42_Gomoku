#include <gtest/gtest.h>

#include "core/game.hpp"

class GameUndoTest : public ::testing::Test {
protected:
    Game game;
};

// After a successful move, undoMove removes the stone, restores the current player,
// and decrements the move count.
TEST_F(GameUndoTest, UndoPlacement) {
    game.makeMove({9, 9});  // B plays

    bool undone = game.undoMove();

    EXPECT_TRUE(undone);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);  // back to B's turn
    EXPECT_EQ(game.getBoard().getMoveCount(), 0);
}

// After two moves, undoMove restores both the stone and the player one step at a time.
TEST_F(GameUndoTest, UndoTwoMoves) {
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W

    game.undoMove();  // undo W

    EXPECT_EQ(game.getBoard().getCell({9, 0}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::WHITE);

    game.undoMove();  // undo B

    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(game.getBoard().getMoveCount(), 0);
}

// undoMove restores captured stones and reverts the capture counter.
TEST_F(GameUndoTest, UndoCapture) {
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);

    game.makeMove({3, 9});  // B captures (1,9)(2,9)

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::EMPTY);

    game.undoMove();

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 0);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({3, 9}), Cell::EMPTY);
}

// Undoing the winning move resets the game status to PLAYING and clears winInfo.
TEST_F(GameUndoTest, UndoAfterWin) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.makeMove({9, 9});  // B wins

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);

    game.undoMove();

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_FALSE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);
}

// Undoing a capture win restores the capture count and game status.
TEST_F(GameUndoTest, UndoAfterCaptureWin) {
    game.getBoard().setCaptures(Player::BLACK, 8);
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);

    game.makeMove({3, 9});  // B captures → 10 → BLACK_WINS

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);

    game.undoMove();

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_EQ(game.getBoard().getBlackCaptures(), 8);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({3, 9}), Cell::EMPTY);
}

// N moves → undo N → redo N produces the same board state.
TEST_F(GameUndoTest, UndoRedoRoundTrip) {
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W
    game.makeMove({8, 8});  // B

    EXPECT_TRUE(game.undoMove());
    EXPECT_TRUE(game.undoMove());
    EXPECT_TRUE(game.undoMove());

    EXPECT_EQ(game.getBoard().getMoveCount(), 0);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::BLACK);

    EXPECT_TRUE(game.redoMove());
    EXPECT_TRUE(game.redoMove());
    EXPECT_TRUE(game.redoMove());

    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::BLACK);
    EXPECT_EQ(game.getBoard().getCell({9, 0}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({8, 8}), Cell::BLACK);
    EXPECT_EQ(game.getBoard().getCurrentPlayer(), Player::WHITE);
}

// After undoing, making a NEW move clears the redo stack.
TEST_F(GameUndoTest, RedoClearedAfterNewMove) {
    game.makeMove({9, 9});  // B
    game.undoMove();        // undo B — redo stack has one entry

    game.makeMove({5, 5});  // B plays a different move → redo stack cleared

    EXPECT_FALSE(game.redoMove());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);  // original move gone
    EXPECT_EQ(game.getBoard().getCell({5, 5}), Cell::BLACK);
}

// undoMove on an empty undo stack returns false and does not crash.
TEST_F(GameUndoTest, UndoOnEmptyStack) {
    EXPECT_FALSE(game.undoMove());
    EXPECT_EQ(game.getBoard().getMoveCount(), 0);
}

// redoMove on an empty redo stack returns false and does not crash.
TEST_F(GameUndoTest, RedoOnEmptyStack) {
    game.makeMove({9, 9});
    EXPECT_FALSE(game.redoMove());  // nothing in redo stack yet
}

// Redo after a full undo sequence restores captures correctly.
TEST_F(GameUndoTest, RedoRestoresCaptures) {
    game.getBoard().placeStone({0, 9}, Player::BLACK);
    game.getBoard().placeStone({1, 9}, Player::WHITE);
    game.getBoard().placeStone({2, 9}, Player::WHITE);

    game.makeMove({3, 9});  // B captures 2 → blackCaptures=2
    game.undoMove();        // reverts: blackCaptures=0

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 0);

    game.redoMove();  // re-applies the capture

    EXPECT_EQ(game.getBoard().getBlackCaptures(), 2);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::EMPTY);
}

// Redo after winning move restores the game-over state.
TEST_F(GameUndoTest, RedoRestoresWin) {
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.makeMove({9, 9});  // B wins

    game.undoMove();
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);

    game.redoMove();
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    EXPECT_TRUE(game.getWinInfo().has_value());
}
