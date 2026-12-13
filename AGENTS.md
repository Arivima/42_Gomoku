# Agent Instructions for 42_Gomoku

This document outlines the project requirements (from the subject), project decisions, coding standards, and build procedures for the **42_Gomoku** project.

Requirements marked with **(SUBJECT)** come directly from the subject (v3.3). Everything else is a **project decision**.

## Guidelines
- Use engram memory to check existing knowledge before planning or coding a new feature
- If you have a decision to make by yourself, or if you have doubts, you can ask the user for a choice




---

## 1. Project Overview

The goal is to create an AI capable of beating human players at Gomoku **(SUBJECT)**.

- **Language:** C++ (project decision — the subject allows any language).
- **C++ Standard:** C++17 or newer.
- **GUI Library:** SFML (Simple and Fast Multimedia Library). Must be a graphical or ncurses-like library **(SUBJECT)**.
- **Build System:** Makefile **(SUBJECT)**.

### Architecture
- **Core Engine:** Game logic, board representation (19x19 Goban), and rule validation (captures, free-threes, endgame capture).
- **AI Module:** Heuristic evaluation, Min-Max algorithm (with Alpha-Beta pruning or similar), and move generation.
- **Interface:** Graphical interface for user interaction with AI move timer display.

---

## 2. Game Rules (SUBJECT)

### Board & Win Conditions
- Played on a **19x19 Goban**, without limit to the number of stones.
- Two players take turns placing stones of their color on intersections.
- A player wins by aligning **5 or more** stones.

### Captures (Ninuki-renju / Pente variant)
- You can remove a **pair** of your opponent's stones by flanking them with your own stones (e.g., `X O O X` — placing X captures the two O stones).
- Only **pairs** (exactly 2 stones in a row) can be captured, not single stones or more than 2.
- Freed intersections can be played on as if never occupied.
- **You cannot move into a capture:** placing a stone between two opponent stones does not result in your own capture. However, if the opponent later removes an adjacent stone, the position becomes vulnerable.
- **Win by capture:** Capturing **10 of your opponent's stones** (5 pairs) wins the game.

### Endgame Capture
- A player who aligns five stones wins **only if the opponent cannot break the alignment by capturing a pair** from it.
- If the aligning player has already lost 4 pairs and the opponent can capture one more, the **opponent wins by capture**.
- If neither condition applies, the game ends immediately.

### No Double-Threes
- It is **forbidden** to play a move that introduces **two simultaneous free-three alignments**.
- A free-three is an alignment of three stones that, if not immediately blocked, allows for an indefendable alignment of four stones (four stones with two unobstructed extremities).
- A double-three cannot be blocked, hence why it is forbidden.
- **Exception:** It is NOT forbidden to introduce a double-three by capturing a pair.

---

## 3. Game Modes (SUBJECT)

1. **Human vs AI:** The AI must be capable of winning without the human letting it. It must adapt its strategy to the player's moves.
2. **Human vs Human (Hotseat):** Two players on the same computer, with a **move-suggestion feature** powered by the AI.

---

## 4. AI Requirements (SUBJECT)

### Algorithm
- Must use a **Min-Max algorithm** (or documented variant, e.g., Negamax).
- The AI generates a possible-solution tree and chooses the best move according to it.
- An efficient **heuristic function** is required to evaluate terminal nodes. The heuristic is the hardest and most critical part of the project.

### Performance Constraints
- The AI must take **less than 500ms on average** to find a move. Exceeding this **fails the project**.
- The AI must search at least **10 levels deep** in its game tree. Lower depth prevents reaching maximum grade, even if the AI appears to perform well.
- There is no grading scale on performance relative to other students, but lazy implementations (low search depth, naive evaluation) will not receive full marks.

### Debugging
- Implement some form of **debugging/visualization** of the AI's reasoning process. This helps during development and is expected during the defense session.

---

## 5. UI Requirements (SUBJECT)

- A **graphical interface** is mandatory (graphical or ncurses-like library).
- The interface must be at least vaguely pleasing to the eye and easily playable.
- Must display a **timer showing how long the AI takes to find its next move**. No timer = no project validation.

---

## 6. Stability Requirements (SUBJECT)

- The program **must not crash under any circumstances** (including out of memory).
- The program **must not quit unexpectedly**.
- Any crash or unexpected termination results in a grade of **0**.

---

## 7. Build System

### Makefile — Required by Subject
The subject requires a Makefile with the following targets:

- `$(NAME)` / `all` — Builds the executable. The executable **must** be named `Gomoku` (case-sensitive) **(SUBJECT)**.
- `clean` — Removes object files **(SUBJECT)**.
- `fclean` — Removes object files and the executable **(SUBJECT)**.
- `re` — Rebuilds from scratch (`fclean` + `all`) **(SUBJECT)**.
- The Makefile **must not relink** **(SUBJECT)**.

