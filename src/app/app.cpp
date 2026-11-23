#include "app/app.hpp"

#include <algorithm>
#include <stdexcept>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"
#include "ui/labels.hpp"

namespace {

constexpr const char* WINDOW_TITLE = "Gomoku";
constexpr const char* FONT_PATH = "assets/fonts/Roboto-VariableFont_wdth,wght.ttf";
constexpr unsigned FRAMERATE = 60u;
constexpr float ASPECT_RATIO = Layout::WINDOW_W / Layout::WINDOW_H;
constexpr float ASPECT_TOLERANCE = 0.01f;
constexpr float SCREEN_CHROME_H = 150.f;  // menu bar + title bar + dock, generously
constexpr float MIN_WINDOW_SCALE = 0.6f;
const sf::Time AI_VS_AI_PACE = sf::milliseconds(400);  // at least this long between two AI moves

}  // namespace

// The window at its logical size, or smaller with the same proportions when the screen is too
// short for it (menu bar, title bar and dock take room): the bottom bar must not be cut off.
sf::VideoMode GomokuApp::windowMode() {
    const float room = static_cast<float>(sf::VideoMode::getDesktopMode().size.y) - SCREEN_CHROME_H;
    const float scale = std::clamp(room / Layout::WINDOW_H, MIN_WINDOW_SCALE, 1.f);
    return sf::VideoMode(
        {static_cast<unsigned>(Layout::WINDOW_W * scale), static_cast<unsigned>(Layout::WINDOW_H * scale)});
}

GomokuApp::GomokuApp() : m_window(windowMode(), WINDOW_TITLE) {
    m_window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {Layout::WINDOW_W, Layout::WINDOW_H})));
    m_window.setFramerateLimit(FRAMERATE);
    // Without its font the interface would be blank: better to stop and say how to fix it.
    if (!m_font.openFromFile(FONT_PATH))
        throw std::runtime_error(std::string("police introuvable (") + FONT_PATH +
                                 "). Lancez ./Gomoku depuis la racine du projet.");
}

void GomokuApp::run() {
    while (m_window.isOpen()) {
        update();
        render();
        processEvents();  // sleeps until the next event when idle
    }
}

// ── Input ────────────────────────────────────────────────────────────────────

// With nothing to compute, sleep until the next event instead of redrawing 60 times per second.
void GomokuApp::processEvents() {
    if (!hasPendingWork() && !m_eggs.isActive())
        if (const std::optional event = m_window.waitEvent()) handleEvent(*event);
    while (const std::optional event = m_window.pollEvent()) handleEvent(*event);
}

void GomokuApp::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>())
        m_window.close();
    else if (const auto* resized = event.getIf<sf::Event::Resized>())
        keepAspectRatio(resized->size);
    else if (m_onStartScreen)
        handleStartScreenEvent(event);
    else if (m_view.popup != Popup::NONE)
        handlePopupEvent(event);
    else
        handleGameEvent(event);
}

// The view keeps its logical size, so the window must keep its proportions.
void GomokuApp::keepAspectRatio(sf::Vector2u size) {
    sf::Vector2u fitted = size;
    const float ratio = static_cast<float>(size.x) / static_cast<float>(size.y);
    if (ratio > ASPECT_RATIO + ASPECT_TOLERANCE)
        fitted.x = static_cast<unsigned>(size.y * ASPECT_RATIO);
    else if (ratio < ASPECT_RATIO - ASPECT_TOLERANCE)
        fitted.y = static_cast<unsigned>(size.x / ASPECT_RATIO);
    if (fitted != size) m_window.setSize(fitted);
}

void GomokuApp::handleStartScreenEvent(const sf::Event& event) {
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::Escape) {
        m_window.close();
        return;
    }
    const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
    if (!click || click->button != sf::Mouse::Button::Left) return;
    if (const auto config = m_startScreen.handleClick(m_window.mapPixelToCoords(click->position))) startGame(*config);
}

// Any key or click closes the popup; the history popup also scrolls.
void GomokuApp::handlePopupEvent(const sf::Event& event) {
    const bool isHistory = (m_view.popup == Popup::HISTORY);
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (isHistory && key->code == sf::Keyboard::Key::Up)
            scrollHistory(-1);
        else if (isHistory && key->code == sf::Keyboard::Key::Down)
            scrollHistory(1);
        else
            setPopup(Popup::NONE);
    } else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (isHistory) scrollHistory(-static_cast<int>(wheel->delta));
    } else if (event.is<sf::Event::MouseButtonPressed>()) {
        setPopup(Popup::NONE);
    }
}

void GomokuApp::handleGameEvent(const sf::Event& event) {
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) handleBoardClick(m_window.mapPixelToCoords(click->position));
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const Position cell = Layout::screenToBoard(m_window.mapPixelToCoords(moved->position));
        m_view.hoverPos = cell.isValid() ? std::optional<Position>(cell) : std::nullopt;
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        handleKey(key->code);
    }
}

