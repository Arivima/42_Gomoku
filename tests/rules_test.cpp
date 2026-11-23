#include "core/rules.hpp"

#include <gtest/gtest.h>

#include <algorithm>

#include "test_helpers.hpp"

// Direct tests of the rule functions. Game-level behaviour is covered by the game_*_test files.

namespace {
bool contains(const std::vector<Position>& cells, Position pos) {
    return std::find(cells.begin(), cells.end(), pos) != cells.end();
}
}  // namespace

class RulesTest : public ::testing::Test {
protected:
    Board board;
};

TEST_F(RulesTest, FindCaptures_DoesNotModifyTheBoard) {
    place(board, Player::BLACK, {{0, 9}});
    place(board, Player::WHITE, {{1, 9}, {2, 9}});

    auto captured = Rules::findCaptures(board, {3, 9}, Player::BLACK);

    EXPECT_EQ(captured.size(), 2u);
    EXPECT_EQ(board.getCell({1, 9}), Cell::WHITE);
    EXPECT_EQ(board.getCell({3, 9}), Cell::EMPTY);
}

TEST_F(RulesTest, FindCaptures_IgnoresOffBoardFlank) {
    place(board, Player::WHITE, {{1, 9}, {0, 9}});

    EXPECT_TRUE(Rules::findCaptures(board, {2, 9}, Player::BLACK).empty());
}

TEST_F(RulesTest, ApplyThenRevert_RestoresEverything) {
    place(board, Player::BLACK, {{9, 6}, {12, 9}});
    place(board, Player::WHITE, {{9, 7}, {9, 8}, {10, 9}, {11, 9}});
    const Board before = board;

    auto captured = Rules::applyMove(board, {9, 9}, Player::BLACK);
    EXPECT_EQ(captured.size(), 4u);
    EXPECT_EQ(board.getCaptures(Player::BLACK), 4);

    Rules::revertMove(board, {9, 9}, Player::BLACK, captured);
    for (int y = 0; y < Gomoku::BOARD_SIZE; ++y)
        for (int x = 0; x < Gomoku::BOARD_SIZE; ++x) EXPECT_EQ(board.getCell({x, y}), before.getCell({x, y}));
    EXPECT_EQ(board.getCaptures(Player::BLACK), 0);
    EXPECT_EQ(board.getStoneCount(), before.getStoneCount());
}

TEST_F(RulesTest, FindFive_FindsAnyLine) {
    place(board, Player::WHITE, {{3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}});

    auto five = Rules::findFive(board, Player::WHITE);

    ASSERT_TRUE(five.has_value());
    EXPECT_EQ(five->size(), 5u);
    EXPECT_FALSE(Rules::findFive(board, Player::BLACK).has_value());
}

TEST_F(RulesTest, HasEndgameCapture_FalseWithoutAnyCapture) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 9}});
    place(board, Player::WHITE, {{0, 0}});

    EXPECT_FALSE(Rules::hasEndgameCapture(board, Player::WHITE));
}

// A capture that does not touch the five does not save the defender (unless it reaches 10).
TEST_F(RulesTest, HasEndgameCapture_FalseWhenCaptureLeavesTheFive) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 9}, {2, 2}, {3, 2}});
    place(board, Player::WHITE, {{1, 2}});

    EXPECT_FALSE(Rules::hasEndgameCapture(board, Player::WHITE));
}

TEST_F(RulesTest, FindThreats_OpponentOpenThree) {
    place(board, Player::WHITE, {{5, 5}, {6, 5}, {7, 5}});

    const Rules::Threats threats = Rules::findThreats(board, Player::BLACK);

    EXPECT_EQ(threats.stones.size(), 3u);
    EXPECT_TRUE(contains(threats.stones, {6, 5}));
    EXPECT_TRUE(threats.captureCells.empty());
}

TEST_F(RulesTest, FindThreats_ClosedThreeIsIgnored) {
    place(board, Player::WHITE, {{5, 5}, {6, 5}, {7, 5}});
    place(board, Player::BLACK, {{4, 5}});

    EXPECT_TRUE(Rules::findThreats(board, Player::BLACK).stones.empty());
}

// A pair of one's own that can be captured: the cell where the opponent would do it.
TEST_F(RulesTest, FindThreats_OwnCapturablePair) {
    place(board, Player::BLACK, {{5, 5}, {6, 5}});
    place(board, Player::WHITE, {{4, 5}});

    const Rules::Threats threats = Rules::findThreats(board, Player::BLACK);

    EXPECT_TRUE(threats.stones.empty());
    ASSERT_EQ(threats.captureCells.size(), 1u);
    EXPECT_EQ(threats.captureCells.front(), (Position{7, 5}));
}

TEST_F(RulesTest, FindEndgameCaptures_ListsTheBreakingCapture) {
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 9}, {7, 10}});
    place(board, Player::WHITE, {{7, 8}});

    const auto saving = Rules::findEndgameCaptures(board, Player::WHITE);

    ASSERT_EQ(saving.size(), 1u);
    EXPECT_EQ(saving[0], (Position{7, 11}));
}
