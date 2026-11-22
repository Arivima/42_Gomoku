#include "ai/search_board.hpp"

#include <gtest/gtest.h>

#include <random>
#include <vector>

#include "test_helpers.hpp"

// The AI's own board: stones, captures and candidate cells must follow place() and come back
// exactly with undo(), whatever was played in between.

namespace {

constexpr int B = SearchBoard::BLACK, W = SearchBoard::WHITE;

int at(int x, int y) { return SearchBoard::indexOf({x, y}); }

void expectSame(const SearchBoard& a, const SearchBoard& b) {
    for (int index = 0; index < SearchBoard::CELL_COUNT; ++index) {
        ASSERT_EQ(a.at(index), b.at(index)) << "cell " << index;
        ASSERT_EQ(a.isCandidate(index), b.isCandidate(index)) << "candidate " << index;
    }
    EXPECT_EQ(a.captures(B), b.captures(B));
    EXPECT_EQ(a.captures(W), b.captures(W));
}

}  // namespace

TEST(SearchBoardTest, CopiesStonesAndCaptures) {
    Board board;
    place(board, Player::BLACK, {{9, 9}});
    place(board, Player::WHITE, {{0, 18}});
    board.addCaptures(Player::WHITE, 4);

    const SearchBoard search(board);

    EXPECT_EQ(search.at(at(9, 9)), B);
    EXPECT_EQ(search.at(at(0, 18)), W);
    EXPECT_EQ(search.at(at(5, 5)), SearchBoard::EMPTY);
    EXPECT_EQ(search.captures(W), 4);
    EXPECT_EQ(SearchBoard::positionOf(at(3, 7)), (Position{3, 7}));
}

TEST(SearchBoardTest, WallAroundTheGrid) {
    const SearchBoard search{Board{}};
    EXPECT_EQ(search.at(at(0, 0) - 1), SearchBoard::WALL);
    EXPECT_EQ(search.at(at(18, 18) + 1), SearchBoard::WALL);
    EXPECT_EQ(search.at(at(9, 0) - SearchBoard::WIDTH), SearchBoard::WALL);
}

TEST(SearchBoardTest, CandidatesAreEmptyCellsNearAStone) {
    SearchBoard search{Board{}};
    EXPECT_FALSE(search.isCandidate(at(9, 9)));  // empty board: nothing to search

    search.place(at(9, 9), B);

    EXPECT_FALSE(search.isCandidate(at(9, 9)));  // occupied
    EXPECT_TRUE(search.isCandidate(at(10, 10)));
    EXPECT_TRUE(search.isCandidate(at(7, 11)));
    EXPECT_FALSE(search.isCandidate(at(12, 9)));
}

TEST(SearchBoardTest, PlaceCapturesPairs) {
    Board board;
    place(board, Player::BLACK, {{5, 9}});
    place(board, Player::WHITE, {{6, 9}, {7, 9}});
    SearchBoard search(board);

    EXPECT_EQ(search.countCapturedPairs(at(8, 9), B), 1);
    const SearchBoard::Move move = search.place(at(8, 9), B);

    EXPECT_EQ(move.capturedCount, 2);
    EXPECT_EQ(search.at(at(6, 9)), SearchBoard::EMPTY);
    EXPECT_EQ(search.at(at(7, 9)), SearchBoard::EMPTY);
    EXPECT_EQ(search.captures(B), 2);
}

TEST(SearchBoardTest, NoCaptureOfThreeStonesNorAcrossTheEdge) {
    Board board;
    place(board, Player::BLACK, {{5, 9}});
    place(board, Player::WHITE, {{6, 9}, {7, 9}, {8, 9}, {17, 0}, {18, 0}});
    const SearchBoard search(board);

    EXPECT_EQ(search.countCapturedPairs(at(9, 9), B), 0);
    EXPECT_EQ(search.countCapturedPairs(at(16, 0), B), 0);
}

TEST(SearchBoardTest, UndoRestoresACapture) {
    Board board;
    place(board, Player::BLACK, {{5, 9}, {8, 6}});
    place(board, Player::WHITE, {{6, 9}, {7, 9}, {8, 7}, {8, 8}});
    const SearchBoard before(board);
    SearchBoard search(board);

    const SearchBoard::Move move = search.place(at(8, 9), B);  // captures two pairs
    ASSERT_EQ(move.capturedCount, 4);
    search.undo(move);

    expectSame(search, before);
}

// Many random games: after taking every move back, nothing has changed.
TEST(SearchBoardTest, RandomMovesThenUndoRestoresEverything) {
    std::mt19937 random(42);
    for (int game = 0; game < 20; ++game) {
        const SearchBoard before{Board{}};
        SearchBoard search{Board{}};
        std::vector<SearchBoard::Move> moves;
        int color = B;
        for (int turn = 0; turn < 120; ++turn) {
            const Position pos{static_cast<int>(random() % 9) + 5, static_cast<int>(random() % 9) + 5};
            if (search.at(SearchBoard::indexOf(pos)) != SearchBoard::EMPTY) continue;
            moves.push_back(search.place(SearchBoard::indexOf(pos), color));
            color = SearchBoard::opponentOf(color);
        }
        for (auto move = moves.rbegin(); move != moves.rend(); ++move) search.undo(*move);
        expectSame(search, before);
    }
}
