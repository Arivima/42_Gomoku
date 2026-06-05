#include "app.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

static constexpr const char* COL_LABELS = "ABCDEFGHIJKLMNOPQRS";
static constexpr const char* ENDGAME_MSG = "Player aligned five stones — opponent may still break the line by capture.";

GomokuApp::GomokuApp()
    : m_window(sf::VideoMode({WINDOW_W, WINDOW_H}), WINDOW_TITLE),
      m_palette(Palette::dark()),
      m_boardRenderer(m_palette),
      m_panelRenderer(m_font, m_palette),
      m_bottomBar(m_font, m_palette),
      m_popupRenderer(m_font, m_palette),
      m_startScreen(m_font, m_palette) {
    m_window.setFramerateLimit(FRAMERATE);
    loadFont();
    loadCatTextures();
    m_boardRenderer.setBoardOffset(BOARD_OFFSET_X, BOARD_OFFSET_Y);
}

void GomokuApp::run() {
    while (m_window.isOpen()) {
        processEvents();
        update();
        buildUIState();
        render();
    }
}

void GomokuApp::loadCatTextures() {
    static const char* DECO_PATHS[] = {
        "assets/images/cat_pink.png",
        "assets/images/cat_purple.png",
        "assets/images/cat_pastel.png",
    };
    bool ok = true;
    if (!m_catBlackTex.loadFromFile("assets/images/cat_black.png")) ok = false;
    if (!m_catWhiteTex.loadFromFile("assets/images/cat_white.png")) ok = false;
    m_catDecoTextures.clear();
    for (const char* p : DECO_PATHS) {
        sf::Texture t;
        if (t.loadFromFile(p)) m_catDecoTextures.push_back(std::move(t));
    }
    m_catTexturesLoaded = ok;
    if (m_catTexturesLoaded) {
        m_boardRenderer.setCatTextures(&m_catBlackTex, &m_catWhiteTex);
    }
}

void GomokuApp::loadFont() {
    if (!m_font.openFromFile(FONT_PATH)) std::cerr << "Warning: Could not load font\n";

    std::vector<std::string> emojiPaths = {
        "assets/fonts/NotoEmoji-Regular.ttf",
        "assets/fonts/NotoEmoji[wght].ttf",
    };
    if (const char* home = std::getenv("HOME")) {
        emojiPaths.push_back(std::string(home) + "/Library/Fonts/NotoEmoji[wght].ttf");
        emojiPaths.push_back(std::string(home) + "/Library/Fonts/NotoEmoji-Regular.ttf");
        emojiPaths.push_back(std::string(home) + "/Library/Fonts/Noto Emoji.ttf");
    }
    bool emojiLoaded = false;
    for (const auto& path : emojiPaths) {
        if (std::filesystem::exists(path) && m_emojiFont.openFromFile(path)) {
            emojiLoaded = true;
            break;
        }
    }
    if (!emojiLoaded) {
        std::cerr << "Info: Emoji font not found. Install with: "
                     "brew install --cask font-noto-emoji\n";
        return;
    }
    m_panelRenderer.setEmojiFont(m_emojiFont);
    m_bottomBar.setEmojiFont(m_emojiFont);
    m_popupRenderer.setEmojiFont(m_emojiFont);
    m_startScreen.setEmojiFont(m_emojiFont);
}

