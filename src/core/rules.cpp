#include "core/rules.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace {

constexpr int OPEN_FOUR_LENGTH = 4;
constexpr Cell OFF_BOARD = static_cast<Cell>(3);  // neither empty nor a stone

using Rules::CellReader;

bool isEmptyCell(const Board& board, Position pos) { return pos.isValid() && board.getCell(pos) == Cell::EMPTY; }

Cell cellOrWall(const CellReader& cellAt, Position pos) { return pos.isValid() ? cellAt(pos) : OFF_BOARD; }

// The run of `own` stones containing `pos` along `d`, given as [-back, +forward] step counts.
// `cellAt` lets callers read the board with extra virtual stones.
template <typename CellAt>
std::pair<int, int> runBounds(Position pos, Direction d, Cell own, CellAt cellAt) {
    int back = 0;
    while (cellAt(pos.moved(d, -(back + 1))) == own) ++back;
    int forward = 0;
    while (cellAt(pos.moved(d, forward + 1)) == own) ++forward;
    return {back, forward};
}

// With virtual stones at `pos` and `pos + k*d`: do they sit in a run of exactly four
// with an empty cell at both ends?
bool makesOpenFour(const CellReader& cellAt, Position pos, Direction d, int k, Cell own) {
    const Position extra = pos.moved(d, k);
    auto withStones = [&](Position p) { return (p == pos || p == extra) ? own : cellOrWall(cellAt, p); };
    const auto [back, forward] = runBounds(pos, d, own, withStones);
    if (back + 1 + forward != OPEN_FOUR_LENGTH) return false;
    if (k < -back || k > forward) return false;
    return cellOrWall(cellAt, pos.moved(d, -back - 1)) == Cell::EMPTY &&
           cellOrWall(cellAt, pos.moved(d, forward + 1)) == Cell::EMPTY;
}

// Does playing `pos` give a free-three along `d`?
bool formsFreeThree(const CellReader& cellAt, Position pos, Direction d, Cell own) {
    for (int k = -OPEN_FOUR_LENGTH; k <= OPEN_FOUR_LENGTH; ++k) {
        if (k != 0 && cellOrWall(cellAt, pos.moved(d, k)) == Cell::EMPTY && makesOpenFour(cellAt, pos, d, k, own))
            return true;
    }
    return false;
}

}  // namespace

