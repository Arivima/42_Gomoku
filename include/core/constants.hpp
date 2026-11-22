#pragma once

namespace Gomoku {
inline constexpr int BOARD_SIZE = 19;
inline constexpr int CELL_COUNT = BOARD_SIZE * BOARD_SIZE;
inline constexpr int WIN_LENGTH = 5;
inline constexpr int CAPTURE_WIN = 10;  // captured stones needed to win (5 pairs)
}  // namespace Gomoku