void GomokuApp::processEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
            return;
        }

        if (const auto* re = event->getIf<sf::Event::Resized>()) {
            unsigned w = re->size.x;
            unsigned h = re->size.y;
            const float ratio = static_cast<float>(w) / static_cast<float>(h);
            if (ratio > ASPECT_RATIO + 0.01f)
                w = static_cast<unsigned>(h * ASPECT_RATIO);
            else if (ratio < ASPECT_RATIO - 0.01f)
                h = static_cast<unsigned>(w / ASPECT_RATIO);
            if (w != re->size.x || h != re->size.y) m_window.setSize({w, h});
        }

        if (m_appState == AppState::START_SCREEN) {
            m_startScreen.handleEvent(*event, m_window);
            if (m_startScreen.isStartRequested()) startGame(m_startScreen.getConfig());
            continue;
        }

        if (m_uiState.activePopup != UIState::ActivePopup::NONE) {
            const bool isHistory = (m_uiState.activePopup == UIState::ActivePopup::HISTORY);
            if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) {
                if (isHistory && kp->code == sf::Keyboard::Key::Up) {
                    --m_historyScrollOffset;
                } else if (isHistory && kp->code == sf::Keyboard::Key::Down) {
                    ++m_historyScrollOffset;
                } else {
                    m_activePopup = UIState::ActivePopup::NONE;
                    m_popupMessage.clear();
                }
            } else if (const auto* ws = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (isHistory) m_historyScrollOffset -= static_cast<int>(ws->delta);
            } else if (event->is<sf::Event::MouseButtonPressed>()) {
                m_activePopup = UIState::ActivePopup::NONE;
                m_popupMessage.clear();
            }
            continue;
        }

        if (const auto* mp = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mp->button == sf::Mouse::Button::Left) handleMouseClick(mp->position);
        }

        if (const auto* mm = event->getIf<sf::Event::MouseMoved>()) handleMouseMove(mm->position);

        if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) handleKeyPress(kp->code);
    }
}

void GomokuApp::handleMouseClick(sf::Vector2i mousePos) {
    if (m_game.isGameOver()) return;

    const sf::Vector2f logicalPos = m_window.mapPixelToCoords(mousePos);
    const Position boardPos = m_boardRenderer.screenToBoard(logicalPos);
    if (!boardPos.isValid()) return;

    MoveResult result = m_game.makeMove(boardPos);

    if (!result.success) {
        m_activePopup = UIState::ActivePopup::ILLEGAL_MOVE;
        m_popupMessage = failReasonStr(result.failReason);
    } else if (m_game.isGameOver()) {
        m_activePopup = UIState::ActivePopup::GAME_OVER;
        m_popupMessage = buildGameOverMessage();
    } else if (result.endgameCaptureActive) {
        m_activePopup = UIState::ActivePopup::ENDGAME_CAPTURE;
        m_popupMessage = ENDGAME_MSG;
    }
}

void GomokuApp::handleMouseMove(sf::Vector2i mousePos) {
    const sf::Vector2f logicalPos = m_window.mapPixelToCoords(mousePos);
    const Position boardPos = m_boardRenderer.screenToBoard(logicalPos);
    if (boardPos.isValid() && m_game.getBoard().getCell(boardPos) == Cell::EMPTY)
        m_hoverPos = boardPos;
    else
        m_hoverPos = std::nullopt;
}

