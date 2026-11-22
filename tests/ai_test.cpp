#include <gtest/gtest.h>

#include "ai/ai_engine.hpp"
#include "test_helpers.hpp"

// The move-selection helpers work on any scored list, whatever engine produced it.

TEST(MoveSelectionTest, BestMove_PicksHighestScore) {
    const MoveScores scores{{{1, 1}, 5}, {{2, 2}, 42}, {{3, 3}, -7}};
    auto best = bestMove(scores);
    ASSERT_TRUE(best.has_value());
    EXPECT_EQ(*best, (Position{2, 2}));
}

TEST(MoveSelectionTest, BestMove_EmptyList) { EXPECT_FALSE(bestMove({}).has_value()); }

TEST(MoveSelectionTest, TopMoves_SortedAndTruncated) {
    const MoveScores scores{{{0, 0}, 1}, {{1, 0}, 9}, {{2, 0}, 5}, {{3, 0}, 7}};
    auto top = topMoves(scores, 2);
    ASSERT_EQ(top.size(), 2u);
    EXPECT_EQ(top[0].score, 9);
    EXPECT_EQ(top[1].score, 7);
}

TEST(MoveSelectionTest, TopMoves_FewerThanRequested) {
    const MoveScores scores{{{0, 0}, 1}};
    EXPECT_EQ(topMoves(scores, 5).size(), 1u);
}

TEST(MoveSelectionTest, SelectSuggestions_WithinTenPercentOfTheBest) {
    const MoveScores scores{{{0, 0}, 89}, {{1, 0}, 100}, {{2, 0}, 91}, {{3, 0}, 50}, {{4, 0}, 95}};
    auto suggestions = selectSuggestions(scores);
    ASSERT_EQ(suggestions.size(), 3u);
    EXPECT_EQ(suggestions[0].score, 100);
    EXPECT_EQ(suggestions[2].score, 91);
}

TEST(MoveSelectionTest, SelectSuggestions_AtMostFive) {
    const MoveScores scores(8, MoveScore{{0, 0}, 42});
    EXPECT_EQ(selectSuggestions(scores).size(), SUGGESTION_MAX);
}

TEST(MoveSelectionTest, SelectSuggestions_NegativeScores) {
    const MoveScores scores{{{0, 0}, -100}, {{1, 0}, -111}, {{2, 0}, -105}};
    auto suggestions = selectSuggestions(scores);
    ASSERT_EQ(suggestions.size(), 2u);
    EXPECT_EQ(suggestions[1].score, -105);
}

TEST(MoveSelectionTest, SelectSuggestions_AlwaysTheBestOne) {
    EXPECT_EQ(selectSuggestions({{{0, 0}, 0}, {{1, 0}, -1}}).size(), 1u);
    EXPECT_TRUE(selectSuggestions({}).empty());
}

TEST(AiEngineTest, ScoresOnlyLegalMoves) {
    Board board;
    place(board, Player::BLACK, {{7, 9}, {8, 9}, {9, 7}, {9, 8}});  // (9,9) is a double-three for Black

    SearchProgress progress;
    const MoveScores scores = AiEngine{}.scoreMoves(board, Player::BLACK, progress);

    EXPECT_EQ(scores.size(), static_cast<std::size_t>(Gomoku::CELL_COUNT - 4 - 1));
    for (const MoveScore& s : scores) {
        EXPECT_EQ(board.getCell(s.pos), Cell::EMPTY);
        EXPECT_NE(s.pos, (Position{9, 9}));
    }
}

TEST(AiEngineTest, ScoresAreSortedBestFirst) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 9}, {11, 9}});

    SearchProgress progress;
    const MoveScores scores = AiEngine{}.scoreMoves(board, Player::BLACK, progress);

    for (std::size_t i = 1; i < scores.size(); ++i) EXPECT_GE(scores[i - 1].score, scores[i].score);
}

TEST(AiEngineTest, PublishesItsProgress) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 9}});
    SearchProgress progress;

    const MoveScores scores = AiEngine{}.scoreMoves(board, Player::BLACK, progress);

    EXPECT_EQ(progress.depth, 1);
    EXPECT_EQ(progress.nodes, static_cast<long long>(scores.size()));
    EXPECT_EQ(progress.bestIndex, scores.front().pos.index());
    EXPECT_EQ(progress.bestScore, scores.front().score);
}

TEST(AiEngineTest, StopsWhenAsked) {
    SearchProgress progress;
    progress.stop = true;

    EXPECT_TRUE(AiEngine{}.scoreMoves(Board{}, Player::BLACK, progress).empty());
}

TEST(MoveSelectionTest, PickColor_TakesThePlayerToMoveWhenItIsEven) {
    EXPECT_EQ(pickColor({{{0, 0}, 0}}, Player::WHITE), ColorChoice::WHITE);
    EXPECT_EQ(pickColor({{{0, 0}, 120}, {{1, 0}, -5}}, Player::BLACK), ColorChoice::BLACK);
}

TEST(MoveSelectionTest, PickColor_TakesTheOtherColorWhenBehind) {
    EXPECT_EQ(pickColor({{{0, 0}, -30}}, Player::WHITE), ColorChoice::BLACK);
}
