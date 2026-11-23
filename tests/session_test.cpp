#include "app/session.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <thread>

namespace {

const SearchLimits FAST{2, 10'000};  // shallow searches, never cut by the clock: quick and repeatable

GameConfig humanVsAi(Seat humanSeat) { return {GameMode::HUMAN_VS_AI, humanSeat, OpeningRule::STANDARD}; }

// The search runs in the background: call update() like the main loop does until it answers.
std::optional<MoveResult> waitForAiMove(Session& session) {
    for (int frame = 0; frame < 1000; ++frame) {
        if (auto result = session.update(false)) return result;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return std::nullopt;
}

const Session::SearchResult* waitForAnalysis(Session& session) {
    for (int frame = 0; frame < 1000 && !session.getAnalysis(); ++frame) {
        session.update(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return session.getAnalysis();
}

}  // namespace

TEST(SessionTest, HumanCannotPlayOnTheAiTurn) {
    Session session(FAST);
    session.start(humanVsAi(Seat::SECOND));  // the AI plays Black, so it starts

    EXPECT_TRUE(session.isAiTurn());
    EXPECT_FALSE(session.playHuman({9, 9}).has_value());
    EXPECT_TRUE(session.getGame().getMoveHistory().empty());
}

TEST(SessionTest, AiPlaysOnlyOnItsTurn) {
    Session session(FAST);
    session.start(humanVsAi(Seat::FIRST));

    EXPECT_FALSE(session.update(false).has_value());
    EXPECT_FALSE(session.isSearching());

    ASSERT_TRUE(session.playHuman({9, 9}).has_value());
    auto aiMove = waitForAiMove(session);

    ASSERT_TRUE(aiMove.has_value());
    EXPECT_TRUE(aiMove->success());
    EXPECT_EQ(session.getGame().getMoveHistory().size(), 2u);
    EXPECT_TRUE(session.getAiStats().has_value());
}

TEST(SessionTest, AiAgainstAiPlaysBothSides) {
    Session session(FAST);
    session.start({GameMode::AI_VS_AI, Seat::FIRST, OpeningRule::STANDARD});

    EXPECT_TRUE(session.isAiTurn());
    EXPECT_FALSE(session.playHuman({9, 9}).has_value());
    ASSERT_TRUE(waitForAiMove(session).has_value());
    ASSERT_TRUE(waitForAiMove(session).has_value());

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 2u);
    EXPECT_TRUE(session.isAiTurn());

    session.undo();  // one move at a time between AIs
    EXPECT_EQ(session.getGame().getMoveHistory().size(), 1u);
}

TEST(SessionTest, AiWaitsWhileItMayNotPlay) {
    Session session(FAST);
    session.start({GameMode::AI_VS_AI, Seat::FIRST, OpeningRule::STANDARD});

    for (int frame = 0; frame < 50; ++frame) {
        EXPECT_FALSE(session.update(false, false).has_value());
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    EXPECT_TRUE(session.getGame().getMoveHistory().empty());
    EXPECT_NE(session.getAnalysis(), nullptr);  // the search is ready for when it may play
}

// The engine knows nothing about openings: the session only lets it play what the game accepts.
TEST(SessionTest, AiFollowsTheProOpening) {
    Session session(FAST);
    session.start({GameMode::HUMAN_VS_AI, Seat::SECOND, OpeningRule::PRO});

    ASSERT_TRUE(waitForAiMove(session).has_value());
    EXPECT_EQ(session.getGame().getMoveHistory().back().pos, Rules::BOARD_CENTER);

    ASSERT_TRUE(session.playHuman(Rules::BOARD_CENTER.moved({1, 0}))->success());
    ASSERT_TRUE(waitForAiMove(session)->success());
    const Position second = session.getGame().getMoveHistory().back().pos;
    EXPECT_GE(std::max(std::abs(second.x - 9), std::abs(second.y - 9)), Rules::PRO_MIN_DISTANCE);
}

TEST(SessionTest, SwapBetweenHumans) {
    Session session(FAST);
    session.start({GameMode::HUMAN_VS_HUMAN, Seat::FIRST, OpeningRule::SWAP});
    for (Position pos : {Position{9, 9}, Position{10, 9}, Position{9, 10}}) session.playHuman(pos);

    EXPECT_EQ(session.playHuman({3, 3})->failReason, MoveFailReason::COLOR_CHOICE_PENDING);
    ASSERT_TRUE(session.chooseColor(ColorChoice::BLACK));

    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::WHITE);
    EXPECT_EQ(session.getGame().getSeatToAct(), Seat::FIRST);  // Joueur 2 took Black
}

// The human places the 3 stones; the AI chooses, then plays its color if it is White's turn.
TEST(SessionTest, AiMakesTheSwapChoice) {
    Session session(FAST);
    session.start({GameMode::HUMAN_VS_AI, Seat::FIRST, OpeningRule::SWAP2});
    for (Position pos : {Position{9, 9}, Position{10, 9}, Position{9, 10}}) session.playHuman(pos);
    EXPECT_TRUE(session.isAiTurn());
    EXPECT_FALSE(session.chooseColor(ColorChoice::WHITE));  // not the human's choice

    for (int frame = 0; frame < 1000 && session.getGame().getChooser(); ++frame) {
        session.update(false);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    ASSERT_FALSE(session.getGame().getChooser().has_value());
    EXPECT_TRUE(session.getGame().areColorsSettled());
    EXPECT_EQ(session.isAiTurn(), session.getGame().getCurrentPlayer() == Player::WHITE &&
                                      session.getGame().getSeatToAct() == Seat::SECOND);
}

// Undo against the AI stops on the human's color choice, which they can make again.
TEST(SessionTest, UndoBackToTheHumanColorChoice) {
    Session session(FAST);
    session.start({GameMode::HUMAN_VS_AI, Seat::SECOND, OpeningRule::SWAP});
    for (int i = 0; i < 3; ++i) waitForAiMove(session);  // the AI places the 3 stones
    ASSERT_TRUE(session.chooseColor(ColorChoice::WHITE));
    ASSERT_TRUE(session.playHuman({3, 3})->success());
    waitForAiMove(session);

    session.undo();  // back to the human's move, colors still chosen
    EXPECT_EQ(session.getGame().getMoveCount(), 3);
    EXPECT_FALSE(session.getGame().getChooser().has_value());
    session.undo();  // back to the human's choice
    EXPECT_EQ(session.getGame().getMoveCount(), 3);
    EXPECT_EQ(session.getGame().getChooser(), Seat::SECOND);
    EXPECT_TRUE(session.chooseColor(ColorChoice::BLACK));
}

// Each AI move keeps the search it came from; the AI timer is computed from the moves still played.
TEST(SessionTest, KeepsTheSearchBehindEachMove) {
    Session session(FAST);
    session.start(humanVsAi(Seat::FIRST));
    session.playHuman({9, 9});
    EXPECT_FALSE(session.getAiStats().has_value());
    waitForAiMove(session);

    EXPECT_EQ(session.getMoveSearch(0), nullptr);  // the human moved without any analysis
    ASSERT_NE(session.getMoveSearch(1), nullptr);
    EXPECT_EQ(session.getMoveSearch(1)->depth, FAST.maxDepth);
    ASSERT_TRUE(session.getAiStats().has_value());
    EXPECT_EQ(session.getAiStats()->lastDepth, FAST.maxDepth);

    session.undo();
    EXPECT_FALSE(session.getAiStats().has_value());
    EXPECT_EQ(session.getMoveSearch(1), nullptr);
    session.redo();
    EXPECT_NE(session.getMoveSearch(1), nullptr);
}

TEST(SessionTest, UndoAgainstAiGoesBackToTheHumanTurn) {
    Session session(FAST);
    session.start(humanVsAi(Seat::FIRST));
    session.playHuman({9, 9});
    waitForAiMove(session);
    session.playHuman({3, 3});
    waitForAiMove(session);

    session.undo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 2u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::BLACK);

    session.redo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 4u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::BLACK);
}

// With nothing to undo or redo, the analysis of the position is kept, not searched again.
TEST(SessionTest, UndoAndRedoWithNothingToDoKeepTheAnalysis) {
    Session session(FAST);
    session.start(GameConfig{});
    const Session::SearchResult* analysis = waitForAnalysis(session);
    ASSERT_NE(analysis, nullptr);

    session.undo();
    session.redo();

    EXPECT_EQ(session.getAnalysis(), analysis);
}

TEST(SessionTest, UndoBetweenHumansIsOneMove) {
    Session session(FAST);
    session.start(GameConfig{});
    session.playHuman({9, 9});
    session.playHuman({3, 3});

    session.undo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 1u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::WHITE);
}

TEST(SessionTest, AnalysisOnlyWhenAsked) {
    Session session(FAST);
    session.start(GameConfig{});

    session.update(false);

    EXPECT_FALSE(session.isSearching());
    EXPECT_EQ(session.getAnalysis(), nullptr);
    ASSERT_NE(waitForAnalysis(session), nullptr);
    EXPECT_EQ(session.getAnalysis()->scores.front().pos, Rules::BOARD_CENTER);
}

// A search started before a move describes the old position: it must not be shown afterwards.
TEST(SessionTest, StaleSearchIsDropped) {
    Session session(FAST);
    session.start(GameConfig{});
    session.update(true);  // starts a search of the empty board
    session.playHuman({9, 9});

    const Session::SearchResult* analysis = waitForAnalysis(session);

    ASSERT_NE(analysis, nullptr);
    EXPECT_GT(analysis->scores.size(), 1u);  // not the lone centre move of the empty board
    for (const MoveScore& move : analysis->scores) EXPECT_NE(move.pos, (Position{9, 9}));
}

// The debug view follows the running search of the current position, and only that one.
TEST(SessionTest, LiveSearchOnlyForTheCurrentPosition) {
    Session session(FAST);
    session.start(GameConfig{});
    EXPECT_FALSE(session.getLiveSearch().has_value());

    session.update(true);  // starts a search of the empty board
    ASSERT_TRUE(session.getLiveSearch().has_value());
    EXPECT_GE(session.getLiveSearch()->ms, 0.f);

    session.playHuman({9, 9});  // that search is now stale
    EXPECT_FALSE(session.getLiveSearch().has_value());

    waitForAnalysis(session);
    EXPECT_FALSE(session.getLiveSearch().has_value());
    EXPECT_GT(session.getAnalysis()->nodes, 0);
}

TEST(SessionTest, KeepsTheSearchTheAiPlayedFrom) {
    Session session(FAST);
    session.start(humanVsAi(Seat::FIRST));
    session.playHuman({9, 9});
    EXPECT_EQ(session.getLastAiSearch(), nullptr);

    waitForAiMove(session);

    const Session::SearchResult* search = session.getLastAiSearch();
    ASSERT_NE(search, nullptr);
    EXPECT_EQ(search->depth, FAST.maxDepth);
    EXPECT_EQ(search->player, Player::WHITE);
    ASSERT_FALSE(search->line.empty());
    EXPECT_EQ(search->line.front(), session.getGame().getMoveHistory().back().pos);
    EXPECT_EQ(session.getGame().getMoveHistory().back().pos, *bestMove(search->scores));

    session.undo();
    EXPECT_EQ(session.getLastAiSearch(), nullptr);
}

TEST(SessionTest, HintsFollowThePosition) {
    Session session(FAST);
    session.start(GameConfig{});
    // Black builds .XX. horizontally and vertically around (9,9); White plays far away.
    for (Position pos : {Position{7, 9}, Position{0, 0}, Position{8, 9}, Position{0, 2}, Position{9, 7}, Position{0, 4},
                         Position{9, 8}, Position{0, 6}})
        session.playHuman(pos);

    const auto& forbidden = session.getHints().forbidden;
    EXPECT_NE(std::find(forbidden.begin(), forbidden.end(), Position{9, 9}), forbidden.end());

    session.undo();  // White to move: (9,9) is not a double-three for White
    const auto& forWhite = session.getHints().forbidden;
    EXPECT_EQ(std::find(forWhite.begin(), forWhite.end(), Position{9, 9}), forWhite.end());
}
