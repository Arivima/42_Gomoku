#include "ai/search_board.hpp"

#include <algorithm>

namespace {

// True when `color` playing `index` flanks a pair along `step`:  index, opponent, opponent, color.
template <typename Cells>
bool flanksPair(const Cells& cells, int index, int step, int color) {
    const int opponent = SearchBoard::opponentOf(color);
    return cells[index + step] == opponent && cells[index + 2 * step] == opponent && cells[index + 3 * step] == color;
}

}  // namespace

SearchBoard::SearchBoard(const Board& board) {
    m_cells.fill(WALL);
    for (Position pos : ALL_POSITIONS) m_cells[indexOf(pos)] = EMPTY;
    for (Position pos : ALL_POSITIONS)
        if (const Cell cell = board.getCell(pos); cell != Cell::EMPTY) put(indexOf(pos), static_cast<int>(cell));
    m_captures[BLACK] = board.getCaptures(Player::BLACK);
    m_captures[WHITE] = board.getCaptures(Player::WHITE);
}

int SearchBoard::countCapturedPairs(int index, int color) const {
    int pairs = 0;
    for (int step : LINE_STEPS)
        pairs += flanksPair(m_cells, index, step, color) + flanksPair(m_cells, index, -step, color);
    return pairs;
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
    m_captures[color] += move.capturedCount;
    return move;
}

void SearchBoard::undo(const Move& move) {
    m_captures[move.color] -= move.capturedCount;
    for (int i = 0; i < move.capturedCount; ++i) put(move.captured[i], opponentOf(move.color));
    lift(move.index);
}

void SearchBoard::put(int index, int color) {
    m_cells[index] = static_cast<std::uint8_t>(color);
    addNear(index, 1);
}

void SearchBoard::lift(int index) {
    m_cells[index] = EMPTY;
    addNear(index, -1);
}

// One more (or one less) stone near every cell within CANDIDATE_REACH of `index`.
void SearchBoard::addNear(int index, int delta) {
    const int x = index % WIDTH, y = index / WIDTH;
    for (int ny = std::max(1, y - CANDIDATE_REACH); ny <= std::min(WIDTH - 2, y + CANDIDATE_REACH); ++ny)
        for (int nx = std::max(1, x - CANDIDATE_REACH); nx <= std::min(WIDTH - 2, x + CANDIDATE_REACH); ++nx)
            m_near[ny * WIDTH + nx] = static_cast<std::uint8_t>(m_near[ny * WIDTH + nx] + delta);
}