void GomokuApp::handleKeyPress(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::R:
            m_appState = AppState::START_SCREEN;
            m_startScreen.reset();
            m_activePopup = UIState::ActivePopup::NONE;
            break;
        case sf::Keyboard::Key::Q:
            m_window.close();
            break;
        case sf::Keyboard::Key::C:
            m_coachEnabled = !m_coachEnabled;
            break;
        case sf::Keyboard::Key::K:
            m_isCatMode = !m_isCatMode;
            if (m_isCatMode) {
                m_isRainbow = false;
                m_isDogMode = false;
                m_floatingDogs.clear();
                m_palette = Palette::cat();
                // Spawn floating cats
                m_floatingCats.clear();
                std::srand(static_cast<unsigned>(std::time(nullptr)));
                const int decoCount = m_catDecoTextures.empty() ? 0 : static_cast<int>(m_catDecoTextures.size());
                for (int i = 0; i < 20; ++i) {
                    FloatingCat fc;
                    fc.pos = {static_cast<float>(std::rand() % WINDOW_W), static_cast<float>(std::rand() % WINDOW_H)};
                    fc.vel = {(std::rand() % 100 - 50) / 30.f, (std::rand() % 100 - 50) / 30.f};
                    fc.size = 40.f + std::rand() % 50;
                    fc.angle = static_cast<float>(std::rand() % 360);
                    fc.angularVel = (std::rand() % 20 - 10) / 10.f;
                    fc.textureIdx = (decoCount > 0) ? (std::rand() % decoCount) : -1;
                    m_floatingCats.push_back(fc);
                }
            } else {
                m_palette = m_isDark ? Palette::dark() : Palette::light();
                m_floatingCats.clear();
            }
            break;
        case sf::Keyboard::Key::G:
            m_isDogMode = !m_isDogMode;
            if (m_isDogMode) {
                m_isRainbow = false;
                m_isCatMode = false;
                m_floatingCats.clear();
                m_palette = Palette::dog();
                // Spawn floating dogs (primitive fallback, textureIdx=-1)
                m_floatingDogs.clear();
                std::srand(static_cast<unsigned>(std::time(nullptr)));
                for (int i = 0; i < 20; ++i) {
                    FloatingCat fd;
                    fd.pos = {static_cast<float>(std::rand() % WINDOW_W), static_cast<float>(std::rand() % WINDOW_H)};
                    fd.vel = {(std::rand() % 100 - 50) / 30.f, (std::rand() % 100 - 50) / 30.f};
                    fd.size = 40.f + std::rand() % 50;
                    fd.angle = static_cast<float>(std::rand() % 360);
                    fd.angularVel = (std::rand() % 20 - 10) / 10.f;
                    fd.textureIdx = -1;
                    m_floatingDogs.push_back(fd);
                }
            } else {
                m_palette = m_isDark ? Palette::dark() : Palette::light();
                m_floatingDogs.clear();
            }
            break;
        case sf::Keyboard::Key::D:
            m_debugEnabled = !m_debugEnabled;
            break;
        case sf::Keyboard::Key::Z:
            m_game.undoMove();
            if (m_game.getGameMode() == GameMode::HUMAN_VS_AI) m_game.undoMove();
            m_activePopup = UIState::ActivePopup::NONE;
            break;
        case sf::Keyboard::Key::A:
            m_game.redoMove();
            if (m_game.getGameMode() == GameMode::HUMAN_VS_AI) m_game.redoMove();
            m_activePopup = UIState::ActivePopup::NONE;
            break;
        case sf::Keyboard::Key::P:
            m_isRainbow = false;
            m_isDark = !m_isDark;
            m_palette = m_isDark ? Palette::dark() : Palette::light();
            break;
        case sf::Keyboard::Key::Enter:
            m_isRainbow = !m_isRainbow;
            if (m_isRainbow)
                m_rainbowClock.restart();
            else
                m_palette = m_isDark ? Palette::dark() : Palette::light();
            break;
        case sf::Keyboard::Key::I:
            m_activePopup = UIState::ActivePopup::RULES;
            break;
        case sf::Keyboard::Key::H:
            m_activePopup = UIState::ActivePopup::HISTORY;
            m_historyScrollOffset = 0;
            break;
        default:
            break;
    }
}

void GomokuApp::startGame(const StartConfig& cfg) {
    m_game.setGameMode(cfg.mode);
    m_game.setOpeningRule(cfg.openingRule);
    m_humanColor = cfg.humanColor;
    m_game.reset();
    m_aiStats.reset();
    m_coachEnabled = false;
    m_debugEnabled = false;
    m_hoverPos = std::nullopt;
    m_activePopup = UIState::ActivePopup::NONE;
    m_popupMessage.clear();
    m_appState = AppState::PLAYING;
}

void GomokuApp::update() {
    if (m_appState != AppState::PLAYING) return;
    if (m_game.isGameOver()) return;
    if (m_activePopup != UIState::ActivePopup::NONE) return;
    if (m_game.getGameMode() != GameMode::HUMAN_VS_AI) return;
    if (m_game.getCurrentPlayer() == m_humanColor) return;

    // Ask the AI for the best legal move (depth-1 heuristic).
    // rankMoves already filters illegal positions (double-three, occupied, etc.)
    // so the first result is always safe to play.
    Player aiPlayer = m_game.getCurrentPlayer();

    auto t0 = std::chrono::steady_clock::now();
    auto ranked = m_aiEngine.rankMoves(m_game, aiPlayer, 1);
    auto t1 = std::chrono::steady_clock::now();

    if (ranked.empty()) return;

    MoveResult result = m_game.makeMove(ranked[0].first);
    if (!result.success) return;

    float ms = std::chrono::duration<float, std::milli>(t1 - t0).count();
    m_aiStats.record(ms, 1);

    if (m_game.isGameOver()) {
        m_activePopup = UIState::ActivePopup::GAME_OVER;
        m_popupMessage = buildGameOverMessage();
    } else if (result.endgameCaptureActive) {
        m_activePopup = UIState::ActivePopup::ENDGAME_CAPTURE;
        m_popupMessage = ENDGAME_MSG;
    }
}

