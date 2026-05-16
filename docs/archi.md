# Gomoku — Architecture & User Flow

## 1. System Overview (C4 Container)

```mermaid
graph TD
  Player(["Player\nhuman · mouse & keyboard"])

  subgraph App["GomokuApp — SFML Window 1200x820"]
    SS["StartScreen\nmode · color · opening rule"]
    EL["Event Loop\n60 FPS · processEvents · update · render"]
    GM["Game\nrules · validation · win · undo/redo"]
    BRD["GomokuBoard\n19x19 state · captures · history"]
    AI["AiEngine\ndepth-1 heuristic · stateless"]
    UIS["UIState\nimmutable per-frame snapshot"]
    REN["Renderers x5\nBoard · Panel · BottomBar · Popup · StartScreen"]
    PAL["Palette\ndark/light color tokens"]
  end

  Player -->|"mouse clicks"| SS
  Player -->|"mouse + keyboard"| EL
  EL -->|"makeMove / undo / redo / reset"| GM
  GM -->|"placeStone / removeStone"| BRD
  EL -->|"rankMoves when AI turn"| AI
  AI -.->|"reads const&"| GM
  EL -->|"buildUIState each frame"| UIS
  UIS -->|"read-only each frame"| REN
  PAL -.->|"color tokens"| REN
  REN -->|"draws to screen"| Player
```

---

## 2. Layer Diagram

```mermaid
graph TD
  subgraph Rendering["Rendering Layer (read-only)"]
    BR[BoardRenderer]
    PR[PanelRenderer]
    BB[BottomBarRenderer]
    POP[PopupRenderer]
    SS[StartScreen]
  end

  subgraph UI["UI / Snapshot Layer"]
    UIS[UIState\nimmutable frame snapshot]
    PAL[Palette\ndark/light colors]
    STATS[AiStatsAccumulator]
  end

  subgraph App["Application Layer"]
    APP[GomokuApp\nevent loop · window · AI scheduling]
  end

  subgraph Core["Core Layer (pure logic)"]
    GM[Game\nrules · validation · win · undo/redo]
    AIE[AiEngine\nstateless heuristic]
    BRD[GomokuBoard\n19×19 state · captures · history]
  end

  APP -->|owns| GM
  APP -->|owns| AIE
  APP -->|builds each frame| UIS
  APP -->|owns| PAL
  APP -->|owns| STATS

  GM -->|owns| BRD
  AIE -->|reads const&| GM

  UIS -->|consumed by| BR
  UIS -->|consumed by| PR
  UIS -->|consumed by| BB
  UIS -->|consumed by| POP

  PAL -.->|colors| BR
  PAL -.->|colors| PR
  PAL -.->|colors| BB
  PAL -.->|colors| POP

  style Core fill:#1e3a5f,color:#fff
  style App fill:#2d5a27,color:#fff
  style UI fill:#5a4020,color:#fff
  style Rendering fill:#4a1e5a,color:#fff
```

---

## 3. Class Relationships

```mermaid
classDiagram
  class GomokuBoard {
    -Cell m_board[19][19]
    -Player m_currentPlayer
    -int m_blackCaptures
    -int m_whiteCaptures
    -vector~Position~ m_moveHistory
    +placeStone(pos, player) bool
    +removeStone(pos) bool
    +getCell(pos) Cell
    +addCapture(player, count)
    +switchPlayer()
    +getMoveHistory() vector~Position~
    +getLastMove() optional~Position~
  }

  class Game {
    -GomokuBoard m_board
    -GameStatus m_status
    -optional~WinInfo~ m_winInfo
    -GameMode m_gameMode
    -OpeningRule m_openingRule
    -vector~MoveEntry~ m_undoStack
    -vector~MoveEntry~ m_redoStack
    -bool m_endgamePending
    +makeMove(pos) MoveResult
    +undoMove() bool
    +redoMove() bool
    +checkMoveValidity(pos) MoveFailReason
    +getThreatCells(player) vector~Position~
    +reset()
    +getBoard() GomokuBoard&
    +getStatus() GameStatus
    +getWinInfo() optional~WinInfo~
  }

  class AiEngine {
    +evalCell(board, pos, player) float
    +rankMoves(game, player, topN) list~Position~
  }

  class GomokuApp {
    -sf::RenderWindow m_window
    -Game m_game
    -AiEngine m_aiEngine
    -UIState m_uiState
    -Palette m_palette
    -AiStatsAccumulator m_aiStats
    -BoardRenderer m_boardRenderer
    -PanelRenderer m_panelRenderer
    -BottomBarRenderer m_bottomBar
    -PopupRenderer m_popupRenderer
    -StartScreen m_startScreen
    -AppState m_appState
    -ActivePopup m_activePopup
    +run()
    -processEvents()
    -update()
    -buildUIState()
    -render()
  }

  class UIState {
    +vector~CellOverlay~ overlays
    +optional~Position~ hoverPos
    +GameMode gameMode
    +Player currentPlayer
    +int blackCaptures
    +int whiteCaptures
    +bool coachEnabled
    +bool debugEnabled
    +ActivePopup activePopup
    +string popupMessage
    +optional~CellInfo~ hoveredCellInfo
    +vector~MoveHistoryEntry~ moveHistory
    +optional~AiStats~ aiStats
  }

  class Palette {
    +sf::Color boardBg
    +sf::Color gridLine
    +sf::Color stoneBlack
    +sf::Color stoneWhite
    +sf::Color lastMove
    +sf::Color forbidden
    +sf::Color threat
    +sf::Color suggestion
  }

  GomokuApp "1" *-- "1" Game
  GomokuApp "1" *-- "1" AiEngine
  GomokuApp "1" *-- "1" UIState
  GomokuApp "1" *-- "1" Palette
  Game "1" *-- "1" GomokuBoard
  AiEngine ..> Game : reads const&
  GomokuApp ..> UIState : builds each frame
```