### Additional Targets (Project Convention)
These are not required by the subject but are useful for development:

```bash
make debug    # Compiles with -g -fsanitize=address -DDEBUG
make test     # Builds and runs the test suite
make bonus    # Compiles bonus features (if applicable)
make format   # Runs clang-format on source files
make lint     # Runs clang-tidy or cppcheck on source files
```

---

## 8. Testing

We use **Google Test** as our test framework.

- **Run All Tests:**
  ```bash
  make test
  ```

- **Run a Single Test:**
  ```bash
  ./tests/bin/run_tests --gtest_filter=TestSuite.TestName
  ```
  Example:
  ```bash
  ./tests/bin/run_tests --gtest_filter=BoardTest.DetectsDiagonalWin
  ```

### What to Test
Priority areas for testing:
- **Game rules:** Capture logic, endgame capture, double-three detection, win detection (5+ alignment).
- **Board operations:** Stone placement, move validation, undo/redo.
- **AI correctness:** Heuristic evaluation on known positions, minimax returning expected moves for simple game states.

---

## 9. Code Style and Conventions

### Naming Conventions
- **Classes/Structs:** `PascalCase` (e.g., `GomokuBoard`, `AiSolver`).
- **Functions/Methods:** `camelCase` (e.g., `makeMove`, `evaluatePosition`).
- **Variables:** `camelCase` (e.g., `winningLine`, `searchDepth`).
- **Member Variables:** Prefix with `m_` (e.g., `m_boardSize`, `m_isGameOver`).
- **Constants/Enums:** `SCREAMING_SNAKE_CASE` (e.g., `MAX_DEPTH`, `PLAYER_BLACK`).
- **Files:** `snake_case` (e.g., `game_logic.cpp`, `heuristics.hpp`).

### File Structure
```
src/            # Source files (.cpp)
include/        # Header files (.hpp)
tests/          # Google Test files
assets/         # Textures, fonts, etc. (for GUI)
```

### Header Files
- Use `#pragma once` for include guards.
- Keep implementation in `.cpp` files (except templates).
- Include order:
  1. Related header (e.g., `game_logic.hpp` in `game_logic.cpp`)
  2. Standard library headers (`<vector>`, `<algorithm>`)
  3. Third-party library headers
  4. Project headers (`"include/board.hpp"`)

### Memory Management
- Prefer stack allocation and value semantics.
- Use `std::unique_ptr` when heap allocation is needed.
- Use `std::shared_ptr` only when ownership is truly shared.
- Avoid raw `new`/`delete`.
- Pass objects by `const&` to avoid copies.

### Error Handling
- Use exceptions for unrecoverable errors (e.g., asset loading failure).
- Use `std::optional` for functions that may not return a value.
- **Never let the program crash** — catch and handle all exceptions gracefully.

### Performance
- Mark methods `const` when they don't modify state.
- The AI heuristic/eval function is the critical performance bottleneck. Keep it lightweight — avoid heap allocations inside the search loop.
- Avoid global variables — use dependency injection or pass state explicitly.

---

---

## 11. Key Gotchas

- **No crash, ever.** Grade is 0 on any crash or unexpected quit.
- **AI timer is mandatory.** No timer displayed = project not validated.
- **10-depth minimum.** Lower depth = cannot reach max grade.
- **Heuristic is the hardest part.** Must be accurate, fast, and explainable.
- **Endgame capture nuance:** 5-in-a-row does NOT automatically win if the opponent can break the alignment via capture. This must be implemented correctly.
- **Double-three exception:** Double-threes introduced by capturing a pair are legal.
- **"Can't move into capture":** Placing a stone between two opponent stones is safe. But removing an adjacent stone later makes the position vulnerable.

---

## 12. Bonus Part (SUBJECT)

The bonus part is only evaluated if the mandatory part is **PERFECT** (fully done, no malfunctions).

Potential bonuses (up to 5 considered for evaluation):
- **Rule selection at game start:** Choose which game rules to apply.
- **Starting conditions:** Standard, Pro, Swap, Swap2, and other opening rules.
- Any other interesting/useful bonus features.

---

## 13. Defense Preparation (SUBJECT)

During the defense session, be prepared to:
1. **Thoroughly explain the Min-Max implementation** (or variant). A grader who knows nothing about Minimax must understand your explanation. Failing to explain = no points.
2. **Thoroughly explain the heuristic function.** If you can't explain it well, you don't understand it well enough and won't get points.
3. **Demonstrate correct implementation of all game rules** (captures, endgame capture, double-three prohibition).
4. **Run the program** and have the AI play against the evaluator.
