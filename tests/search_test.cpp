#include "ai/search.hpp"

#include <gtest/gtest.h>

#include "test_helpers.hpp"

// The minimax search on positions with one right answer.

namespace {

MoveScores search(const Board& board, Player toMove, int depth) {
    SearchProgress progress;
    TranspositionTable table;
    return Search(board, toMove, progress, table).scoreMoves(depth);
}

}  // namespace

TEST(SearchTest, EmptyBoard_PlaysTheCentre) {
    const MoveScores scores = search(Board{}, Player::BLACK, 2);
    ASSERT_EQ(scores.size(), 1u);
    EXPECT_EQ(scores.front().pos, Rules::BOARD_CENTER);
}

TEST(SearchTest, CompletesAFive) {
    Board board;
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    place(board, Player::WHITE, {{4, 9}, {5, 10}, {6, 10}});

    const MoveScores scores = search(board, Player::BLACK, 2);

    EXPECT_EQ(scores.front().pos, (Position{9, 9}));
    EXPECT_EQ(scores.front().score, Search::WIN - 1);  // won on the first move
}

TEST(SearchTest, BlocksAFour) {
    Board board;
    place(board, Player::WHITE, {{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    place(board, Player::BLACK, {{4, 9}, {5, 10}, {7, 10}});

    const MoveScores scores = search(board, Player::BLACK, 2);

    ASSERT_EQ(scores.size(), 1u);  // anything else loses: not even searched
    EXPECT_EQ(scores.front().pos, (Position{9, 9}));
    EXPECT_GT(scores.front().score, -Search::WIN / 2);
}

TEST(SearchTest, TakesTheWinningCapture) {
    Board board;
    board.addCaptures(Player::BLACK, 8);
    place(board, Player::BLACK, {{5, 9}});
    place(board, Player::WHITE, {{6, 9}, {7, 9}});

    const MoveScores scores = search(board, Player::BLACK, 2);

    EXPECT_EQ(scores.front().pos, (Position{8, 9}));
    EXPECT_EQ(scores.front().score, Search::WIN - 1);
}

// Endgame capture rule. Black's five can be broken by capturing the pair (7,9)-(7,10), but Black
// then plays (7,9) again: the capture only delays the defeat, and that is still the best answer.
TEST(SearchTest, BreaksAFiveByCaptureToHoldOn) {
    Board board;
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {9, 9}, {7, 10}});
    place(board, Player::WHITE, {{7, 8}});

    const MoveScores scores = search(board, Player::WHITE, 4);

    ASSERT_EQ(scores.size(), 1u);  // any other move loses at once: only the capture is searched
    EXPECT_EQ(scores.front().pos, (Position{7, 11}));
    EXPECT_EQ(scores.front().score, 2 - Search::WIN);  // lost, but one move later than without capturing
}

// Same position, but White already captured 8 stones: the capture now wins the game,
// so aligning five is a losing move for Black.
TEST(SearchTest, AFiveLosesToAWinningCapture) {
    Board board;
    board.addCaptures(Player::WHITE, 8);
    place(board, Player::BLACK, {{5, 9}, {6, 9}, {7, 9}, {8, 9}, {7, 10}});
    place(board, Player::WHITE, {{7, 8}});

    const MoveScores scores = search(board, Player::BLACK, 2);

    for (const MoveScore& move : scores)
        if (move.pos == Position{9, 9}) EXPECT_EQ(move.score, 2 - Search::WIN);
}

TEST(SearchTest, NeverProposesADoubleThree) {
    Board board;
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});  // (9,9) is a double-three for Black

    for (const MoveScore& move : search(board, Player::BLACK, 1)) EXPECT_NE(move.pos, (Position{9, 9}));
}

TEST(SearchTest, SeesAWinTwoMovesAhead) {
    Board board;  // open three: Black makes an open four, White cannot block both ends
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 9}});
    place(board, Player::WHITE, {{2, 2}, {3, 5}, {5, 2}});

    const MoveScores scores = search(board, Player::BLACK, 3);

    EXPECT_GT(scores.front().score, Search::WIN / 2);
    EXPECT_TRUE(scores.front().pos == (Position{6, 9}) || scores.front().pos == (Position{10, 9}));
}

// Move ordering and forced answers make deeper searches affordable.
TEST(SearchTest, SearchesSixMovesAheadQuickly) {
    Board board;
    place(board, Player::BLACK, {{9, 9}, {10, 10}, {8, 10}});
    place(board, Player::WHITE, {{9, 10}, {10, 9}, {8, 8}});
    SearchProgress progress;

    TranspositionTable table;
    const MoveScores scores = Search(board, Player::BLACK, progress, table).scoreMoves(6);

    EXPECT_FALSE(scores.empty());
    EXPECT_LT(progress.nodes, 2'000'000);
}

// The table gives the same answer with less work: a second search of the same position is nearly free.
TEST(SearchTest, TranspositionTableSavesWork) {
    Board board;
    place(board, Player::BLACK, {{9, 9}, {10, 10}, {8, 10}});
    place(board, Player::WHITE, {{9, 10}, {10, 9}, {8, 8}});
    TranspositionTable table;
    SearchProgress first, second;

    const MoveScores a = Search(board, Player::BLACK, first, table).scoreMoves(6);
    const MoveScores b = Search(board, Player::BLACK, second, table).scoreMoves(6);

    EXPECT_EQ(a.front().pos, b.front().pos);
    EXPECT_EQ(a.front().score, b.front().score);
    EXPECT_LT(second.nodes * 10, first.nodes);
}

TEST(SearchTest, ExpectedLineStartsWithTheBestMoveAndAlternates) {
    Board board;
    place(board, Player::BLACK, {{9, 9}, {10, 10}, {8, 10}});
    place(board, Player::WHITE, {{9, 10}, {10, 9}, {8, 8}});
    SearchProgress progress;
    TranspositionTable table;
    Search search(board, Player::BLACK, progress, table);

    const MoveScores scores = search.scoreMoves(4);
    const std::vector<Position> line = search.expectedLine();

    ASSERT_GE(line.size(), 2u);
    EXPECT_LE(line.size(), 4u);
    EXPECT_EQ(line.front(), scores.front().pos);
    for (std::size_t i = 0; i < line.size(); ++i) {
        EXPECT_EQ(board.getCell(line[i]), Cell::EMPTY);
        for (std::size_t j = 0; j < i; ++j) EXPECT_NE(line[i], line[j]);
    }
}