---

## 4. Per-Frame Game Loop

```mermaid
sequenceDiagram
  participant OS as OS / SFML
  participant App as GomokuApp
  participant Game
  participant AI as AiEngine
  participant UIS as UIState
  participant Ren as Renderers

  loop 60 FPS
    OS->>App: poll events (mouse, keyboard, window)
    App->>App: processEvents()
    Note over App: translate input to game actions

    alt AI turn (HUMAN_VS_AI mode)
      App->>AI: rankMoves(game, aiPlayer, topN=1)
      AI-->>App: best move + score
      App->>Game: makeMove(bestMove)
      Game-->>App: MoveResult
    end

    App->>UIS: buildUIState()
    Note over UIS: overlays, hover info, popups, move history

    App->>Ren: render(uiState)
    Ren->>OS: window.display()
  end
```

---

## 5. User Input → Game State Flow

```mermaid
flowchart TD
  A([User Action]) --> B{App State?}

  B -->|START_SCREEN| C[StartScreen.handleEvent]
  C --> D{Start button?}
  D -->|Yes| E[startGame: set mode, color, rule]
  D -->|No| F[Update button selection]

  B -->|PLAYING| G{Popup active?}
  G -->|Yes| H{Key/click event}
  H -->|Escape / any key| I[Close popup]
  H -->|Up / Down / Wheel| J[Scroll history]

  G -->|No| K{Event type?}

  K -->|Mouse click| L[screenToBoard coords]
  L --> M[game.makeMove]
  M --> N{Valid?}
  N -->|No| O[Show ILLEGAL_MOVE popup]
  N -->|Yes| P[Update board + captures]
  P --> Q{Game over?}
  Q -->|Yes| R[Show GAME_OVER popup]
  Q -->|Endgame pending| S[Show ENDGAME_CAPTURE popup]
  Q -->|No| T[Switch player]

  K -->|Mouse move| U[Update hoverPos]
  U --> V{Over board cell?}
  V -->|Yes| W[Set m_hoverPos\nbuildCellInfo if coach on]
  V -->|No| X[Clear hoverPos]

  K -->|Key press| Y{Key?}
  Y -->|Z Undo| Z1[game.undoMove]
  Y -->|A Redo| Z2[game.redoMove]
  Y -->|C| Z3[Toggle coach mode]
  Y -->|D| Z4[Toggle debug overlay]
  Y -->|P| Z5[Toggle dark/light theme]
  Y -->|H| Z6[Show HISTORY popup]
  Y -->|I| Z7[Show RULES popup]
  Y -->|R| Z8[Reset → START_SCREEN]
  Y -->|Q| Z9[Quit app]
```

---

## 6. Move Validation (makeMove internals)

```mermaid
flowchart TD
  Start([makeMove pos]) --> OOB{Out of bounds?}
  OOB -->|Yes| E1[return FAIL: OUT_OF_BOUNDS]
  OOB -->|No| OCC{Cell occupied?}
  OCC -->|Yes| E2[return FAIL: OCCUPIED]
  OCC -->|No| DT{Double-three\ncheck}

  DT --> DTP[Place stone tentatively]
  DTP --> DTC[Count free-threes at pos]
  DTC --> DT2{≥2 free-threes\nand no capture?}
  DT2 -->|Yes| DTE[Remove tentative stone]
  DTE --> E3[return FAIL: DOUBLE_THREE]
  DT2 -->|No| Place[Place stone permanently]

  Place --> Cap[Detect captures\nopponent pairs flanked by own]
  Cap --> Cap2{Captures found?}
  Cap2 -->|Yes| RemPair[Remove captured stones\nincrement capture count]
  Cap2 -->|No| WinCap

  RemPair --> WinCap{10 pairs captured?}
  WinCap -->|Yes| CW[CAPTURE_WIN\nset status]
  CW --> Done

  WinCap -->|No| Win5{5+ in a row?}
  Win5 -->|No| Draw{Board full?}
  Win5 -->|Yes| EndgCheck{Opponent can\nbreak by capture?}

  EndgCheck -->|Yes| Endg[Set endgamePending\nopponent gets one move]
  EndgCheck -->|No| AlignWin[WIN_BY_ALIGNMENT\nset status]
  Endg --> SwitchP
  AlignWin --> Done

  Draw -->|Yes| DrawEnd[DRAW status]
  Draw -->|No| SwitchP[Switch player]

  SwitchP --> Done([return MoveResult: success])
  DrawEnd --> Done
```

