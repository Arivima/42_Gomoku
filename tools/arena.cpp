// Measures playing strength: two engine settings play each other from a set of openings, each
// opening twice with colors swapped so the first-move advantage cancels out.
//
//   make arena && ./bin/arena [depthA] [depthB] [openings] [timeMs]
//   ./bin/arena 10 4 10      depth 10 against depth 4, 10 openings = 20 games
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "ai/ai_engine.hpp"
#include "core/game.hpp"

namespace {

constexpr int MAX_MOVES = 200;  // longer games count as draws

struct Tally {
    int wins = 0, draws = 0, losses = 0;
    double ms = 0;
    long long moves = 0, depth = 0;
};

// Two to four stones scattered around the centre, the same ones at every run.
std::vector<Position> randomOpening(std::mt19937& random) {
    std::vector<Position> opening;
    const int stones = 2 + static_cast<int>(random() % 3);
    while (static_cast<int>(opening.size()) < stones) {
        const Position pos{7 + static_cast<int>(random() % 5), 7 + static_cast<int>(random() % 5)};
        bool taken = false;
        for (Position other : opening) taken |= (other == pos);
        if (!taken) opening.push_back(pos);
    }
    return opening;
}

// Plays one game; returns the winner (NONE for a draw) and adds each engine's thinking to its tally.
Player play(const std::vector<Position>& opening, const AiEngine& black, const AiEngine& white, Tally& blackTally,
            Tally& whiteTally) {
    Game game;
    for (Position pos : opening) game.makeMove(pos);
    while (!game.isGameOver() && game.getMoveCount() < MAX_MOVES) {
        const bool blackToMove = game.getCurrentPlayer() == Player::BLACK;
        Tally& tally = blackToMove ? blackTally : whiteTally;
        SearchProgress progress;
        const auto start = std::chrono::steady_clock::now();
        const MoveScores scores =
            (blackToMove ? black : white).scoreMoves(game.getBoard(), game.getCurrentPlayer(), progress);
        tally.ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        tally.depth += progress.depth;
        ++tally.moves;
        const std::optional<Position> move = bestMove(scores);
        if (!move || !game.makeMove(*move).success()) {
            std::printf("  engine returned no legal move at move %d\n", game.getMoveCount() + 1);
            break;
        }
    }
    const std::optional<WinInfo>& win = game.getWinInfo();
    return win ? win->winner : Player::NONE;
}

void report(const char* name, const Tally& t) {
    std::printf("%s  %2d wins  %2d draws  %2d losses   %.0f ms per move, average depth %.1f\n", name, t.wins, t.draws,
                t.losses, t.ms / static_cast<double>(t.moves),
                static_cast<double>(t.depth) / static_cast<double>(t.moves));
}

}  // namespace

int main(int argc, char** argv) {
    const auto arg = [&](int i, int fallback) { return argc > i ? std::atoi(argv[i]) : fallback; };
    const int depthA = arg(1, 10), depthB = arg(2, 4), openings = arg(3, 10), timeMs = arg(4, 400);
    const AiEngine a({depthA, timeMs}), b({depthB, timeMs});
    Tally tallyA, tallyB;
    int blackWins = 0, whiteWins = 0;

    std::mt19937 random(2026);
    for (int i = 0; i < openings; ++i) {
        const std::vector<Position> opening = randomOpening(random);
        for (bool aIsBlack : {true, false}) {
            const Player winner = aIsBlack ? play(opening, a, b, tallyA, tallyB) : play(opening, b, a, tallyB, tallyA);
            const bool aWon = winner == (aIsBlack ? Player::BLACK : Player::WHITE);
            (winner == Player::NONE ? tallyA.draws : aWon ? tallyA.wins : tallyA.losses)++;
            (winner == Player::NONE ? tallyB.draws : aWon ? tallyB.losses : tallyB.wins)++;
            blackWins += (winner == Player::BLACK);
            whiteWins += (winner == Player::WHITE);
        }
    }
    std::printf("%d games from %d openings, colors swapped\n", 2 * openings, openings);
    char name[32];
    std::snprintf(name, sizeof name, "A (depth %2d)", depthA);
    report(name, tallyA);
    std::snprintf(name, sizeof name, "B (depth %2d)", depthB);
    report(name, tallyB);
    std::printf("by color: Black %d, White %d\n", blackWins, whiteWins);
    return 0;
}
