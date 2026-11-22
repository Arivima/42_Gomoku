#include <gtest/gtest.h>

#include "core/game.hpp"

// Opening rules (subject bonus).
// Pro: Black's first stone on the centre, Black's second stone at least 3 intersections away from it.
// Swap: FIRST places black, white, black; SECOND chooses a color; White moves next.
// Swap2: SECOND may instead place white, black and let FIRST choose.

namespace {

constexpr Position CENTER = Rules::BOARD_CENTER;

Game proGame() { return Game(Board{}, Player::BLACK, OpeningRule::PRO); }

// The 3 stones of the Swap openings, placed by FIRST.
Game swapGame(OpeningRule rule) {
    Game game(Board{}, Player::BLACK, rule);
    for (Position pos : {Position{9, 9}, Position{10, 9}, Position{9, 10}}) game.makeMove(pos);
    return game;
}

}  // namespace

TEST(GameOpeningTest, Standard_FirstStoneAnywhere) {
    Game game;
    EXPECT_TRUE(game.makeMove({0, 0}).success());
}

TEST(GameOpeningTest, Pro_FirstStoneOnTheCentre) {
    Game game = proGame();

    EXPECT_EQ(game.makeMove({3, 3}).failReason, MoveFailReason::PRO_CENTER);
    EXPECT_TRUE(game.makeMove(CENTER).success());
}

TEST(GameOpeningTest, Pro_WhiteFirstStoneAnywhere) {
    Game game = proGame();
    game.makeMove(CENTER);

    EXPECT_TRUE(game.makeMove(CENTER.moved({1, 0})).success());
}

TEST(GameOpeningTest, Pro_SecondBlackStoneAwayFromTheCentre) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.makeMove({0, 0});

    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({1, 1}, 2)), MoveFailReason::PRO_TOO_CLOSE);
    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({0, -1}, 2)), MoveFailReason::PRO_TOO_CLOSE);
    EXPECT_EQ(game.checkMoveValidity(CENTER.moved({1, 0}, 3)), MoveFailReason::NONE);
    EXPECT_TRUE(game.makeMove(CENTER.moved({-1, 1}, 3)).success());
}

TEST(GameOpeningTest, Pro_FreeAfterTheOpening) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.makeMove({0, 0});
    game.makeMove(CENTER.moved({1, 0}, 3));

    EXPECT_TRUE(game.makeMove(CENTER.moved({0, 1})).success());
    EXPECT_TRUE(game.makeMove(CENTER.moved({1, 1})).success());
}

TEST(GameOpeningTest, Pro_UndoBringsTheRestrictionBack) {
    Game game = proGame();
    game.makeMove(CENTER);
    game.undoMove();

    EXPECT_EQ(game.checkMoveValidity({3, 3}), MoveFailReason::PRO_CENTER);
}

TEST(GameOpeningTest, FindLegalMoveNear_RespectsTheOpening) {
    Game game = proGame();
    EXPECT_EQ(game.findLegalMoveNear({0, 0}), CENTER);

    game.makeMove(CENTER);
    game.makeMove({0, 0});
    const std::optional<Position> move = game.findLegalMoveNear(CENTER);

    ASSERT_TRUE(move.has_value());
    EXPECT_EQ(std::max(std::abs(move->x - CENTER.x), std::abs(move->y - CENTER.y)), Rules::PRO_MIN_DISTANCE);
}

TEST(GameOpeningTest, Swap_FirstPlayerPlacesThreeStones) {
    Game game(Board{}, Player::BLACK, OpeningRule::SWAP);
    for (Position pos : {Position{9, 9}, Position{10, 9}, Position{9, 10}}) {
        EXPECT_EQ(game.getSeatToAct(), Seat::FIRST);
        EXPECT_TRUE(game.makeMove(pos).success());
    }
    for (int i = 0; i < 3; ++i) EXPECT_EQ(game.seatOf(i, game.getMoveHistory()[i].player), Seat::FIRST);
    EXPECT_FALSE(game.areColorsSettled());
}