namespace Rules {

MoveFailReason checkMove(const Board& board, Position pos, Player player) {
    if (!pos.isValid()) return MoveFailReason::OUT_OF_BOUNDS;
    if (board.getCell(pos) != Cell::EMPTY) return MoveFailReason::OCCUPIED;
    // A double-three is allowed when the same move captures (subject, "Free-threes").
    if (findCaptures(board, pos, player).empty() && isDoubleThree(board, pos, player))
        return MoveFailReason::DOUBLE_THREE;
    return MoveFailReason::NONE;
}

MoveFailReason checkOpening(OpeningRule rule, int moveIndex, Position pos) {
    if (rule != OpeningRule::PRO) return MoveFailReason::NONE;
    if (moveIndex == 0 && pos != BOARD_CENTER) return MoveFailReason::PRO_CENTER;
    const int distance = std::max(std::abs(pos.x - BOARD_CENTER.x), std::abs(pos.y - BOARD_CENTER.y));
    if (moveIndex == 2 && distance < PRO_MIN_DISTANCE) return MoveFailReason::PRO_TOO_CLOSE;
    return MoveFailReason::NONE;
}

std::vector<Position> applyMove(Board& board, Position pos, Player player) {
    std::vector<Position> captured = findCaptures(board, pos, player);
    board.setCell(pos, playerToCell(player));
    for (Position stone : captured) board.setCell(stone, Cell::EMPTY);
    board.addCaptures(player, static_cast<int>(captured.size()));
    return captured;
}

void revertMove(Board& board, Position pos, Player player, const std::vector<Position>& captured) {
    const Cell opponentCell = playerToCell(opponent(player));
    for (Position stone : captured) board.setCell(stone, opponentCell);
    board.addCaptures(player, -static_cast<int>(captured.size()));
    board.setCell(pos, Cell::EMPTY);
}

std::vector<Position> findCaptures(const Board& board, Position pos, Player player) {
    const Cell own = playerToCell(player);
    const Cell opp = playerToCell(opponent(player));
    std::vector<Position> captured;
    for (Direction d : DIRECTIONS) {
        for (int sense : {1, -1}) {
            const Direction s{d.dx * sense, d.dy * sense};
            if (board.getCell(pos.moved(s, 1)) == opp && board.getCell(pos.moved(s, 2)) == opp &&
                board.getCell(pos.moved(s, 3)) == own) {
                captured.push_back(pos.moved(s, 1));
                captured.push_back(pos.moved(s, 2));
            }
        }
    }
    return captured;
}

bool isDoubleThree(const CellReader& cellAt, Position pos, Player player) {
    const Cell own = playerToCell(player);
    const auto freeThrees = std::count_if(DIRECTIONS.begin(), DIRECTIONS.end(),
                                          [&](Direction d) { return formsFreeThree(cellAt, pos, d, own); });
    return freeThrees >= 2;
}

bool isDoubleThree(const Board& board, Position pos, Player player) {
    return isDoubleThree([&](Position p) { return board.getCell(p); }, pos, player);
}

std::optional<Line> findFiveThrough(const Board& board, Position pos, Player player) {
    const Cell own = playerToCell(player);
    if (board.getCell(pos) != own) return std::nullopt;
    for (Direction d : DIRECTIONS) {
        const auto [back, forward] = runBounds(pos, d, own, [&](Position p) { return board.getCell(p); });
        if (back + 1 + forward < Gomoku::WIN_LENGTH) continue;
        Line line;
        for (int k = -back; k <= forward; ++k) line.push_back(pos.moved(d, k));
        return line;
    }
    return std::nullopt;
}

std::optional<Line> findFive(const Board& board, Player player) {
    for (Position pos : ALL_POSITIONS)
        if (auto line = findFiveThrough(board, pos, player)) return line;
    return std::nullopt;
}

std::vector<Position> findEndgameCaptures(const Board& board, Player defender) {
    const Player aligner = opponent(defender);
    std::vector<Position> saving;
    for (Position pos : ALL_POSITIONS) {
        if (board.getCell(pos) != Cell::EMPTY || findCaptures(board, pos, defender).empty()) continue;
        Board after = board;
        applyMove(after, pos, defender);
        if (after.getCaptures(defender) >= Gomoku::CAPTURE_WIN || !findFive(after, aligner)) saving.push_back(pos);
    }
    return saving;
}

std::vector<Position> findThreats(const Board& board, Player perspective) {
    const Cell opp = playerToCell(opponent(perspective));
    std::vector<Position> threats;
    auto addRun = [&](Position start, Direction d, int length) {
        for (int k = 0; k < length; ++k) {
            const Position p = start.moved(d, k);
            if (std::find(threats.begin(), threats.end(), p) == threats.end()) threats.push_back(p);
        }
    };

    for (Position start : ALL_POSITIONS) {
        const Cell cell = board.getCell(start);
        if (cell == Cell::EMPTY) continue;

        for (Direction d : DIRECTIONS) {
            const Position before = start.moved(d, -1);
            if (board.getCell(before) == cell) continue;  // not the start of a run
            int length = 1;
            while (board.getCell(start.moved(d, length)) == cell) ++length;
            const Position after = start.moved(d, length);
            const bool openBefore = isEmptyCell(board, before);
            const bool openAfter = isEmptyCell(board, after);

            if (cell == opp) {
                const bool openThree = length == 3 && openBefore && openAfter;
                const bool openFour = length == 4 && (openBefore || openAfter);
                if (openThree || openFour) addRun(start, d, length);
            } else {
                const bool capturable = length == 2 && ((board.getCell(before) == opp && openAfter) ||
                                                        (openBefore && board.getCell(after) == opp));
                if (capturable) addRun(start, d, length);
            }
        }
    }
    return threats;
}

}  // namespace Rules
