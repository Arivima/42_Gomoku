#pragma once

#include <SFML/Graphics.hpp>

#include "app/session.hpp"
#include "rendering/draw_utils.hpp"
#include "rendering/start_screen.hpp"
#include "ui/palette.hpp"
#include "ui/ui_state.hpp"

// Window, main loop and input. The game itself lives in Session; drawing in the renderers.
class GomokuApp {
public:
    GomokuApp();
    void run();

private:
    sf::RenderWindow m_window;
    sf::Font m_font;
    sf::Texture m_disc = Draw::makeDiscTexture();
    Palette m_palette = Palette::dark();
    bool m_isDark = true;

    bool m_onStartScreen = true;
    StartScreen m_startScreen;
    Session m_session;
    ViewState m_view;

    void processEvents();
    void handleEvent(const sf::Event& event);
    void keepAspectRatio(sf::Vector2u size);
    void handleStartScreenEvent(const sf::Event& event);
    void handlePopupEvent(const sf::Event& event);
    void handleGameEvent(const sf::Event& event);
    void handleKey(sf::Keyboard::Key key);
    void handleBoardClick(sf::Vector2f point);

    void startGame(const GameConfig& config);
    void showOutcome(const MoveResult& result);
    void setPopup(Popup popup, const std::string& message = "");
    void scrollHistory(int delta);

    bool wantsAnalysis() const;
    bool hasPendingWork() const;
    void update();
    void render();
};
