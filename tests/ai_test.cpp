#include <gtest/gtest.h>

#include <chrono>

#include "ai/ai_engine.hpp"
#include "test_helpers.hpp"

// The move-selection helpers work on a list sorted best first, as the engine returns it.

TEST(MoveSelectionTest, BestMove_IsTheFirstOne) {
    const MoveScores scores{{{2, 2}, 42}, {{1, 1}, 5}, {{3, 3}, -7}};
    auto best = bestMove(scores);
    ASSERT_TRUE(best.has_value());
    EXPECT_EQ(*best, (Position{2, 2}));
}

TEST(MoveSelectionTest, BestMove_EmptyList) { EXPECT_FALSE(bestMove({}).has_value()); }

TEST(MoveSelectionTest, TopMoves_KeepsTheFirstOnes) {
    const MoveScores scores{{{1, 0}, 9}, {{3, 0}, 7}, {{2, 0}, 5}, {{0, 0}, 1}};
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
    const MoveScores scores{{{1, 0}, 100}, {{4, 0}, 95}, {{2, 0}, 91}, {{0, 0}, 89}, {{3, 0}, 50}};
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
    const MoveScores scores{{{0, 0}, -100}, {{2, 0}, -105}, {{1, 0}, -111}};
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

    const MoveScores scores = AiEngine({3, 10'000}).scoreMoves(board, Player::BLACK, progress);

    ASSERT_FALSE(scores.empty());
    for (const MoveScore& s : scores) EXPECT_EQ(Rules::checkMove(board, s.pos, Player::BLACK), MoveFailReason::NONE);
}

TEST(AiEngineTest, ScoresAreSortedBestFirst) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 9}, {11, 9}});
    SearchProgress progress;

    const MoveScores scores = AiEngine({3, 10'000}).scoreMoves(board, Player::BLACK, progress);

    for (std::size_t i = 1; i < scores.size(); ++i) EXPECT_GE(scores[i - 1].score, scores[i].score);
}

TEST(AiEngineTest, DeepensUpToTheLimitAndPublishesItsProgress) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 10}});
    place(board, Player::BLACK, {{10, 9}});
    SearchProgress progress;

    const MoveScores scores = AiEngine({4, 10'000}).scoreMoves(board, Player::BLACK, progress);

    EXPECT_EQ(progress.depth, 4);
    EXPECT_GT(progress.nodes, static_cast<long long>(scores.size()));
    EXPECT_EQ(progress.bestIndex, scores.front().pos.index());
    EXPECT_EQ(progress.bestScore, scores.front().score);
}

TEST(AiEngineTest, StopsWhenAsked) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 10}});
    SearchProgress progress;
    progress.stop = true;

    AiEngine({10, 10'000}).scoreMoves(board, Player::BLACK, progress);

    EXPECT_LT(progress.nodes, 100);
}

// Out of time, the engine answers with the last pass it completed.
TEST(AiEngineTest, AnswersWithinItsTimeBudget) {
    Board board;
    place(board, Player::WHITE, {{9, 9}, {10, 10}, {8, 10}});
    place(board, Player::BLACK, {{10, 9}, {9, 10}});
    SearchProgress progress;
    const auto start = std::chrono::steady_clock::now();

    const MoveScores scores = AiEngine({30, 50}).scoreMoves(board, Player::BLACK, progress);

    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
    EXPECT_FALSE(scores.empty());
    EXPECT_LT(ms.count(), 200);
    EXPECT_GE(progress.depth, 1);
}

TEST(MoveSelectionTest, PickColor_TakesThePlayerToMoveWhenItIsEven) {
    EXPECT_EQ(pickColor({{{0, 0}, 0}}, Player::WHITE), ColorChoice::WHITE);
    EXPECT_EQ(pickColor({{{0, 0}, 120}, {{1, 0}, -5}}, Player::BLACK), ColorChoice::BLACK);
}

TEST(MoveSelectionTest, PickColor_TakesTheOtherColorWhenBehind) {
    EXPECT_EQ(pickColor({{{0, 0}, -30}}, Player::WHITE), ColorChoice::BLACK);
}
