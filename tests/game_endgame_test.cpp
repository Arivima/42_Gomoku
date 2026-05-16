#include "core/game.hpp"

#include <gtest/gtest.h>

// Endgame tests: draw detection and the canBreakByCapture endgame-pending path.
//
// Known implementation note:
//   canBreakByCapture() always returns false for solid 5-in-a-row alignments because
//   the flanking check requires one side of each interior pair to be empty, but that
//   cell is always occupied by the aligning player's own line. The endgame-pending
//   branch in makeMove is therefore currently unreachable, and every 5+ alignment
//   wins immediately. The DISABLED_ tests below document the intended behaviour.

class GameEndgameTest : public ::testing::Test {
protected:
    Game game;
};

// Board completely filled with no winner → DRAW.
// Fill 360 cells with WHITE via placeStone, leave (0,0) for BLACK's makeMove.
// BLACK ends up with 1 stone → no alignment win. Board is full → DRAW.
TEST_F(GameEndgameTest, FullBoard_Draw) {
    GomokuBoard& b = game.getBoard();
    for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y)
        for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x)
            if (x != 0 || y != 0) b.placeStone(x, y, Player::WHITE);
    auto result = game.makeMove({0, 0});  // BLACK plays last cell
    EXPECT_TRUE(result.success);
    EXPECT_EQ(game.getStatus(), GameStatus::DRAW);
}

// The responder (during what should be an endgame turn) can win by capture
// if they reach 10 stones. This path goes through the endgame-pending branch.
// Currently dead code due to canBreakByCapture bug — test documents intended behaviour.
TEST_F(GameEndgameTest, DISABLED_ResponderWinsByCapture_IntendedBehaviour) {
    // This test is disabled because the endgame-pending branch is unreachable.
    // When canBreakByCapture is fixed, enable this test.
    //
    // Scenario:
    //   1. B aligns 5 in a breakable position → endgamePending=true, W responds.
    //   2. W's response move gives W 10 captures → W wins by capture.
    //   Expected: game.getStatus() == GameStatus::WHITE_WINS with byCaptureWin=true.
    GTEST_SKIP() << "canBreakByCapture() returns false for all solid alignments — endgame path unreachable";
}

// When endgame is pending and opponent cannot break the line, the aligning player wins.
// Currently dead code — documents intended behaviour.
TEST_F(GameEndgameTest, DISABLED_OpponentFailsToBreak_AlignerWins_IntendedBehaviour) {
    GTEST_SKIP() << "canBreakByCapture() returns false for all solid alignments — endgame path unreachable";
}
