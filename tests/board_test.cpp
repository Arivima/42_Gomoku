#include "core/board.hpp"

#include <gtest/gtest.h>

class BoardTest : public ::testing::Test {
protected:
    GomokuBoard board;
};

TEST_F(BoardTest, InitialBoardIsEmpty) {
    for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y) {
        for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x) {
            EXPECT_EQ(board.getCell(x, y), Cell::EMPTY) << "Cell (" << x << "," << y << ") should be empty";
        }
    }
}

TEST_F(BoardTest, InitialState) {
    EXPECT_EQ(board.getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(board.getBlackCaptures(), 0);
    EXPECT_EQ(board.getWhiteCaptures(), 0);
    EXPECT_EQ(board.getMoveCount(), 0);
    EXPECT_FALSE(board.isFull());
}

TEST_F(BoardTest, PlaceStoneBlack) {
    EXPECT_TRUE(board.placeStone(9, 9, Player::BLACK));
    EXPECT_EQ(board.getCell(9, 9), Cell::BLACK);
    EXPECT_EQ(board.getMoveCount(), 1);
}

TEST_F(BoardTest, PlaceStoneWhite) {
    board.placeStone(9, 9, Player::BLACK);
    EXPECT_TRUE(board.placeStone(9, 10, Player::WHITE));
    EXPECT_EQ(board.getCell(9, 10), Cell::WHITE);
    EXPECT_EQ(board.getMoveCount(), 2);
}

TEST_F(BoardTest, CannotPlaceOnOccupiedCell) {
    board.placeStone(9, 9, Player::BLACK);
    EXPECT_FALSE(board.placeStone(9, 9, Player::WHITE));
    EXPECT_EQ(board.getMoveCount(), 1);
}

TEST_F(BoardTest, CannotPlaceOutsideBoard) {
    EXPECT_FALSE(board.placeStone(-1, 9, Player::BLACK));
    EXPECT_FALSE(board.placeStone(9, -1, Player::BLACK));
    EXPECT_FALSE(board.placeStone(19, 9, Player::BLACK));
    EXPECT_FALSE(board.placeStone(9, 19, Player::BLACK));
    EXPECT_EQ(board.getMoveCount(), 0);
}

TEST_F(BoardTest, PlaceStoneViaPosition) {
    Position pos{9, 9};
    EXPECT_TRUE(board.placeStone(pos, Player::BLACK));
    EXPECT_EQ(board.getCell(pos), Cell::BLACK);
}

TEST_F(BoardTest, RemoveStone) {
    board.placeStone(9, 9, Player::BLACK);
    EXPECT_TRUE(board.removeStone(9, 9));
    EXPECT_EQ(board.getCell(9, 9), Cell::EMPTY);
    EXPECT_EQ(board.getMoveCount(), 0);
}

TEST_F(BoardTest, CannotRemoveEmptyCell) {
    EXPECT_FALSE(board.removeStone(9, 9));
    EXPECT_EQ(board.getMoveCount(), 0);
}

TEST_F(BoardTest, ClearBoard) {
    board.placeStone(9, 9, Player::BLACK);
    board.placeStone(9, 10, Player::WHITE);
    board.addCapture(Player::BLACK, 3);

    board.clear();

    EXPECT_EQ(board.getCell(9, 9), Cell::EMPTY);
    EXPECT_EQ(board.getCell(9, 10), Cell::EMPTY);
    EXPECT_EQ(board.getCurrentPlayer(), Player::BLACK);
    EXPECT_EQ(board.getBlackCaptures(), 0);
    EXPECT_EQ(board.getMoveCount(), 0);
}

TEST_F(BoardTest, SwitchPlayer) {
    EXPECT_EQ(board.getCurrentPlayer(), Player::BLACK);
    board.switchPlayer();
    EXPECT_EQ(board.getCurrentPlayer(), Player::WHITE);
    board.switchPlayer();
    EXPECT_EQ(board.getCurrentPlayer(), Player::BLACK);
}

TEST_F(BoardTest, AddCaptures) {
    board.addCapture(Player::BLACK, 3);
    EXPECT_EQ(board.getBlackCaptures(), 3);
    board.addCapture(Player::BLACK, 2);
    EXPECT_EQ(board.getBlackCaptures(), 5);
}

TEST_F(BoardTest, SetCaptures) {
    board.addCapture(Player::BLACK, 10);
    board.setCaptures(Player::BLACK, 5);
    EXPECT_EQ(board.getBlackCaptures(), 5);
}

TEST_F(BoardTest, IsFull) {
    GomokuBoard smallBoard;
    for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y) {
        for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x) {
            Player p = ((x + y) % 2 == 0) ? Player::BLACK : Player::WHITE;
            smallBoard.placeStone(x, y, p);
        }
    }
    EXPECT_TRUE(smallBoard.isFull());
}

