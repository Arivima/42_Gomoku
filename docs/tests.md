# Test Strategy

## Overview

81 passing tests, 2 disabled (documenting a known bug). Run with `make test`.

Tests are organised by layer: board primitives first, game rules second. Every rule that `makeMove` enforces has at least one positive and one negative case.

---

## Test setup convention

Two helpers are used throughout:

- `game.getBoard().placeStone(pos, player)` — bypasses all rule validation. Used to pre-populate the board with the position under test.
- `game.makeMove(pos)` — the actual entry point under test. Exercises the full rule pipeline.

The pattern is always: set up via `placeStone`, trigger via `makeMove`, assert on the returned `MoveResult` and game state.

---

## Files

### `board_test.cpp` — 21 tests

Covers `GomokuBoard` in isolation (no game rules):

| Area | What is tested |
|---|---|
| Placement | `placeStone` via coordinates and `Position`; rejects occupied cells and out-of-bounds |
| Removal | `removeStone` removes the cell and pops move history; rejects empty cells |
| Captured-stone helpers | `removeCapturedStone` / `restoreCapturedStone` adjust the cell and `moveCount` but do **not** touch `moveHistory` — critical invariant for undo correctness |
| Counters | `addCapture`, `setCapture` for both players; `getMoveCount`; `isFull` |
| History | `getMoveHistory` preserves insertion order; `getLastMove`; `getMoveNumber` returns 1-based index |
| Board reset | `clear` wipes cells, counters, and move history |
| Bounds | `getCell` on out-of-bounds coordinates returns `EMPTY` (does not crash) |

---

### `game_capture_test.cpp` — 13 tests

Rule: flanking **exactly 2** opponent stones with your own stones on both ends removes them and awards 2 captures. Capture requires the playing stone to complete the flank — it is not retroactive.

| Case | Test |
|---|---|
| 4 directions | `HorizontalCapture`, `VerticalCapture`, `DiagonalCapture_TopLeftBottomRight`, `DiagonalCapture_TopRightBottomLeft` |
| Multiple simultaneous | `SimultaneousCaptureTwoDirections` — one move captures two pairs at once |
| Exactly 2 required | `NoCaptureForThreeOpponentStones`, `NoCaptureForSingleOpponentStone` |
| Not retroactive | `MoveIntoFlankedPosition_IsSafe` — playing between two opponent stones is legal; `CaptureIsNotRetroactive` — flanking from the other side does not capture a single stone |
| Both players | `BothPlayersCanCapture` |
| Win threshold | `CaptureWinAt10Stones`, `WhiteCaptureWinAt10Stones` — 10 stones (5 pairs) wins; `EightCaptures_NoWin` — 8 is not enough (captures come in pairs of 2, so 8 is the highest reachable count below the threshold) |

---

### `game_win_test.cpp` — 12 tests

Rule: aligning **5 or more** own stones in a row (horizontal, vertical, or diagonal) wins immediately.

| Case | Test |
|---|---|
| 4 directions | `HorizontalWin`, `VerticalWin`, `DiagonalWin_TopLeftBottomRight`, `DiagonalWin_TopRightBottomLeft` |
| 6-in-a-row | `SixInARow_StillWins` — win condition is 5+, not exactly 5 |
| 4-in-a-row | `FourInARow_NoWin` |
| Gap in run | `GapInRun_NoWin` — non-contiguous stones do not count |
| Board edge | `WinNearBoardEdge_TopRow`, `WinNearBoardEdge_RightColumn` |
| White player | `WhiteWins_HorizontalWin` |
| WinInfo payload | `WinInfo_StoresCorrectPositions` — confirms the winning stone positions are recorded |
| Game over lock | `NoMoveAfterGameOver` — no move is accepted once the game has ended |

---

### `game_doublethree_test.cpp` — 10 tests

Rule: a move that simultaneously creates **two or more free-three alignments** is illegal, unless the same move also performs a capture.

Free-three patterns (window of 7 centred on the placed stone; E=empty, X=own):

| Type | Pattern |
|---|---|
| 1 | `E X X X E` — three consecutive |
| 2 | `E X X E X E` — pair + isolated stone |
| 3 | `E X E X X E` — isolated stone + pair |

Board edges and opponent stones both act as blockers (non-empty), so patterns that abut the edge or an opponent stone are not free-threes.