TEST(GameOpeningTest, Swap_SecondPlayerMustChoose) {
    Game game = swapGame(OpeningRule::SWAP);

    EXPECT_EQ(game.getChooser(), Seat::SECOND);
    EXPECT_EQ(game.getChoiceOptions(), (std::vector<ColorChoice>{ColorChoice::BLACK, ColorChoice::WHITE}));
    EXPECT_EQ(game.makeMove({3, 3}).failReason, MoveFailReason::COLOR_CHOICE_PENDING);
    EXPECT_FALSE(game.choose(ColorChoice::PLACE_TWO));  // Swap2 only
}

TEST(GameOpeningTest, Swap_SecondTakesBlack) {
    Game game = swapGame(OpeningRule::SWAP);
    ASSERT_TRUE(game.choose(ColorChoice::BLACK));

    EXPECT_FALSE(game.getChooser().has_value());
    EXPECT_TRUE(game.areColorsSettled());
    EXPECT_EQ(game.getCurrentPlayer(), Player::WHITE);
    EXPECT_EQ(game.getSeatToAct(), Seat::FIRST);  // FIRST is left with White
    EXPECT_TRUE(game.makeMove({3, 3}).success());
    EXPECT_EQ(game.getSeatToAct(), Seat::SECOND);
}

TEST(GameOpeningTest, Swap_SecondTakesWhiteAndPlays) {
    Game game = swapGame(OpeningRule::SWAP);
    ASSERT_TRUE(game.choose(ColorChoice::WHITE));

    EXPECT_EQ(game.getSeatToAct(), Seat::SECOND);
    EXPECT_FALSE(game.choose(ColorChoice::BLACK));  // already chosen
}

TEST(GameOpeningTest, Swap2_PlaceTwoHandsTheChoiceOver) {
    Game game = swapGame(OpeningRule::SWAP2);
    ASSERT_EQ(game.getChoiceOptions().size(), 3u);
    ASSERT_TRUE(game.choose(ColorChoice::PLACE_TWO));

    EXPECT_FALSE(game.areColorsSettled());
    EXPECT_EQ(game.getSeatToAct(), Seat::SECOND);  // white stone
    ASSERT_TRUE(game.makeMove({3, 3}).success());
    EXPECT_EQ(game.getSeatToAct(), Seat::SECOND);  // black stone
    ASSERT_TRUE(game.makeMove({15, 15}).success());

    EXPECT_EQ(game.getChooser(), Seat::FIRST);
    EXPECT_EQ(game.getChoiceOptions(), (std::vector<ColorChoice>{ColorChoice::BLACK, ColorChoice::WHITE}));
    ASSERT_TRUE(game.choose(ColorChoice::WHITE));
    EXPECT_EQ(game.getSeatToAct(), Seat::FIRST);
    EXPECT_EQ(game.seatOf(4, Player::BLACK), Seat::SECOND);  // the stones SECOND placed stay theirs
}

TEST(GameOpeningTest, Swap_UndoRemovesTheChoiceFirst) {
    Game game = swapGame(OpeningRule::SWAP);
    game.choose(ColorChoice::BLACK);

    ASSERT_TRUE(game.undoMove());
    EXPECT_EQ(game.getMoveCount(), 3);
    EXPECT_EQ(game.getChooser(), Seat::SECOND);

    ASSERT_TRUE(game.undoMove());
    EXPECT_EQ(game.getMoveCount(), 2);
    EXPECT_FALSE(game.getChooser().has_value());
}

TEST(GameOpeningTest, Swap_RedoWaitsForTheChoice) {
    Game game = swapGame(OpeningRule::SWAP);
    game.choose(ColorChoice::WHITE);
    game.makeMove({3, 3});
    game.undoMove();  // the move
    game.undoMove();  // the choice

    EXPECT_FALSE(game.redoMove());
    game.choose(ColorChoice::BLACK);
    EXPECT_TRUE(game.redoMove());
    EXPECT_EQ(game.getMoveCount(), 4);
}
