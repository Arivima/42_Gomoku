#include <gtest/gtest.h>

#include "core/game.hpp"

// Double-three rule: placing a stone that simultaneously creates two free-three
// alignments is forbidden, UNLESS that same move also performs a capture.
//
// Free-three patterns (E=empty, X=own stone, window of 7 centred on placed stone):
//   Type 1:  E X X X E       (.XXX.)
//   Type 2:  E X X E X E     (.XX.X.)
//   Type 3:  E X E X X E     (.X.XX.)
//
// Board edge acts as a blocker (non-empty) so patterns at the edge are not free-threes.

class GameDoubleThreeTest : public ::testing::Test {
protected:
    Game game;
};

// Two Type-1 free-threes (horizontal + vertical) at (9,9).
// Horizontal:  _ B(7,9) B(8,9) [9,9] _   → .XXX.
// Vertical:    _ B(9,7) B(9,8) [9,9] _   → .XXX.
TEST_F(GameDoubleThreeTest, TwoType1FreeThrees_Rejected) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Type-1 horizontal + Type-1 diagonal double-three.
// Horizontal: B(7,9) B(8,9) → [9,9]
// Diagonal:   B(7,7) B(8,8) → [9,9]
TEST_F(GameDoubleThreeTest, Type1Horizontal_Type1Diagonal_Rejected) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 7}, Player::BLACK);
    game.getBoard().placeStone({8, 8}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Type-2 free-three: pattern E X X E X E (.XX.X.) — pos at the middle pair.
// Horizontal: B(8,9) _ [9,9] _ B(11,9) _   window indices 1,2,3,4,5 → type 2 for s=1
// Combined with vertical Type-1: B(9,7) B(9,8) [9,9]
TEST_F(GameDoubleThreeTest, Type2Horizontal_Type1Vertical_Rejected) {
    game.getBoard().placeStone({8, 9}, Player::BLACK);   // type 2: left stone of pair
    game.getBoard().placeStone({11, 9}, Player::BLACK);  // type 2: isolated stone
    game.getBoard().placeStone({9, 7}, Player::BLACK);   // type 1 vertical
    game.getBoard().placeStone({9, 8}, Player::BLACK);

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Only ONE free-three: move is legal.
TEST_F(GameDoubleThreeTest, OneFreeThree_Allowed) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    // Only horizontal free-three; no other direction has 2 stones.

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_EQ(result.failReason, MoveFailReason::NONE);
}

// checkMoveValidity reports DOUBLE_THREE for the same position.
TEST_F(GameDoubleThreeTest, CheckMoveValidity_ReportsDoubleThree) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);

    EXPECT_EQ(game.checkMoveValidity({9, 9}), MoveFailReason::DOUBLE_THREE);
}

// Exception: a move that creates a double-three IS allowed when it also captures a pair.
// Setup: two free-threes at (9,9) via horizontal+vertical, PLUS a diagonal capture.
//   Diagonal capture: B(12,12) W(10,10) W(11,11) → B at (9,9) captures (10,10)(11,11).
//   The W stones are in the diagonal direction so they do NOT block horizontal/vertical free-threes.
TEST_F(GameDoubleThreeTest, DoubleThreeWithCapture_Allowed) {
    // Horizontal free-three: B(7,9) B(8,9) + pos (9,9), with (6,9)(10,9) empty
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    // Vertical free-three: B(9,7) B(9,8) + pos (9,9), with (9,6)(9,10) empty
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);
    // Diagonal capture setup: existing B flank + W pair
    game.getBoard().placeStone({12, 12}, Player::BLACK);  // far anchor
    game.getBoard().placeStone({10, 10}, Player::WHITE);  // pair to capture
    game.getBoard().placeStone({11, 11}, Player::WHITE);

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.captureOccurred);
    EXPECT_EQ(game.getBoard().getCell({10, 10}), Cell::EMPTY);
    EXPECT_EQ(game.getBoard().getCell({11, 11}), Cell::EMPTY);
}

// Board edge counts as a blocker: .XXX at the right edge is NOT a free-three
// because (19,9) is out-of-bounds (encoded as -1, not 0/empty).
// B(16,9) B(17,9) → place at (18,9): pattern is B B B [edge] — not a free-three.
// With only one direction near the edge, the move must be allowed (no double-three).
TEST_F(GameDoubleThreeTest, EdgeBlocksFreeThree_MoveAllowed) {
    game.getBoard().placeStone({16, 9}, Player::BLACK);
    game.getBoard().placeStone({17, 9}, Player::BLACK);

    auto result = game.makeMove({18, 9});

    EXPECT_TRUE(result.success);
    EXPECT_NE(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Opponent stones also block free-threes (they count as -1 in the window).
// B(7,9) W(10,9) B(8,9): placing B at (9,9) gives horizontal window
//   (6,9)=E (7,9)=B (8,9)=B (9,9)=B (10,9)=W — W at position +1 blocks the free-three.
TEST_F(GameDoubleThreeTest, OpponentStoneBlocksFreeThree) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    game.getBoard().placeStone({10, 9}, Player::WHITE);  // blocks horizontal free-three
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);
    // Vertical free-three still exists; horizontal is blocked by W(10,9).
    // Only 1 free-three → allowed.

    auto result = game.makeMove({9, 9});

    EXPECT_TRUE(result.success);
    EXPECT_NE(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Type-3 free-three: E X E X X E (.X.XX. — isolated stone left, pair right of placed stone).
// Horizontal Type-3: B(7,9) _ [9,9] B(10,9) _   window: .X.[pos]X.
// Vertical Type-1:   B(9,7) B(9,8) [9,9] _       window: .XX[pos].
// Both directions produce a free-three → DOUBLE_THREE rejected.
TEST_F(GameDoubleThreeTest, Type3Horizontal_Type1Vertical_Rejected) {
    game.getBoard().placeStone({7, 9}, Player::BLACK);   // horizontal type-3: isolated stone
    game.getBoard().placeStone({10, 9}, Player::BLACK);  // horizontal type-3: pair left stone
    game.getBoard().placeStone({9, 7}, Player::BLACK);   // vertical type-1
    game.getBoard().placeStone({9, 8}, Player::BLACK);   // vertical type-1

    auto result = game.makeMove({9, 9});

    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.failReason, MoveFailReason::DOUBLE_THREE);
}

// Filling the open end of a free-three so it becomes a four does not itself create
// a new free-three (different pattern), so only one direction triggers.
TEST_F(GameDoubleThreeTest, OnlyOneDirectionFreeThree_ExistingFourInOther) {
    // Horizontal: 4-in-a-row B(5,9)(6,9)(7,9)(8,9) — not a free-three (4 stones)
    game.getBoard().placeStone({5, 9}, Player::BLACK);
    game.getBoard().placeStone({6, 9}, Player::BLACK);
    game.getBoard().placeStone({7, 9}, Player::BLACK);
    game.getBoard().placeStone({8, 9}, Player::BLACK);
    // Vertical: B(9,7)(9,8) — 1 free-three when placing at (9,9)
    game.getBoard().placeStone({9, 7}, Player::BLACK);
    game.getBoard().placeStone({9, 8}, Player::BLACK);
    // Horizontal gives a 5-in-a-row (win), not a free-three → only 1 free-three total.

    auto result = game.makeMove({9, 9});

    // If the horizontal produces a win, game ends — no double-three rejection.
    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::BLACK_WINS);
}
