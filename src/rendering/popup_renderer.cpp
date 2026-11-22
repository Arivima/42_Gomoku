#include "rendering/popup_renderer.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "rendering/layout.hpp"
#include "ui/labels.hpp"

namespace {

constexpr float PADDING = 20.f;
constexpr float TITLE_Y = 18.f;   // from the top of the box
constexpr float FOOTER_Y = 26.f;  // from the bottom of the box

constexpr unsigned FONT_TITLE = 20u;
constexpr unsigned FONT_BODY = 15u;
constexpr unsigned FONT_HINT = 12u;

constexpr sf::Vector2f MESSAGE_SIZE{420.f, 180.f};
constexpr float MESSAGE_BODY_Y = 60.f;
constexpr float MESSAGE_LINE_H = 22.f;
constexpr std::size_t MESSAGE_WRAP = 45;

constexpr sf::Vector2f RULES_SIZE{440.f, 310.f};
constexpr float RULES_FIRST_ROW_Y = 48.f;
constexpr float RULES_LINE_H = 22.f;
constexpr float RULES_GROUP_GAP = 6.f;
constexpr float RULES_VALUE_X = 160.f;

constexpr sf::Vector2f HISTORY_SIZE{620.f, 380.f};
constexpr float HISTORY_HEADER_Y = 52.f;
constexpr float HISTORY_ROWS_Y = 76.f;
constexpr float HISTORY_ROW_H = 20.f;
constexpr float HISTORY_CLOSE_HINT_X = 160.f;  // from the right edge of the box
constexpr std::array<float, 6> HISTORY_COLUMNS = {0.f, 34.f, 170.f, 330.f, 410.f, 460.f};

void drawMessage(const RenderContext& ctx, const std::string& title, const std::string& body, sf::Color accent) {
    const sf::FloatRect box = Draw::popupFrame(ctx, MESSAGE_SIZE, accent);
    const float x = box.position.x + PADDING;
    Draw::text(ctx, title, FONT_TITLE, {x, box.position.y + TITLE_Y}, accent);

    float lineY = box.position.y + MESSAGE_BODY_Y;
    for (const std::string& line : Draw::wrap(body, MESSAGE_WRAP)) {
        Draw::text(ctx, line, FONT_BODY, {x, lineY}, ctx.palette.text);
        lineY += MESSAGE_LINE_H;
    }
    Draw::text(ctx, "Click or press any key to dismiss", FONT_HINT, {x, box.position.y + box.size.y - FOOTER_Y},
               ctx.palette.textSecondary);
}

void drawRules(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    const sf::Color accent = p.accentActive;
    const sf::FloatRect box = Draw::popupFrame(ctx, RULES_SIZE, accent);
    const float labelX = box.position.x + PADDING;
    const float valueX = box.position.x + RULES_VALUE_X;
    Draw::text(ctx, "Rules", FONT_TITLE, {labelX, box.position.y + TITLE_Y}, accent);

    using Row = std::pair<std::string, std::string>;
    std::vector<Row> setup = {{"Game mode:", Labels::gameMode(state.config.mode)}};
    if (state.config.mode == GameMode::HUMAN_VS_AI) {
        const bool humanIsBlack = (state.config.humanColor == Player::BLACK);
        setup.push_back({"Human plays:", humanIsBlack ? "Black (starts first)" : "White (starts second)"});
        setup.push_back({"AI plays:", humanIsBlack ? "White" : "Black (starts first)"});
    } else {
        setup.push_back({"Player 1:", "Black (starts first)"});
        setup.push_back({"Player 2:", "White"});
    }
    setup.push_back({"Opening rule:", Labels::openingRule(state.config.openingRule)});

    const std::vector<Row> rules = {
        {"Win condition:", "5 or more stones in a row"},
        {"Captures:", "Pairs (flanking)"},
        {"Capture win:", "10 stones (5 pairs)"},
        {"Double-three:", "Forbidden"},
        {"Endgame capture:", "Enabled"},
    };

    float y = box.position.y + RULES_FIRST_ROW_Y;
    for (const auto& group : {setup, rules}) {
        for (const auto& [label, value] : group) {
            Draw::text(ctx, label, FONT_BODY, {labelX, y}, p.textSecondary);
            Draw::text(ctx, value, FONT_BODY, {valueX, y}, p.text);
            y += RULES_LINE_H;
        }
        y += RULES_GROUP_GAP;
    }
    Draw::text(ctx, "Press any key to close", FONT_HINT, {labelX, box.position.y + box.size.y - FOOTER_Y},
               p.textSecondary);
}

void drawHistory(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    const sf::Color accent = p.accentWarning;
    const sf::FloatRect box = Draw::popupFrame(ctx, HISTORY_SIZE, accent);
    const float left = box.position.x + PADDING;
    const float top = box.position.y;
    Draw::text(ctx, "Move History", FONT_TITLE, {left, top + TITLE_Y}, accent);

    auto row = [&](float y, const std::array<std::string, 6>& cells, sf::Color color, sf::Color eventColor) {
        for (std::size_t i = 0; i < cells.size(); ++i)
            Draw::text(ctx, cells[i], FONT_HINT, {left + HISTORY_COLUMNS[i], y},
                       i + 1 == cells.size() ? eventColor : color);
    };
    row(top + HISTORY_HEADER_Y, {"#", "Timestamp", "Player", "Color", "Cell", "Event"}, p.textSecondary,
        p.textSecondary);
    Draw::rect(ctx, {{left, top + HISTORY_HEADER_Y + 16.f}, {HISTORY_SIZE.x - 2.f * PADDING, 1.f}}, p.textSecondary);

    const int total = static_cast<int>(state.history.size());
    const int first = state.historyScroll;
    const int last = std::min(first + Layout::HISTORY_VISIBLE_ROWS, total);
    for (int i = first; i < last; ++i) {
        const UIState::HistoryRow& r = state.history[i];
        row(top + HISTORY_ROWS_Y + (i - first) * HISTORY_ROW_H,
            {std::to_string(r.number), r.time, r.player, r.color, r.coord, r.event}, p.text, p.accentDanger);
    }

    const float footerY = top + box.size.y - FOOTER_Y;
    std::string hint = "Up/Down or scroll to navigate";
    if (total > 0) hint += "  |  " + std::to_string(last) + "/" + std::to_string(total);
    Draw::text(ctx, hint, FONT_HINT, {left, footerY}, p.textSecondary);
    Draw::text(ctx, "Any key to close", FONT_HINT, {box.position.x + box.size.x - HISTORY_CLOSE_HINT_X, footerY},
               p.textSecondary);
}

}  // namespace

void drawPopup(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    switch (state.popup) {
        case Popup::NONE:
            return;
        case Popup::ILLEGAL_MOVE:
            drawMessage(ctx, "Illegal move", state.popupMessage, p.accentDanger);
            return;
        case Popup::ENDGAME_CAPTURE:
            drawMessage(ctx, "Endgame capture rule", state.popupMessage, p.accentWarning);
            return;
        case Popup::GAME_OVER:
            drawMessage(ctx, "Game over", state.popupMessage, p.accentActive);
            return;
        case Popup::RULES:
            drawRules(ctx, state);
            return;
        case Popup::HISTORY:
            drawHistory(ctx, state);
            return;
    }
}