void GomokuApp::buildUIState() {
    m_uiState = UIState{};
    const GomokuBoard& board = m_game.getBoard();

    if (auto last = board.getLastMove()) m_uiState.overlays.push_back({*last, UIState::OverlayKind::LAST_MOVE});

    // Coach mode: threat, forbidden, and suggestion overlays
    if (m_coachEnabled && !m_game.isGameOver()) {
        // Orange rings: opponent threats + vulnerable pairs
        for (const auto& p : m_game.getThreatCells(m_game.getCurrentPlayer()))
            m_uiState.overlays.push_back({p, UIState::OverlayKind::THREAT});

        // Red rings: cells where current player's move would be a double-three
        for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y) {
            for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x) {
                Position p{x, y};
                if (board.getCell(p) == Cell::EMPTY && m_game.checkMoveValidity(p) == MoveFailReason::DOUBLE_THREE)
                    m_uiState.overlays.push_back({p, UIState::OverlayKind::FORBIDDEN});
            }
        }

        // Green rings: top 3 suggested moves for the current player
        auto top3 = m_aiEngine.rankMoves(m_game, m_game.getCurrentPlayer(), 3);
        for (const auto& [pos, score] : top3)
            m_uiState.overlays.push_back({pos, UIState::OverlayKind::COACH_SUGGESTION});
    }

    m_uiState.hoverPos = m_hoverPos;
    m_uiState.gameMode = m_game.getGameMode();
    m_uiState.openingRule = m_game.getOpeningRule();
    m_uiState.humanColor = m_humanColor;
    m_uiState.coachEnabled = m_coachEnabled;
    m_uiState.debugEnabled = m_debugEnabled;
    m_uiState.catMode = m_isCatMode;
    m_uiState.dogMode = m_isDogMode;
    m_uiState.currentPlayer = m_game.getCurrentPlayer();
    m_uiState.blackCaptures = board.getBlackCaptures();
    m_uiState.whiteCaptures = board.getWhiteCaptures();

    if (m_game.getGameMode() == GameMode::HUMAN_VS_AI && m_aiStats.snapshot().lastMs > 0.f)
        m_uiState.aiStats = m_aiStats.snapshot();

    // Debug data: heatmap + top candidates (always when debug on), search trace (HvAI only)
    if (m_debugEnabled && !m_game.isGameOver()) {
        Player debugPlayer = m_game.getCurrentPlayer();

        m_uiState.heatMap.assign(GomokuBoard::BOARD_SIZE * GomokuBoard::BOARD_SIZE, -1.f);
        for (int dy = 0; dy < GomokuBoard::BOARD_SIZE; ++dy) {
            for (int dx = 0; dx < GomokuBoard::BOARD_SIZE; ++dx) {
                Position p{dx, dy};
                if (board.getCell(p) == Cell::EMPTY)
                    m_uiState.heatMap[dy * GomokuBoard::BOARD_SIZE + dx] = m_aiEngine.evalCell(board, p, debugPlayer);
            }
        }

        m_uiState.topCandidates = m_aiEngine.rankMoves(m_game, debugPlayer, 5);

        if (m_game.getGameMode() == GameMode::HUMAN_VS_AI) {
            UIState::SearchTrace trace;
            trace.nodesEvaluated = static_cast<int>(
                std::count_if(m_uiState.heatMap.begin(), m_uiState.heatMap.end(), [](float s) { return s >= 0.f; }));
            trace.cutoffs = 0;
            trace.branchFactor = 0.f;
            if (!m_uiState.topCandidates.empty()) trace.pv.push_back(m_uiState.topCandidates[0].first);
            m_uiState.searchTrace = std::move(trace);
        }
    }

    m_uiState.isGameOver = m_game.isGameOver();
    m_uiState.turnLabel = buildTurnLabel();

    if (m_activePopup == UIState::ActivePopup::ENDGAME_CAPTURE)
        m_uiState.warningMessage = "Endgame capture rule activated!";

    if (m_coachEnabled && m_hoverPos.has_value()) m_uiState.hoveredCellInfo = buildCellInfo(*m_hoverPos);

    // Build move history entries for the History popup
    {
        const bool isAiMode = (m_game.getGameMode() == GameMode::HUMAN_VS_AI);
        auto raw = m_game.getMoveHistory();
        m_uiState.moveHistory.reserve(raw.size());
        for (const auto& e : raw) {
            // Timestamp string "YYYYMMDD HH:MM"
            auto tt = std::chrono::system_clock::to_time_t(e.timestamp);
            std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm, &tt);
#else
            localtime_r(&tt, &tm);
#endif
            std::ostringstream oss;
            oss << std::put_time(&tm, TIMESTAMP_FMT);

            const bool isBlack = (e.player == Player::BLACK);
            std::string playerLabel;
            if (isAiMode)
                playerLabel = (e.player == m_humanColor) ? "Human" : "AI";
            else
                playerLabel = isBlack ? "Player 1" : "Player 2";

            std::string coord(1, COL_LABELS[e.pos.x]);
            coord += std::to_string(e.pos.y + 1);

            std::string event;
            if (e.capturedCount > 0) event = "captures " + std::to_string(e.capturedCount);

            m_uiState.moveHistory.push_back(
                {e.moveNumber, oss.str(), playerLabel, isBlack ? "Black" : "White", coord, event});
        }
        // Clamp scroll offset
        const int maxOffset =
            std::max(0, static_cast<int>(m_uiState.moveHistory.size()) - PopupRenderer::HISTORY_VISIBLE_ROWS);
        m_historyScrollOffset = std::max(0, std::min(m_historyScrollOffset, maxOffset));
        m_uiState.historyScrollOffset = m_historyScrollOffset;
    }

    m_uiState.activePopup = m_activePopup;
    m_uiState.popupMessage = m_popupMessage;
}

