#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"
#include "ui/labels.hpp"

namespace {

constexpr float PADDING = 20.f;
constexpr float TITLE_Y = 18.f;   // from the top of the box
constexpr float FOOTER_Y = 26.f;  // from the bottom of the box

constexpr unsigned FONT_TITLE = Layout::FONT_HEADING;
constexpr unsigned FONT_BODY = Layout::FONT_TEXT;

constexpr sf::Vector2f MESSAGE_SIZE{420.f, 180.f};
constexpr float MESSAGE_BODY_Y = 60.f;
constexpr float MESSAGE_LINE_H = 22.f;
constexpr std::size_t MESSAGE_WRAP = 45;

constexpr sf::Vector2f RULES_SIZE{480.f, 310.f};
constexpr float RULES_FIRST_ROW_Y = 48.f;
constexpr float RULES_LINE_H = 22.f;
constexpr float RULES_GROUP_GAP = 6.f;
constexpr float RULES_VALUE_X = 200.f;

constexpr sf::Vector2f CHOICE_SIZE{580.f, 160.f};
constexpr sf::Vector2f CHOICE_BUTTON{170.f, 40.f};
constexpr float CHOICE_BUTTON_GAP = 12.f;
constexpr float CHOICE_BUTTONS_Y = 96.f;

constexpr sf::Vector2f HISTORY_SIZE{800.f, 380.f};
constexpr float HISTORY_HEADER_Y = 52.f;
constexpr float HISTORY_ROWS_Y = 76.f;
constexpr float HISTORY_ROW_H = 20.f;
constexpr float HISTORY_CLOSE_HINT_X = 160.f;  // from the right edge of the box
constexpr std::array<float, 9> HISTORY_COLUMNS = {0.f, 34.f, 110.f, 195.f, 265.f, 320.f, 400.f, 455.f, 560.f};

void drawMessage(const RenderContext& ctx, const std::string& title, const std::string& body, sf::Color accent) {
    const sf::FloatRect box = Draw::popupFrame(ctx, MESSAGE_SIZE, accent);
    const float x = box.position.x + PADDING;
    Draw::text(ctx, title, FONT_TITLE, {x, box.position.y + TITLE_Y}, accent);

    float lineY = box.position.y + MESSAGE_BODY_Y;
    for (const std::string& line : Draw::wrap(body, MESSAGE_WRAP)) {
        Draw::text(ctx, line, FONT_BODY, {x, lineY}, ctx.palette.text);
        lineY += MESSAGE_LINE_H;
    }
    Draw::text(ctx, "Cliquez ou appuyez sur une touche pour fermer", FONT_BODY,
               {x, box.position.y + box.size.y - FOOTER_Y}, ctx.palette.textSecondary);
}

void drawRules(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    const sf::Color accent = p.accentActive;
    const sf::FloatRect box = Draw::popupFrame(ctx, RULES_SIZE, accent);
    const float labelX = box.position.x + PADDING;
    const float valueX = box.position.x + RULES_VALUE_X;
    Draw::text(ctx, "Règles", FONT_TITLE, {labelX, box.position.y + TITLE_Y}, accent);

    using Row = std::pair<std::string, std::string>;
    const std::vector<Row> setup = {
        {"Mode de jeu :", Labels::gameMode(state.config.mode)},
        {"Noir (commence) / Blanc :", state.players},
        {"Ouverture :", Labels::openingRule(state.config.openingRule)},
    };

    const std::vector<Row> rules = {
        {"Victoire :", "5 pierres alignées ou plus"},
        {"Captures :", "paires encadrées"},
        {"Victoire par capture :", "10 pierres (5 paires)"},
        {"Double-trois :", "interdit"},
        {"Capture de fin :", "activée"},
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
    Draw::text(ctx, "Appuyez sur une touche pour fermer", FONT_BODY, {labelX, box.position.y + box.size.y - FOOTER_Y},
               p.textSecondary);
}

// At the bottom of the board, without backdrop: the opening stones near the centre stay visible.
sf::FloatRect choiceBox() {
    using namespace Layout;
    return {{BOARD_CENTER_X - CHOICE_SIZE.x / 2.f, GRID_Y + GRID_SIZE - CHOICE_SIZE.y}, CHOICE_SIZE};
}

sf::FloatRect choiceButton(std::size_t count, std::size_t index) {
    const sf::FloatRect box = choiceBox();
    const float rowW = count * CHOICE_BUTTON.x + (count - 1) * CHOICE_BUTTON_GAP;
    const float x = box.position.x + (box.size.x - rowW) / 2.f + index * (CHOICE_BUTTON.x + CHOICE_BUTTON_GAP);
    return {{x, box.position.y + CHOICE_BUTTONS_Y}, CHOICE_BUTTON};
}

// Swap / Swap2: the player who must choose clicks one of the buttons (no way to close it otherwise).
void drawColorChoice(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    const UIState::ColorChoiceInfo& choice = *state.colorChoice;
    const sf::FloatRect box = choiceBox();
    Draw::frame(ctx, box, p.accent);
    const float x = box.position.x + PADDING;
    Draw::text(ctx, "Choix des couleurs", FONT_TITLE, {x, box.position.y + TITLE_Y}, p.accent);
    Draw::text(ctx, choice.chooser + ", quelle couleur voulez-vous jouer ?", FONT_BODY,
               {x, box.position.y + MESSAGE_BODY_Y}, p.text);
    for (std::size_t i = 0; i < choice.options.size(); ++i) {
        const sf::FloatRect button = choiceButton(choice.options.size(), i);
        Draw::rect(ctx, button, p.accent);
        Draw::centeredText(ctx, choice.options[i], FONT_BODY, button.position + button.size / 2.f, p.textOnAccent);
    }
}

void drawHistory(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    const sf::Color accent = p.accentWarning;
    const sf::FloatRect box = Draw::popupFrame(ctx, HISTORY_SIZE, accent);
    const float left = box.position.x + PADDING;
    const float top = box.position.y;
    Draw::text(ctx, "Historique des coups", FONT_TITLE, {left, top + TITLE_Y}, accent);

    auto row = [&](float y, const std::array<std::string, 9>& cells, sf::Color color, sf::Color eventColor) {
        for (std::size_t i = 0; i < cells.size(); ++i)
            Draw::text(ctx, cells[i], FONT_BODY, {left + HISTORY_COLUMNS[i], y},
                       i + 1 == cells.size() ? eventColor : color);
    };
    row(top + HISTORY_HEADER_Y, {"#", "Heure", "Joueur", "Couleur", "Case", "Temps", "Prof.", "Positions", "Événement"},
        p.textSecondary, p.textSecondary);
    Draw::rect(ctx, {{left, top + HISTORY_HEADER_Y + 16.f}, {HISTORY_SIZE.x - 2.f * PADDING, 1.f}}, p.textSecondary);

    const int total = static_cast<int>(state.history.size());
    const int first = state.historyScroll;
    const int last = std::min(first + Layout::HISTORY_VISIBLE_ROWS, total);
    for (int i = first; i < last; ++i) {
        const UIState::HistoryRow& r = state.history[i];
        row(top + HISTORY_ROWS_Y + (i - first) * HISTORY_ROW_H,
            {std::to_string(r.number), r.time, r.player, r.color, r.coord, r.searchTime, r.searchDepth, r.searchNodes,
             r.event},
            p.text, p.accentDanger);
    }

    const float footerY = top + box.size.y - FOOTER_Y;
    std::string hint = "Haut / Bas ou molette pour défiler";
    if (total > 0) hint += ", coup " + std::to_string(last) + " sur " + std::to_string(total);
    Draw::text(ctx, hint, FONT_BODY, {left, footerY}, p.textSecondary);
    Draw::text(ctx, "Touche pour fermer", FONT_BODY, {box.position.x + box.size.x - HISTORY_CLOSE_HINT_X, footerY},
               p.textSecondary);
}

}  // namespace

std::optional<std::size_t> choiceButtonAt(sf::Vector2f point, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (choiceButton(count, i).contains(point)) return i;
    return std::nullopt;
}

void drawPopup(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    switch (state.popup) {
        case Popup::NONE:
            if (state.colorChoice) drawColorChoice(ctx, state);
            return;
        case Popup::ILLEGAL_MOVE:
            drawMessage(ctx, "Coup interdit", state.popupMessage, p.accentDanger);
            return;
        case Popup::ENDGAME_CAPTURE:
            drawMessage(ctx, "Capture de fin de partie", state.popupMessage, p.accentWarning);
            return;
        case Popup::GAME_OVER:
            drawMessage(ctx, "Partie terminée", state.popupMessage, p.accentActive);
            return;
        case Popup::RULES:
            drawRules(ctx, state);
            return;
        case Popup::HISTORY:
            drawHistory(ctx, state);
            return;
    }
}
