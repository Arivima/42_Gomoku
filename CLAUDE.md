# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build Commands

```bash
make            # compile → ./Gomoku (also: make Gomoku)
make run        # compile + launch the game
make test       # compile + run all Google Test cases → bin/GomokuTests
make clean      # remove obj/
make fclean     # remove obj/, bin/ and ./Gomoku
make re         # fclean + all (needed after changing compiler flags: objects don't track them)
```

Run a single test or test class:
```bash
./bin/GomokuTests --gtest_filter=GameEndgameTest.*
./bin/GomokuTests --gtest_filter=BoardTest.InitialBoardIsEmpty
```

## Dependencies

- **SFML 3.x** — `brew install sfml` (auto-detected via `brew --prefix sfml`)
- **Google Test** — `brew install googletest` (only needed for `make test`)
- **g++** with C++17, `-O2 -Wall -Wextra -Werror`; `clang-format` runs in the pre-commit hook (`make install-hooks`)

## Architecture

Layers, each only depending on the ones below it:

```
rendering/ (SFML)   drawBoard / drawPanel / drawBottomBar / drawPopup, StartScreen  ← read UIState only
ui/                  buildUIState(Session, ViewState) → UIState, Labels, Palette
app/                 GomokuApp (window, loop, input) owns Session (game flow, no SFML)
ai/                  AiEngine::scoreMoves → MoveScores, bestMove, selectSuggestions
core/  (no SFML)     Board (grid + captures), Rules (free functions), Game (turn, status, history)
```

**Main loop:** `update()` (AI / analysis) → `render()` (builds `UIState`, then draws) → `processEvents()`, which sleeps in `waitEvent()` when `Session::hasPendingWork()` is false (no redraw while idle).

### core/
| File | Role |
|------|------|
| `types.hpp` | `Player`, `Cell`, `Position` (`isValid`, `moved`), `DIRECTIONS`, `opponent()` |
| `board.hpp` | 19×19 cells + capture counters, nothing else |
| `rules.hpp` | `checkMove`, `applyMove`/`revertMove`, `findCaptures`, `isDoubleThree`, `findFive*`, `hasEndgameCapture`, `findThreats` |
| `game.hpp` | `makeMove` (validate → apply → resolve), `undoMove`/`redoMove` with exact state snapshots, move history |

Tests set up positions on a `Board` with `place()` (`tests/test_helpers.hpp`), then build `Game game(board, toMove)`.

### ai/
Minimax engine, one brick per file (README section "Comment l'IA réfléchit" explains each in French):
`search_board` (padded board, exact place/undo with captures, candidate cells, Zobrist hash, incremental
evaluation by windows of 5 per line), `move_generator` (rates candidates, forced answers to threats, beam),
`search` (negamax alpha-beta, iterative deepening to depth 10 within 400 ms, endgame-capture aware),
`transposition_table` (fixed size, shared across moves). `AiEngine::search(board, player, progress)` returns
`SearchOutcome {scores best first, expected line}` and fills the shared `SearchProgress`; `SearchLimits`
lets tests search shallow without a clock. Double-three is only checked at the root (via `Rules`).
`bestMove()` is the first move; `selectSuggestions()` keeps the moves within 10% of |best| (5 at most);
`pickColor()` is the AI's Swap / Swap2 color choice.

### app/
- `Session`: config (mode `HUMAN_VS_HUMAN` / `HUMAN_VS_AI` / `AI_VS_AI`, human seat, opening rule), human/AI turns (moves and color choices), undo/redo that skip back to the human's turn against the AI, AI timing stats.
  - The AI search runs in a background thread (`std::async`), one per position, at most one at a time, tagged with a position version so stale results are dropped and told to stop. `update(wantAnalysis, aiMayPlay)` is called every frame: it collects the search, drops the moves `Game` refuses, starts the needed one, and plays the AI move (fallback: `Game::findLegalMoveNear(center)`).
  - Each finished search is a `SearchResult {scores, ms, depth, nodes}`; `getLiveSearch()` reads the running one. `getAnalysis()` (current position, nullptr until ready) feeds the coach and the hotseat timer; `getLastAiSearch()` (the search the AI played from) feeds the debug view against the AI; `getHints()` (forbidden cells, threats, endgame saving captures) is computed once per position.
- `GomokuApp`: SFML window (logical 1200×820, aspect ratio kept on resize), event routing, popups via `ViewState`.

### ui/ and rendering/
- `ui/ui_state.hpp`: `UIState` (per-frame snapshot), `ViewState` (interface-only state: toggles, hover, popup, scroll) and `buildUIState()`.
- `Labels` holds every user-facing string; `Palette` every color (dark/light).
- `rendering/renderers.hpp` declares the 4 renderers; `layout.hpp` holds all shared geometry and `boardToScreen` / `screenToBoard`; `draw_utils.hpp` the drawing helpers, `RenderContext {target, font, palette, disc}` and `ShapeBatch` (rects + anti-aliased discs in one draw call — use it for anything drawn in quantity).

## Game Rules (Ninuki-renju variant)

- **Win:** 5+ consecutive stones OR 10 captured opponent stones (5 pairs)
- **Captures:** `X O O X` removes the two O's; only exact pairs are captured; moving into a flanked spot is safe
- **Endgame capture:** a five wins only if the opponent cannot break it by a capture (or, with 8 captures already, reach 10 by any capture); otherwise the opponent gets exactly one turn to do it
- **Double-three:** a move creating ≥2 free-threes is illegal unless it captures. A free-three is three stones that one more stone turns into an open four (`.XXXX.`)
- **Opening rules:** `STANDARD`, `PRO` (centre, then Black's 2nd stone ≥ 3 away), `SWAP`, `SWAP2` (color choice after
  3 or 5 stones). Players are `Seat`s (FIRST / SECOND), colors follow from the choices kept in `Game`'s state.

## UI conventions

- The whole interface is in **French**; every string derived from game data lives in `ui/labels.*`.
- Font: Open Sans. Four text styles only (`Layout::FONT_TITLE`, `FONT_HEADING`, `FONT_TEXT` in white for values
  and in gray for labels). No middle dots or dashes as separators in UI text; write key names out.
- Board marks go by shape (see `Palette` and the README legend): lines = alignments, crosses = captures,
  ring = threatening stones, no-entry = forbidden move, numbered discs = moves (green coach, gray debug),
  dot = last move. The bottom bar legend must list every mark shown.
- Always visible: turn, players, captures `n / 10`, AI timer (last move and average, red above 500 ms), last
  move, winning line, captured stones, a five that can still be broken. Coach (`C`, on by default in hotseat
  because the subject requires suggestions there): suggestions with what their score means, threats, forbidden
  cells, saving captures, move numbers. Debug (`D`): live search, studied moves, expected line.
  Per-move search time, depth and positions are in the history popup (`H`).
- `README.md` (French) is the evaluation guide: keep its mandatory/bonus tables, legend and shortcuts in sync.

## Key Keyboard Shortcuts (runtime)

| Key | Action |
|-----|--------|
| Click | Play a stone |
| `R` | Back to the start screen |
| `Escape` | Quit (closes the popup instead when one is open) |
| `Left` / `Right` | Undo / Redo (against the AI: back to / forward to the human's turn) |
| `C` | Toggle coach mode |
| `D` | Toggle debug view |
| `I` | Rules popup |
| `H` | Move history popup (`Up` / `Down` or wheel to scroll) |
| `P` | Toggle dark/light theme |
| `Space` | Pause / resume (AI vs AI) |
| `Enter` / `K` / `G` | Hidden themes: rainbow / cats / dogs (`rendering/easter_eggs`) |