UIState::CellInfo GomokuApp::buildCellInfo(Position pos) const {
    std::string coord(1, COL_LABELS[pos.x]);
    coord += std::to_string(pos.y + 1);

    auto reason = m_game.checkMoveValidity(pos);
    bool legal = (reason == MoveFailReason::NONE);

    float score = m_aiEngine.evalCell(m_game.getBoard(), pos, m_game.getCurrentPlayer());

    return {coord, legal, legal ? "" : failReasonStr(reason), score};
}

std::string GomokuApp::buildTurnLabel() const {
    if (m_game.isGameOver()) {
        if (m_game.getStatus() == GameStatus::DRAW) return "Draw!";
        return std::string(m_game.getStatus() == GameStatus::BLACK_WINS ? "Black" : "White") + " wins!";
    }
    const bool isBlack = m_game.getCurrentPlayer() == Player::BLACK;
    if (m_game.getGameMode() == GameMode::HUMAN_VS_HUMAN) return isBlack ? "Player 1 (Black)" : "Player 2 (White)";
    const bool isAiTurn = (m_game.getCurrentPlayer() != m_humanColor);
    return std::string(isAiTurn ? "AI" : "Human") + (isBlack ? " (Black)" : " (White)");
}

std::string GomokuApp::failReasonStr(MoveFailReason r) const {
    switch (r) {
        case MoveFailReason::OCCUPIED:
            return "That cell is already occupied.";
        case MoveFailReason::OUT_OF_BOUNDS:
            return "Move is outside the board.";
        case MoveFailReason::DOUBLE_THREE:
            return "Forbidden: double-three.";
        default:
            return "Illegal move.";
    }
}

std::string GomokuApp::buildGameOverMessage() const {
    const auto& info = m_game.getWinInfo();
    if (!info.has_value()) return "The board is full — draw!";
    const std::string winner = (info->winner == Player::BLACK) ? "Black" : "White";
    if (info->byCaptureWin) return winner + " wins by capture! (10 stones)";
    return winner + " wins by alignment!";
}

