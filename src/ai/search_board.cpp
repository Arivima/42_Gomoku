#include "ai/search_board.hpp"

#include <algorithm>
#include <cstdlib>
#include <random>

#include "core/rules.hpp"

namespace {

// True when `color` playing `index` flanks a pair along `step`:  index, opponent, opponent, color.
template <typename Cells>
bool flanksPair(const Cells& cells, int index, int step, int color) {
    const int opponent = SearchBoard::opponentOf(color);
    return cells[index + step] == opponent && cells[index + 2 * step] == opponent && cells[index + 3 * step] == color;
}

struct GridLine {
    int start, step, length;
};

// Every line of the grid, and for each cell the 4 lines it belongs to (one per direction).
struct LineTables {
    std::array<GridLine, 112> lines{};
    std::array<std::array<int, 4>, SearchBoard::CELL_COUNT> linesOf{};

    LineTables() {
        const auto onGrid = [](int index) { return SearchBoard::positionOf(index).isValid(); };
        int count = 0;
        for (int direction = 0; direction < 4; ++direction) {
            const int step = SearchBoard::LINE_STEPS[direction];
            for (int start = 0; start < SearchBoard::CELL_COUNT; ++start) {
                if (!onGrid(start) || onGrid(start - step)) continue;  // not the first cell of a line
                GridLine line{start, step, 0};
                for (int index = start; onGrid(index); index += step, ++line.length) linesOf[index][direction] = count;
                lines[count++] = line;
            }
        }
    }
};

// One random number per (cell, color) and per (color, pairs captured): a position's hash is the XOR
// of the numbers of what it contains, so placing or removing a stone is a single XOR.
struct ZobristKeys {
    std::array<std::array<std::uint64_t, 3>, SearchBoard::CELL_COUNT> cell{};
    std::array<std::array<std::uint64_t, 16>, 3> captures{};
    std::uint64_t whiteToMove;

    ZobristKeys() {
        std::mt19937_64 random(0x676f6d6f6b75);  // fixed seed: the same keys at every run
        for (auto& colors : cell)
            for (std::uint64_t& key : colors) key = random();
        for (auto& counts : captures)
            for (std::uint64_t& key : counts) key = random();
        whiteToMove = random();
    }
};

const ZobristKeys& zobrist() {
    static const ZobristKeys instance;
    return instance;
}

const LineTables& tables() {
    static const LineTables instance;
    return instance;
}

void add(SearchBoard::LineValue& total, const SearchBoard::LineValue& value, int sign) {
    total.score += sign * value.score;
    for (int color : {SearchBoard::BLACK, SearchBoard::WHITE}) {
        total.fours[color] += sign * value.fours[color];
        total.fives[color] += sign * value.fives[color];
    }
}

}  // namespace

SearchBoard::SearchBoard(const Board& board) {
    m_cells.fill(WALL);
    for (Position pos : ALL_POSITIONS) m_cells[indexOf(pos)] = EMPTY;
    for (Position pos : ALL_POSITIONS)
        if (const Cell cell = board.getCell(pos); cell != Cell::EMPTY) put(indexOf(pos), static_cast<int>(cell));
    setCaptures(BLACK, board.getCaptures(Player::BLACK));
    setCaptures(WHITE, board.getCaptures(Player::WHITE));
}

std::uint64_t SearchBoard::hash(int colorToMove) const {
    return colorToMove == WHITE ? m_hash ^ zobrist().whiteToMove : m_hash;
}

void SearchBoard::setCaptures(int color, int count) {
    const auto key = [&](int n) { return zobrist().captures[color][std::min(n / 2, 15)]; };
    m_hash ^= key(m_captures[color]) ^ key(count);
    m_captures[color] = count;
}

int SearchBoard::countCapturedPairs(int index, int color) const {
    int pairs = 0;
    for (int step : LINE_STEPS)
        pairs += flanksPair(m_cells, index, step, color) + flanksPair(m_cells, index, -step, color);
    return pairs;
}