---

## 7. Game State Machine

```mermaid
stateDiagram-v2
  [*] --> StartScreen : app launch

  StartScreen --> Playing : Start button clicked\n(StartConfig applied)

  state Playing {
    [*] --> BlackTurn
    BlackTurn --> WhiteTurn : valid move (black)
    WhiteTurn --> BlackTurn : valid move (white)
    BlackTurn --> BlackTurn : illegal move (popup shown)
    WhiteTurn --> WhiteTurn : illegal move (popup shown)
    BlackTurn --> EndgamePending : black aligns 5\nwhite can capture
    WhiteTurn --> EndgamePending : white aligns 5\nblack can capture
    EndgamePending --> GameOver : capture attempt fails / no capture
    EndgamePending --> GameOver : successful break by capture
    BlackTurn --> GameOver : alignment or 10 captures
    WhiteTurn --> GameOver : alignment or 10 captures
  }

  GameOver --> StartScreen : R key (restart)
  Playing --> StartScreen : R key (restart)
  StartScreen --> [*] : Q key / window close
  Playing --> [*] : Q key / window close
```

---

## 8. UIState Build Pipeline

```mermaid
flowchart LR
  subgraph Sources["Data Sources (Game state)"]
    G1[game.getStatus]
    G2[game.getBoard]
    G3[game.getWinInfo]
    G4[m_hoverPos]
    G5[m_coachEnabled\nm_debugEnabled]
    G6[m_aiStats]
    G7[m_activePopup]
  end

  subgraph Build["buildUIState()"]
    B1[Copy game metadata\nmode, rule, player, captures]
    B2[Add LAST_MOVE overlay]
    B3{Coach\nenabled?}
    B4[Add THREAT overlays]
    B5[Add FORBIDDEN overlays]
    B6[Add COACH_SUGGESTION overlays]
    B7{Hovering\n+ coach on?}
    B8[buildCellInfo\ncoord, legal?, aiScore]
    B9[Build MoveHistoryEntries]
    B10[Set activePopup + message]
  end

  subgraph Consumers["Renderers (read-only)"]
    R1[BoardRenderer\ngrid, stones, overlays, hover]
    R2[PanelRenderer\nmode, captures, AI stats, turn]
    R3[BottomBarRenderer\nlegend + shortcuts]
    R4[PopupRenderer\nillegal / endgame / gameover\nrules / history]
  end

  Sources --> Build
  B1 --> B2 --> B3
  B3 -->|Yes| B4 --> B5 --> B6 --> B7
  B3 -->|No| B7
  B7 -->|Yes| B8 --> B9
  B7 -->|No| B9
  B9 --> B10

  Build --> R1
  Build --> R2
  Build --> R3
  Build --> R4
```

---

## 9. Rendering Layout

```mermaid
graph TD
  subgraph Window["SFML Window — 1200 × 820 px"]
    subgraph Board["Board area — 760 × 760 px"]
      Grid[Grid 19×19\n40 px cell size]
      Stones[Stones\nblack / white circles]
      Overlays[Overlays\nlast-move · forbidden · threat · suggestion]
      Hover[Hover ghost\nsemi-transparent stone]
    end
    subgraph Panel["Right panel — 390 px wide (x=810)"]
      Title[Gomoku title]
      ModeInfo[Game mode + opening rule]
      Captures[Capture counts B / W]
      AIStats[AI stats table\nms · depth]
      TurnBtn[Turn indicator]
      Warning[Endgame warning box]
      CellInfo[Hovered cell info\n coord · legal · score]
    end
    subgraph BottomBar["Bottom bar — 36 px (y=784)"]
      Legend[Ring legend\nlast · forbidden · threat · suggestion]
      Shortcuts[Keyboard shortcut strip]
    end
  end

  style Board fill:#1a3a1a,color:#ccc
  style Panel fill:#1a1a3a,color:#ccc
  style BottomBar fill:#2a2a2a,color:#ccc
```
