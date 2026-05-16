#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>

#include "ui/palette.hpp"
#include "ui/ui_state.hpp"

class PanelRenderer {
public:
    PanelRenderer(const sf::Font& font, const Palette& palette);

    void setEmojiFont(const sf::Font& f) { m_emojiFont = &f; }
    void draw(sf::RenderWindow& window, const UIState& state) const;

    // ── Public layout constant (used by GomokuApp for board centering) ────────
    static constexpr float PANEL_X = 810.f;

private:
    const sf::Font& m_font;
    const sf::Font* m_emojiFont = nullptr;
    const Palette& m_palette;

    // ── Panel text ────────────────────────────────────────────────────────────
    static constexpr const char* TITLE_TEXT = "Gomoku";

    // ── Panel geometry ────────────────────────────────────────────────────────
    static constexpr float PANEL_WIDTH = 380.f;
    static constexpr float PANEL_PADDING = 15.f;

    // ── Vertical rhythm ───────────────────────────────────────────────────────
    static constexpr float ROW_HEIGHT = 24.f;
    static constexpr float SEP_MARGIN = 6.f;           // space on each side of separator
    static constexpr float SEP_BLOCK = 13.f;           // SEP_MARGIN + 1 + SEP_MARGIN
    static constexpr float TITLE_BLOCK_HEIGHT = 40.f;  // title text + underline
    static constexpr float DEBUG_SUB_GAP = 4.f;        // gap before debug rows in stats block

    // ── Starting Y ────────────────────────────────────────────────────────────
    static constexpr float Y_PANEL_START = 15.f;

    // ── Font sizes (consistent: two sizes only below the title) ──────────────
    static constexpr unsigned int FONT_SIZE_TITLE = 22u;
    static constexpr unsigned int FONT_SIZE_BODY = 14u;   // labels, values, section headers
    static constexpr unsigned int FONT_SIZE_SMALL = 13u;  // stats table, PV moves
    static constexpr unsigned int FONT_SIZE_TURN = 15u;

    // ── Turn button ───────────────────────────────────────────────────────────
    static constexpr float TURN_BUTTON_HEIGHT = 44.f;
    static constexpr float TURN_STONE_RADIUS = 10.f;
    static constexpr float TURN_STONE_PAD = 20.f;

    // ── Captures section ──────────────────────────────────────────────────────
    static constexpr float CAPTURE_STONE_RADIUS = 7.f;
    static constexpr float CAPTURE_COL_X = 110.f;
    static constexpr float CAPTURE_COL_GAP = 55.f;
    static constexpr float CAPTURE_TEXT_OFFSET = 12.f;

    // ── Stats table column X positions (offset from PANEL_X) ─────────────────
    static constexpr float STATS_COL_LAST = 70.f;
    static constexpr float STATS_COL_MIN = 140.f;
    static constexpr float STATS_COL_MAX = 210.f;
    static constexpr float STATS_COL_AVG = 280.f;

    // ── Warning box ───────────────────────────────────────────────────────────
    static constexpr float WARNING_HEIGHT = 110.f;
    static constexpr float WARNING_PADDING_X = 10.f;
    static constexpr float WARNING_PADDING_TOP = 8.f;
    static constexpr float WARNING_BODY_Y = 32.f;
    static constexpr float WARNING_BODY_Y2 = 52.f;
    static constexpr float WARNING_OUTLINE_WIDTH = 2.f;
    static constexpr std::size_t WARNING_WRAP_LENGTH = 40u;

    // ── Info row label/value column split ─────────────────────────────────────
    static constexpr float INFO_COLUMN_X = 150.f;

    // ── Separator ────────────────────────────────────────────────────────────
    static constexpr float SEPARATOR_HEIGHT = 1.f;

    void drawBackground(sf::RenderWindow& window) const;
    void drawTitle(sf::RenderWindow& window, float y) const;
    void drawSeparator(sf::RenderWindow& window, float y) const;
    void drawTurnButton(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawModeSection(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawCaptures(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawStatsSection(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawPVSection(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawWarningBox(sf::RenderWindow& window, const UIState& state, float y) const;
    void drawCellInfo(sf::RenderWindow& window, const UIState& state, float y) const;

    void drawInfoRow(sf::RenderWindow& window, float y, const std::string& label, const std::string& value,
                     sf::Color valueColor) const;
    void drawText(sf::RenderWindow& window, const std::string& text, unsigned int size, sf::Vector2f pos,
                  sf::Color color) const;
    void drawSmallCircle(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color fill,
                         sf::Color outline) const;

    std::string gameModeStr(GameMode mode) const;
    std::string openingRuleStr(OpeningRule rule) const;
};
