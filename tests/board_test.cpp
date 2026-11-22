#include "core/board.hpp"

#include <gtest/gtest.h>

class BoardTest : public ::testing::Test {
protected:
    Board board;
};

TEST_F(BoardTest, InitialBoardIsEmpty) {
    for (int y = 0; y < Gomoku::BOARD_SIZE; ++y)
        for (int x = 0; x < Gomoku::BOARD_SIZE; ++x) EXPECT_EQ(board.getCell({x, y}), Cell::EMPTY);
    EXPECT_EQ(board.getStoneCount(), 0);
    EXPECT_EQ(board.getCaptures(Player::BLACK), 0);
    EXPECT_EQ(board.getCaptures(Player::WHITE), 0);
}

TEST_F(BoardTest, SetCellPlacesStone) {
    board.setCell({9, 9}, Cell::BLACK);
    board.setCell({0, 18}, Cell::WHITE);
    EXPECT_EQ(board.getCell({9, 9}), Cell::BLACK);
    EXPECT_EQ(board.getCell({0, 18}), Cell::WHITE);
    EXPECT_EQ(board.getStoneCount(), 2);
}

TEST_F(BoardTest, SetCellEmptyRemovesStone) {
    board.setCell({9, 9}, Cell::BLACK);
    board.setCell({9, 9}, Cell::EMPTY);
    EXPECT_EQ(board.getCell({9, 9}), Cell::EMPTY);
    EXPECT_EQ(board.getStoneCount(), 0);
}

TEST_F(BoardTest, ReplacingAStoneKeepsTheCount) {
    board.setCell({9, 9}, Cell::BLACK);
    board.setCell({9, 9}, Cell::WHITE);
    EXPECT_EQ(board.getCell({9, 9}), Cell::WHITE);
    EXPECT_EQ(board.getStoneCount(), 1);
}

TEST_F(BoardTest, GetCellOutOfBoundsIsEmpty) {
    EXPECT_EQ(board.getCell({-1, 0}), Cell::EMPTY);
    EXPECT_EQ(board.getCell({0, -1}), Cell::EMPTY);
    EXPECT_EQ(board.getCell({Gomoku::BOARD_SIZE, 0}), Cell::EMPTY);
    EXPECT_EQ(board.getCell({0, Gomoku::BOARD_SIZE}), Cell::EMPTY);
}

TEST_F(BoardTest, AddCapturesPerPlayer) {
    board.addCaptures(Player::BLACK, 2);
    board.addCaptures(Player::BLACK, 2);
    board.addCaptures(Player::WHITE, 6);
    EXPECT_EQ(board.getCaptures(Player::BLACK), 4);
    EXPECT_EQ(board.getCaptures(Player::WHITE), 6);
}

TEST_F(BoardTest, NegativeCapturesUndo) {
    board.addCaptures(Player::WHITE, 4);
    board.addCaptures(Player::WHITE, -2);
    EXPECT_EQ(board.getCaptures(Player::WHITE), 2);
}

TEST_F(BoardTest, IsFull) {
    EXPECT_FALSE(board.isFull());
    for (int y = 0; y < Gomoku::BOARD_SIZE; ++y)
        for (int x = 0; x < Gomoku::BOARD_SIZE; ++x) board.setCell({x, y}, Cell::BLACK);
    EXPECT_TRUE(board.isFull());
    board.setCell({3, 3}, Cell::EMPTY);
    EXPECT_FALSE(board.isFull());
}

TEST(PositionTest, IsValid) {
    EXPECT_TRUE((Position{0, 0}.isValid()));
    EXPECT_TRUE((Position{18, 18}.isValid()));
    EXPECT_FALSE((Position{-1, 5}.isValid()));
    EXPECT_FALSE((Position{5, 19}.isValid()));
}

TEST(PositionTest, Moved) {
    const Position p{5, 5};
    EXPECT_EQ(p.moved({1, 0}), (Position{6, 5}));
    EXPECT_EQ(p.moved({1, -1}, 3), (Position{8, 2}));
    EXPECT_EQ(p.moved({0, 1}, -2), (Position{5, 3}));
}

TEST(PlayerTest, Opponent) {
    EXPECT_EQ(opponent(Player::BLACK), Player::WHITE);
    EXPECT_EQ(opponent(Player::WHITE), Player::BLACK);
}