| Case | Test |
|---|---|
| Two Type-1 (H+V) | `TwoType1FreeThrees_Rejected` |
| Type-1 H + Type-1 diagonal | `Type1Horizontal_Type1Diagonal_Rejected` |
| Type-2 H + Type-1 V | `Type2Horizontal_Type1Vertical_Rejected` |
| Type-3 H + Type-1 V | `Type3Horizontal_Type1Vertical_Rejected` |
| Only one free-three | `OneFreeThree_Allowed` |
| `checkMoveValidity` query | `CheckMoveValidity_ReportsDoubleThree` — the read-only query matches `makeMove` rejection |
| Capture exception | `DoubleThreeWithCapture_Allowed` — double-three is allowed when the move also captures |
| Edge blocker | `EdgeBlocksFreeThree_MoveAllowed` |
| Opponent-stone blocker | `OpponentStoneBlocksFreeThree` |
| Win takes priority | `OnlyOneDirectionFreeThree_ExistingFourInOther` — a 5-in-a-row is a win, not a double-three |

---

### `game_endgame_test.cpp` — 1 passing + 2 disabled

#### Passing

`FullBoard_Draw` — verifies that `makeMove` sets `GameStatus::DRAW` when the placed stone fills the last cell with no winner. Setup: 360 cells pre-filled with WHITE via `placeStone`; BLACK plays the last cell via `makeMove`. BLACK has one stone (no alignment win); the board is then full → DRAW.

#### Disabled (bug documentation)

`canBreakByCapture()` always returns false for solid 5-in-a-row lines because the flanking check requires one side of each interior pair to be empty, but that cell is always occupied by the aligning player's own stones. The endgame-pending branch in `makeMove` is therefore unreachable, and every 5-in-a-row produces an immediate win.

Two tests are kept disabled with `DISABLED_` prefix to document the intended behaviour:

- `DISABLED_ResponderWinsByCapture_IntendedBehaviour` — if B aligns 5 in a breakable position, W should get one response turn and be able to win by capture.
- `DISABLED_OpponentFailsToBreak_AlignerWins_IntendedBehaviour` — if W fails to break the line, B should win.

Enable these tests when `canBreakByCapture` is fixed.

---

### `game_undo_test.cpp` — 11 tests

`undoMove` / `redoMove` must fully restore board state, capture counters, current player, and game status.

| Case | Test |
|---|---|
| Single undo | `UndoPlacement` |
| Sequential undos | `UndoTwoMoves` |
| Undo captures | `UndoCapture` — restores removed stones and resets the capture counter |
| Undo win | `UndoAfterWin` — clears `winInfo` and resets status to PLAYING |
| Undo capture win | `UndoAfterCaptureWin` |
| Round trip | `UndoRedoRoundTrip` — N undos + N redos reproduces the original state exactly |
| New move clears redo | `RedoClearedAfterNewMove` |
| Empty stack | `UndoOnEmptyStack`, `RedoOnEmptyStack` — return false without crashing |
| Redo restores captures | `RedoRestoresCaptures` |
| Redo restores win | `RedoRestoresWin` |

---

### `game_validity_test.cpp` — 13 tests

`makeMove` and `checkMoveValidity` reject moves before any state change. A failed move must leave the board, player turn, and move count unchanged.

| Area | Tests |
|---|---|
| Out of bounds | `OutOfBounds_NegativeX/Y`, `OutOfBounds_TooLargeX/Y` — all four boundary violations |
| Occupied cell | `Occupied_SameCell` |
| Legal baseline | `LegalMove_EmptyBoard` |
| Side-effect isolation | `FailedMove_DoesNotSwitchPlayer`, `FailedMove_DoesNotIncrementMoveCount` |
| `checkMoveValidity` | `CheckValidity_OutOfBounds`, `CheckValidity_Occupied`, `CheckValidity_DoubleThree`, `CheckValidity_Legal`, `CheckValidity_IsNonDestructive` — the read-only query returns the same reason as `makeMove` and leaves no side effects |

---

## What is not tested

| Area | Reason |
|---|---|
| Opening rules (PRO, SWAP, SWAP2) | Not yet implemented; only STANDARD is active |
| AI engine / `getThreatCells` | AI engine is a stub |
| Endgame capture break | Dead code (`canBreakByCapture` bug); covered by DISABLED tests |
| `Game::reset()` | Trivial wrapper; covered indirectly by board clear tests |