TEST_F(BoardTest, GetCellOutOfBounds) {
    EXPECT_EQ(board.getCell(-1, 9), Cell::EMPTY);
    EXPECT_EQ(board.getCell(9, -1), Cell::EMPTY);
    EXPECT_EQ(board.getCell(19, 9), Cell::EMPTY);
    EXPECT_EQ(board.getCell(9, 19), Cell::EMPTY);
}

// addCapture for WHITE (only BLACK was exercised in AddCaptures).
TEST_F(BoardTest, AddCapture_WhitePlayer) {
    board.addCapture(Player::WHITE, 4);
    EXPECT_EQ(board.getWhiteCaptures(), 4);
    board.addCapture(Player::WHITE, 2);
    EXPECT_EQ(board.getWhiteCaptures(), 6);
    EXPECT_EQ(board.getBlackCaptures(), 0);  // BLACK unaffected
}

// clear() also clears moveHistory (not just the cell grid and counters).
TEST_F(BoardTest, ClearBoard_AlsoClearsMoveHistory) {
    board.placeStone(9, 9, Player::BLACK);
    board.placeStone(9, 10, Player::WHITE);

    board.clear();

    EXPECT_TRUE(board.getMoveHistory().empty());
    EXPECT_FALSE(board.getLastMove().has_value());
}

// getMoveHistory returns positions in placement order.
TEST_F(BoardTest, MoveHistoryTracksOrder) {
    board.placeStone(3, 3, Player::BLACK);
    board.placeStone(5, 7, Player::WHITE);
    board.placeStone(1, 1, Player::BLACK);

    const auto& hist = board.getMoveHistory();
    ASSERT_EQ(hist.size(), 3u);
    EXPECT_EQ(hist[0], (Position{3, 3}));
    EXPECT_EQ(hist[1], (Position{5, 7}));
    EXPECT_EQ(hist[2], (Position{1, 1}));
    EXPECT_EQ(board.getLastMove(), (Position{1, 1}));
}

// removeCapturedStone clears the cell and decrements moveCount but does NOT
// touch moveHistory (unlike removeStone which pops the last history entry).
TEST_F(BoardTest, RemoveCapturedStone_DoesNotTouchMoveHistory) {
    board.placeStone(3, 3, Player::BLACK);  // history: [(3,3)]
    board.placeStone(4, 4, Player::WHITE);  // history: [(3,3),(4,4)]

    board.removeCapturedStone({4, 4});  // removes stone, decrements count, history unchanged

    EXPECT_EQ(board.getCell(4, 4), Cell::EMPTY);
    EXPECT_EQ(board.getMoveCount(), 1);
    // moveHistory still has two entries (removeCapturedStone does not pop)
    EXPECT_EQ(board.getMoveHistory().size(), 2u);
}

// restoreCapturedStone places a stone and increments moveCount without pushing to moveHistory.
TEST_F(BoardTest, RestoreCapturedStone_RestoressCell) {
    board.placeStone(4, 4, Player::WHITE);
    board.removeCapturedStone({4, 4});

    board.restoreCapturedStone({4, 4}, Player::WHITE);

    EXPECT_EQ(board.getCell(4, 4), Cell::WHITE);
    EXPECT_EQ(board.getMoveCount(), 1);
}

// getMoveNumber returns 1-based insertion order for each position.
TEST_F(BoardTest, GetMoveNumber_ReturnsInsertionOrder) {
    board.placeStone(3, 3, Player::BLACK);
    board.placeStone(5, 7, Player::WHITE);

    EXPECT_EQ(board.getMoveNumber({3, 3}), 1);
    EXPECT_EQ(board.getMoveNumber({5, 7}), 2);
    EXPECT_EQ(board.getMoveNumber({0, 0}), 0);  // not in history
}
