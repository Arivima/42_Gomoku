#include <gtest/gtest.h>

#include "core/game.hpp"
#include "test_helpers.hpp"

class GameValidityTest : public ::testing::Test {
protected:
    Game game;
};

// --- makeMove rejections ---

TEST_F(GameValidityTest, OutOfBounds) {
    for (Position pos : {Position{-1, 9}, Position{9, -1}, Position{19, 9}, Position{9, 19}}) {
        auto r = game.makeMove(pos);
        EXPECT_FALSE(r.success());
        EXPECT_EQ(r.failReason, MoveFailReason::OUT_OF_BOUNDS);
    }
    EXPECT_EQ(game.getStatus(), GameStatus::PLAYING);
}

TEST_F(GameValidityTest, Occupied_SameCell) {
    game.makeMove({9, 9});  // B
    game.makeMove({9, 0});  // W

    auto r = game.makeMove({9, 9});

    EXPECT_FALSE(r.success());
    EXPECT_EQ(r.failReason, MoveFailReason::OCCUPIED);
}

TEST_F(GameValidityTest, LegalMove_EmptyBoard) {
    auto r = game.makeMove({9, 9});

    EXPECT_TRUE(r.success());
    EXPECT_EQ(r.failReason, MoveFailReason::NONE);
    EXPECT_EQ(game.getBoard().getCell({9, 9}), Cell::BLACK);
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
}

TEST_F(GameValidityTest, FailedMove_ChangesNothing) {
    game.makeMove({-1, 0});
    EXPECT_EQ(game.getCurrentPlayer(), Player::BLACK);
    EXPECT_TRUE(game.getMoveHistory().empty());

    game.makeMove({9, 9});
    game.makeMove({9, 9});  // occupied
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
    EXPECT_EQ(game.getMoveHistory().size(), 1u);
}

// --- checkMoveValidity (read-only query) ---

TEST_F(GameValidityTest, CheckValidity_OutOfBounds) {
    EXPECT_EQ(game.checkMoveValidity({-1, 9}), MoveFailReason::OUT_OF_BOUNDS);
    EXPECT_EQ(game.checkMoveValidity({9, 19}), MoveFailReason::OUT_OF_BOUNDS);
}

TEST_F(GameValidityTest, CheckValidity_Occupied) {
    game.makeMove({9, 9});
    EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::OCCUPIED);
}

TEST_F(GameValidityTest, CheckValidity_DoubleThree) {
    Board board;
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});
    Game setup(board);

    EXPECT_EQ(setup.checkMoveValidity({9, 9}), MoveFailReason::DOUBLE_THREE);
    EXPECT_EQ(setup.getBoard().getCell({9, 9}), Cell::EMPTY);
}

TEST_F(GameValidityTest, CheckValidity_Legal) { EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::NONE); }

TEST_F(GameValidityTest, CheckValidity_GameOver) {
    Board board;
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    Game finished(board);
    finished.makeMove({9, 9});

    EXPECT_EQ(finished.checkMoveValidity({0, 0}), MoveFailReason::GAME_OVER);
}
