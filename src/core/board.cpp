#include "core/board.hpp"

Cell Board::getCell(Position pos) const {
    if (!pos.isValid()) return Cell::EMPTY;
    return m_cells[pos.y * SIZE + pos.x];
}

void Board::setCell(Position pos, Cell cell) {
    Cell& target = m_cells[pos.y * SIZE + pos.x];
    if (target == Cell::EMPTY && cell != Cell::EMPTY) ++m_stoneCount;
    if (target != Cell::EMPTY && cell == Cell::EMPTY) --m_stoneCount;
    target = cell;
}

int Board::getCaptures(Player player) const { return player == Player::BLACK ? m_blackCaptures : m_whiteCaptures; }

void Board::addCaptures(Player player, int count) {
    if (player == Player::BLACK)
        m_blackCaptures += count;
    else if (player == Player::WHITE)
        m_whiteCaptures += count;
}