void GomokuApp::render() {
    if (m_isRainbow) m_palette = Palette::rainbow(m_rainbowClock.getElapsedTime().asSeconds());
    m_window.clear(m_palette.boardBackground);

    if (m_appState == AppState::START_SCREEN) {
        m_startScreen.draw(m_window);
    } else {
        m_boardRenderer.drawBoard(m_window, m_font);
        m_boardRenderer.drawStones(m_window, m_game.getBoard(), m_font, m_coachEnabled, m_uiState.catMode,
                                   m_uiState.dogMode, m_emojiFont.getInfo().family.empty() ? nullptr : &m_emojiFont);
        if (m_uiState.debugEnabled && !m_uiState.heatMap.empty())
            m_boardRenderer.drawDebugHeatmap(m_window, m_uiState, m_font);
        m_boardRenderer.drawOverlays(m_window, m_uiState);
        m_boardRenderer.drawHover(m_window, m_uiState);
        m_panelRenderer.draw(m_window, m_uiState);
        m_bottomBar.draw(m_window);
        m_popupRenderer.draw(m_window, m_uiState);

        // Cat mode: draw + animate floating cats
        if (m_isCatMode) {
            for (auto& fc : m_floatingCats) {
                fc.pos += fc.vel;
                fc.angle += fc.angularVel;
                if (fc.pos.x < -80.f) fc.pos.x = static_cast<float>(WINDOW_W) + 80.f;
                if (fc.pos.x > static_cast<float>(WINDOW_W) + 80.f) fc.pos.x = -80.f;
                if (fc.pos.y < -80.f) fc.pos.y = static_cast<float>(WINDOW_H) + 80.f;
                if (fc.pos.y > static_cast<float>(WINDOW_H) + 80.f) fc.pos.y = -80.f;

                if (fc.textureIdx >= 0 && fc.textureIdx < static_cast<int>(m_catDecoTextures.size())) {
                    // Draw sprite
                    sf::Sprite sprite(m_catDecoTextures[fc.textureIdx]);
                    auto ts = m_catDecoTextures[fc.textureIdx].getSize();
                    float scale = fc.size / static_cast<float>(std::max(ts.x, ts.y));
                    sprite.setScale({scale, scale});
                    sprite.setOrigin({ts.x / 2.f, ts.y / 2.f});
                    sprite.setPosition(fc.pos);
                    sprite.setRotation(sf::degrees(fc.angle));
                    sprite.setColor(sf::Color(255, 255, 255, 180));
                    m_window.draw(sprite);
                } else {
                    // Fallback: draw primitive cat shape floating
                    // (reuse BoardRenderer logic via a simple circle + ears drawn here)
                    const float r = fc.size * 0.4f;
                    sf::CircleShape head(r);
                    head.setOrigin({r, r});
                    head.setPosition(fc.pos);
                    head.setFillColor(sf::Color(255, 20, 147, 180));
                    m_window.draw(head);
                }
            }
        }

        // Dog mode: draw + animate floating dogs (primitive)
        if (m_isDogMode) {
            for (auto& fd : m_floatingDogs) {
                fd.pos += fd.vel;
                fd.angle += fd.angularVel;
                if (fd.pos.x < -80.f) fd.pos.x = static_cast<float>(WINDOW_W) + 80.f;
                if (fd.pos.x > static_cast<float>(WINDOW_W) + 80.f) fd.pos.x = -80.f;
                if (fd.pos.y < -80.f) fd.pos.y = static_cast<float>(WINDOW_H) + 80.f;
                if (fd.pos.y > static_cast<float>(WINDOW_H) + 80.f) fd.pos.y = -80.f;

                // Primitive floating dog: round head + floppy ears
                const float r = fd.size * 0.4f;
                // Body (head)
                sf::CircleShape head(r);
                head.setOrigin({r, r});
                head.setPosition(fd.pos);
                head.setFillColor(sf::Color(100, 70, 160, 180));
                m_window.draw(head);
                // Left floppy ear (rectangle)
                sf::RectangleShape earL({r * 0.55f, r * 0.9f});
                earL.setOrigin({r * 0.55f, 0.f});
                earL.setPosition({fd.pos.x - r * 0.7f, fd.pos.y - r * 0.4f});
                earL.setFillColor(sf::Color(80, 50, 130, 180));
                m_window.draw(earL);
                // Right floppy ear (rectangle)
                sf::RectangleShape earR({r * 0.55f, r * 0.9f});
                earR.setOrigin({0.f, 0.f});
                earR.setPosition({fd.pos.x + r * 0.7f, fd.pos.y - r * 0.4f});
                earR.setFillColor(sf::Color(80, 50, 130, 180));
                m_window.draw(earR);
            }
        }
    }

    m_window.display();
}