void GomokuApp::handleKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    switch (key) {
        case Key::R:
            m_startScreen.reset();
            m_onStartScreen = true;
            break;
        case Key::Escape:
            m_window.close();
            break;
        case Key::C:
            m_view.coachEnabled = !m_view.coachEnabled;
            break;
        case Key::D:
            m_view.debugEnabled = !m_view.debugEnabled;
            break;
        case Key::Left:
        case Key::Right:
            key == Key::Left ? m_session.undo() : m_session.redo();
            m_view.paused = isAiVsAi();  // between AIs, step through the game move by move
            break;
        case Key::Space:
            m_view.paused = isAiVsAi() && !m_view.paused;
            break;
        case Key::P:
            m_isDark = !m_isDark;
            m_palette = m_isDark ? Palette::dark() : Palette::light();
            break;
        case Key::I:
            setPopup(Popup::RULES);
            break;
        case Key::H:
            setPopup(Popup::HISTORY);
            break;
        default:
            m_eggs.handleKey(key);
            break;
    }
}

void GomokuApp::handleBoardClick(sf::Vector2f point) {
    const Game& game = m_session.getGame();
    if (game.getChooser()) {  // Swap / Swap2: the click answers the color choice
        const std::vector<ColorChoice> options = game.getChoiceOptions();
        if (const auto button = choiceButtonAt(point, options.size())) m_session.chooseColor(options[*button]);
        return;
    }
    const Position cell = Layout::screenToBoard(point);
    if (!cell.isValid() || m_session.getGame().isGameOver()) return;
    if (const auto result = m_session.playHuman(cell)) showOutcome(*result);
}

// ── Actions ──────────────────────────────────────────────────────────────────

void GomokuApp::startGame(const GameConfig& config) {
    m_session.start(config);
    m_view = ViewState{};
    // The subject requires move suggestions in hotseat mode: the coach starts on there.
    m_view.coachEnabled = (config.mode == GameMode::HUMAN_VS_HUMAN);
    m_onStartScreen = false;
}

// Opens the popup a move calls for, if any.
void GomokuApp::showOutcome(const MoveResult& result) {
    const Game& game = m_session.getGame();
    if (!result.success())
        setPopup(Popup::ILLEGAL_MOVE, Labels::failReason(result.failReason) + ".");
    else if (game.isGameOver())
        setPopup(Popup::GAME_OVER, Labels::gameOver(game));
    else if (result.endgameCaptureActive)
        setPopup(Popup::ENDGAME_CAPTURE, Labels::ENDGAME_CAPTURE_MESSAGE);
}

void GomokuApp::setPopup(Popup popup, const std::string& message) {
    m_view.popup = popup;
    m_view.popupMessage = message;
    m_view.historyScroll = 0;
}

void GomokuApp::scrollHistory(int delta) {
    const int moves = static_cast<int>(m_session.getGame().getMoveHistory().size());
    const int maxScroll = std::max(0, moves - Layout::HISTORY_VISIBLE_ROWS);
    m_view.historyScroll = std::clamp(m_view.historyScroll + delta, 0, maxScroll);
}

// ── Frame ────────────────────────────────────────────────────────────────────

// With an AI, the debug view reuses the AI's own search: only the coach needs another one.
bool GomokuApp::wantsAnalysis() const {
    return m_view.coachEnabled || (m_view.debugEnabled && !involvesAi(m_session.getConfig().mode));
}

// Between two AIs, moves are spaced out so they can be followed, and Space pauses the game.
bool GomokuApp::aiMayPlay() const {
    return !isAiVsAi() || (!m_view.paused && m_sinceAiMove.getElapsedTime() >= AI_VS_AI_PACE);
}

// The game only moves on while no popup is open.
bool GomokuApp::hasPendingWork() const {
    if (m_onStartScreen || m_view.popup != Popup::NONE) return false;
    const bool aisPlaying = isAiVsAi() && !m_view.paused && !m_session.getGame().isGameOver();
    return aisPlaying || m_session.hasPendingWork(wantsAnalysis());
}

void GomokuApp::update() {
    if (m_onStartScreen || m_view.popup != Popup::NONE) return;
    if (const auto result = m_session.update(wantsAnalysis(), aiMayPlay())) {
        m_sinceAiMove.restart();
        showOutcome(*result);
    }
}

void GomokuApp::render() {
    const Palette palette = m_eggs.palette(m_palette);
    m_window.clear(palette.boardBackground);
    const RenderContext ctx{m_window, m_font, palette, m_disc, m_eggs.stoneImages()};

    if (m_onStartScreen) {
        m_startScreen.draw(ctx);
    } else {
        const UIState state = buildUIState(m_session, m_view);
        drawBoard(ctx, state);
        drawPanel(ctx, state);
        drawBottomBar(ctx, state);
        m_eggs.drawDecorations(ctx);
        drawPopup(ctx, state);
    }
    m_window.display();
}
