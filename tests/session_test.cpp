#include "app/session.hpp"

#include <gtest/gtest.h>

namespace {
GameConfig humanVsAi(Player humanColor) { return {GameMode::HUMAN_VS_AI, humanColor, OpeningRule::STANDARD}; }
}  // namespace

TEST(SessionTest, HumanCannotPlayOnTheAiTurn) {
    Session session;
    session.start(humanVsAi(Player::WHITE));  // the AI plays Black, so it starts

    EXPECT_TRUE(session.isAiTurn());
    EXPECT_FALSE(session.playHuman({9, 9}).has_value());
    EXPECT_TRUE(session.getGame().getMoveHistory().empty());
}

TEST(SessionTest, AiPlaysOnlyOnItsTurn) {
    Session session;
    session.start(humanVsAi(Player::BLACK));

    EXPECT_FALSE(session.playAi().has_value());

    ASSERT_TRUE(session.playHuman({9, 9}).has_value());
    auto aiMove = session.playAi();

    ASSERT_TRUE(aiMove.has_value());
    EXPECT_TRUE(aiMove->success());
    EXPECT_EQ(session.getGame().getMoveHistory().size(), 2u);
    EXPECT_TRUE(session.getAiStats().has_value());
}

TEST(SessionTest, UndoAgainstAiGoesBackToTheHumanTurn) {
    Session session;
    session.start(humanVsAi(Player::BLACK));
    session.playHuman({9, 9});
    session.playAi();
    session.playHuman({3, 3});
    session.playAi();

    session.undo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 2u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::BLACK);

    session.redo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 4u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::BLACK);
}

TEST(SessionTest, UndoBetweenHumansIsOneMove) {
    Session session;
    session.start(GameConfig{});
    session.playHuman({9, 9});
    session.playHuman({3, 3});

    session.undo();

    EXPECT_EQ(session.getGame().getMoveHistory().size(), 1u);
    EXPECT_EQ(session.getGame().getCurrentPlayer(), Player::WHITE);
}

TEST(SessionTest, AnalysisFollowsThePosition) {
    Session session;
    session.start(GameConfig{});
    const std::size_t emptyBoard = session.getAnalysis().size();

    session.playHuman({9, 9});

    EXPECT_EQ(session.getAnalysis().size(), emptyBoard - 1);
}
