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

void expectSameValue(const SearchBoard::LineValue& a, const SearchBoard::LineValue& b) {
    EXPECT_EQ(a.score, b.score);
    EXPECT_EQ(a.fours, b.fours);
    EXPECT_EQ(a.fives, b.fives);
}

SearchBoard boardWith(std::initializer_list<Position> black, std::initializer_list<Position> white = {}) {
    Board board;
    place(board, Player::BLACK, black);
    place(board, Player::WHITE, white);
    return SearchBoard(board);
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
        expectSameValue(search.total(), search.evaluateFromScratch());  // incremental == full rescan
        for (auto move = moves.rbegin(); move != moves.rend(); ++move) search.undo(*move);
        expectSame(search, before);
        expectSameValue(search.total(), before.total());
        EXPECT_EQ(search.hash(B), before.hash(B));
    }
}

TEST(SearchBoardEvaluationTest, EmptyBoardIsEven) {
    const SearchBoard search{Board{}};
    EXPECT_EQ(search.evaluate(B), 0);
    EXPECT_EQ(search.evaluate(W), 0);
}

TEST(SearchBoardEvaluationTest, OneSideGainIsTheOtherSideLoss) {
    const SearchBoard search = boardWith({{9, 9}, {10, 9}}, {{3, 3}});
    EXPECT_GT(search.evaluate(B), 0);
    EXPECT_EQ(search.evaluate(B), -search.evaluate(W));
}

TEST(SearchBoardEvaluationTest, MoreStonesAlignedIsBetter) {
    const int two = boardWith({{8, 9}, {9, 9}}).evaluate(B);
    const int three = boardWith({{8, 9}, {9, 9}, {10, 9}}).evaluate(B);
    const int scattered = boardWith({{2, 2}, {9, 9}, {16, 5}}).evaluate(B);
    EXPECT_GT(three, two);
    EXPECT_GT(three, scattered);
}

TEST(SearchBoardEvaluationTest, OpenThreeBeatsBlockedThree) {
    const int open = boardWith({{8, 9}, {9, 9}, {10, 9}}, {{0, 0}}).evaluate(B);
    const int blocked = boardWith({{8, 9}, {9, 9}, {10, 9}}, {{7, 9}}).evaluate(B);
    const int dead = boardWith({{8, 9}, {9, 9}, {10, 9}}, {{7, 9}, {11, 9}}).evaluate(B);
    EXPECT_GT(open, blocked);
    EXPECT_GT(blocked, dead);
}

TEST(SearchBoardEvaluationTest, CountsFoursAndFives) {
    SearchBoard search = boardWith({{5, 9}, {6, 9}, {7, 9}, {8, 9}});
    EXPECT_EQ(search.fours(B), 2);  // open four: completed on either side
    EXPECT_FALSE(search.hasFive(B));

    search.place(at(9, 9), B);
    EXPECT_TRUE(search.hasFive(B));
    EXPECT_FALSE(search.hasFive(W));
}

TEST(SearchBoardEvaluationTest, DiagonalsAndEdgesCount) {
    SearchBoard search = boardWith({}, {{18, 0}, {17, 1}, {16, 2}, {15, 3}});
    EXPECT_EQ(search.fours(W), 1);  // against the corner: only one way to complete
    search.place(at(14, 4), W);
    EXPECT_TRUE(search.hasFive(W));
}

TEST(SearchBoardEvaluationTest, CapturesCount) {
    Board board;
    board.addCaptures(Player::WHITE, 6);
    const SearchBoard search(board);
    EXPECT_EQ(search.evaluate(W), SearchBoard::CAPTURE_SCORE[3]);
    EXPECT_EQ(search.evaluate(B), -SearchBoard::CAPTURE_SCORE[3]);
}

TEST(SearchBoardHashTest, SamePositionSameHashWhateverTheMoveOrder) {
    SearchBoard a{Board{}}, b{Board{}};
    a.place(at(9, 9), B), a.place(at(3, 3), W), a.place(at(10, 9), B);
    b.place(at(10, 9), B), b.place(at(3, 3), W), b.place(at(9, 9), B);

    EXPECT_EQ(a.hash(W), b.hash(W));
    EXPECT_NE(a.hash(W), a.hash(B));  // whose turn it is matters
    EXPECT_NE(a.hash(W), SearchBoard{Board{}}.hash(W));
}

TEST(SearchBoardHashTest, CapturesAreInTheHash) {
    Board plain, withCaptures;
    withCaptures.addCaptures(Player::BLACK, 2);
    EXPECT_NE(SearchBoard(plain).hash(B), SearchBoard(withCaptures).hash(B));
}