bool SearchBoard::isDoubleThree(int index, int color) const {
    const auto cellAt = [&](Position pos) { return static_cast<Cell>(m_cells[indexOf(pos)]); };
    return Rules::isDoubleThree(cellAt, positionOf(index), static_cast<Player>(color));
}

SearchBoard::Move SearchBoard::place(int index, int color) {
    Move move{index, color};
    put(index, color);
    for (int line : LINE_STEPS) {
        for (int step : {line, -line}) {
            if (!flanksPair(m_cells, index, step, color)) continue;
            for (int captured : {index + step, index + 2 * step}) {
                lift(captured);
                move.captured[move.capturedCount++] = captured;
            }
        }
    }
    setCaptures(color, m_captures[color] + move.capturedCount);
    return move;
}

void SearchBoard::undo(const Move& move) {
    setCaptures(move.color, m_captures[move.color] - move.capturedCount);
    for (int i = 0; i < move.capturedCount; ++i) put(move.captured[i], opponentOf(move.color));
    lift(move.index);
}

int SearchBoard::evaluate(int color) const {
    const int opponent = opponentOf(color);
    const auto captureScore = [&](int c) { return CAPTURE_SCORE[std::min(m_captures[c] / 2, 5)]; };
    return (color == BLACK ? m_total.score : -m_total.score) + captureScore(color) - captureScore(opponent);
}

SearchBoard::LineValue SearchBoard::evaluateFromScratch() const {
    LineValue total;
    for (int line = 0; line < static_cast<int>(m_lines.size()); ++line) add(total, scanLine(line), 1);
    return total;
}

void SearchBoard::put(int index, int color) {
    m_cells[index] = static_cast<std::uint8_t>(color);
    m_hash ^= zobrist().cell[index][color];
    addNear(index, 1);
    refreshLines(index);
}

void SearchBoard::lift(int index) {
    m_hash ^= zobrist().cell[index][m_cells[index]];
    m_cells[index] = EMPTY;
    addNear(index, -1);
    refreshLines(index);
}

// The cell `index` changed: scans its 4 lines again and updates the total.
void SearchBoard::refreshLines(int index) {
    for (int line : tables().linesOf[index]) {
        add(m_total, m_lines[line], -1);
        m_lines[line] = scanLine(line);
        add(m_total, m_lines[line], 1);
    }
}

// Slides a window of 5 cells along the line, counting the stones of each color inside it.
SearchBoard::LineValue SearchBoard::scanLine(int line) const {
    const GridLine& l = tables().lines[line];
    LineValue value;
    std::array<int, 3> inside{};  // stones in the window, by cell value (EMPTY counted too)
    for (int i = 0; i < l.length; ++i) {
        ++inside[m_cells[l.start + i * l.step]];
        if (i >= Gomoku::WIN_LENGTH) --inside[m_cells[l.start + (i - Gomoku::WIN_LENGTH) * l.step]];
        if (i < Gomoku::WIN_LENGTH - 1 || (inside[BLACK] > 0) == (inside[WHITE] > 0)) continue;  // empty or mixed
        const int color = inside[BLACK] > 0 ? BLACK : WHITE;
        const int stones = inside[color];
        value.score += (color == BLACK ? 1 : -1) * WINDOW_SCORE[stones];
        value.fours[color] += (stones == 4);
        value.fives[color] += (stones == 5);
    }
    return value;
}

// One more (or one less) stone near every cell within CANDIDATE_REACH of `index`.
void SearchBoard::addNear(int index, int delta) {
    const int x = index % WIDTH, y = index / WIDTH;
    for (int ny = std::max(1, y - CANDIDATE_REACH); ny <= std::min(WIDTH - 2, y + CANDIDATE_REACH); ++ny)
        for (int nx = std::max(1, x - CANDIDATE_REACH); nx <= std::min(WIDTH - 2, x + CANDIDATE_REACH); ++nx) {
            const int cell = ny * WIDTH + nx;
            m_near[cell] = static_cast<std::uint8_t>(m_near[cell] + delta);
            if (std::abs(nx - x) <= 1 && std::abs(ny - y) <= 1)
                m_adjacent[cell] = static_cast<std::uint8_t>(m_adjacent[cell] + delta);
        }
}
