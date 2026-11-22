#include <gtest/gtest.h>

#include "core/game.hpp"
#include "test_helpers.hpp"

class GameUndoTest : public ::testing::Test {
protected:
    Board board;
};

TEST_F(GameUndoTest, UndoPlacement) {
    Game game;
    game.makeMove({9, 9});

    EXPECT_TRUE(game.undoMove());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
    EXPECT_TRUE(game.getMoveHistory().empty());
}

TEST_F(GameUndoTest, UndoTwoMoves) {
    Game game;
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W

    game.undoMove();
    EXPECT_EQ(game.getBoard().getCell({9, 0}), Cell::EMPTY);
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);

    game.undoMove();
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(game.getBoard().getStoneCount(), 0);
}

TEST_F(GameUndoTest, UndoCapture) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);
    game.makeMove({3, 9});
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);

    game.undoMove();

    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 0);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({3, 9}), Cell::EMPTY);
}

TEST_F(GameUndoTest, UndoAfterWin) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);
    game.makeMove({9, 9});
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);

    game.undoMove();

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_FALSE(game.getWinInfo().has_value());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
}

TEST_F(GameUndoTest, UndoAfterCaptureWin) {
    board.addCaptures(Player::BLACK, 8);
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);
    game.makeMove({3, 9});
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);

    game.undoMove();

    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 8);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({3, 9}), Cell::EMPTY);
}

TEST_F(GameUndoTest, UndoRedoRoundTrip) {
    Game game;
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W
    game.makeMove({8, 8});  // B

    EXPECT_TRUE(game.undoMove());
    EXPECT_TRUE(game.undoMove());
    EXPECT_TRUE(game.undoMove());
    EXPECT_EQ(game.getBoard().getStoneCount(), 0);
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);

    EXPECT_TRUE(game.redoMove());
    EXPECT_TRUE(game.redoMove());
    EXPECT_TRUE(game.redoMove());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::BLACK);
    EXPECT_EQ(game.getBoard().getCell({9, 0}), Cell::WHITE);
    EXPECT_EQ(game.getBoard().getCell({8, 8}), Cell::BLACK);
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
}

TEST_F(GameUndoTest, RedoKeepsOriginalTimestamp) {
    Game game;
    game.makeMove({9, 9});
    const Timestamp played = game.getMoveHistory().back().timestamp;

    game.undoMove();
    game.redoMove();

    EXPECT_EQ(game.getMoveHistory().back().timestamp, played);
}

TEST_F(GameUndoTest, RedoClearedAfterNewMove) {
    Game game;
    game.makeMove({9, 9});
    game.undoMove();

    game.makeMove({5, 5});

    EXPECT_FALSE(game.redoMove());
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({5, 5}), Cell::BLACK);
}

TEST_F(GameUndoTest, UndoOnEmptyHistory) {
    Game game;
    EXPECT_FALSE(game.undoMove());
    EXPECT_EQ(game.getBoard().getStoneCount(), 0);
}

TEST_F(GameUndoTest, RedoOnEmptyStack) {
    Game game;
    game.makeMove({9, 9});
    EXPECT_FALSE(game.redoMove());
}

TEST_F(GameUndoTest, RedoRestoresCaptures) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});
    Game game(board);
    game.makeMove({3, 9});
    game.undoMove();
    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 0);

    game.redoMove();

    EXPECT_EQ(game.getBoard().getCaptures(Player::BLACK), 2);
    EXPECT_EQ(game.getBoard().getCell({1, 9}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({2, 9}), Cell::EMPTY);
}

TEST_F(GameUndoTest, RedoRestoresWin) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game game(board);
    game.makeMove({9, 9});
    game.undoMove();
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);

    game.redoMove();

    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
    EXPECT_TRUE(game.getWinInfo().has_value());
}
