#include "rendering/start_screen.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "rendering/layout.hpp"
#include "ui/labels.hpp"

namespace {

constexpr float CENTER_X = Layout::WINDOW_W / 2.f;
constexpr float CENTER_Y = Layout::WINDOW_H / 2.f;

// Vertical positions: title top, group labels, start button centre.
constexpr float TITLE_Y = CENTER_Y - 240.f;
constexpr float MODE_Y = CENTER_Y - 140.f;
constexpr float FIRST_PLAYER_Y = CENTER_Y - 40.f;
constexpr float RULE_Y = CENTER_Y + 60.f;
constexpr float START_Y = CENTER_Y + 180.f;
constexpr float LABEL_TO_BUTTONS = 22.f;

constexpr sf::Vector2f BUTTON_SIZE{160.f, 42.f};
constexpr float BUTTON_GAP = 14.f;
constexpr sf::Vector2f START_BUTTON_SIZE{220.f, 54.f};

constexpr unsigned FONT_TITLE = 48u;
constexpr unsigned FONT_GROUP_LABEL = 14u;
constexpr unsigned FONT_BUTTON = 15u;
constexpr unsigned FONT_START_BUTTON = 20u;

// The choices of each button row, in display order.
constexpr std::array<GameMode, 2> MODES = {GameMode::HUMAN_VS_HUMAN, GameMode::HUMAN_VS_AI};
constexpr std::array<Player, 2> HUMAN_COLORS = {Player::BLACK, Player::WHITE};  // "Human first", "AI first"
constexpr std::array<OpeningRule, 4> RULES = {OpeningRule::STANDARD, OpeningRule::PRO, OpeningRule::SWAP,
                                              OpeningRule::SWAP2};

template <typename T, std::size_t N>
std::size_t indexOf(const std::array<T, N>& values, T value) {
    return static_cast<std::size_t>(std::find(values.begin(), values.end(), value) - values.begin());
}

// Button `index` of a centred row of `count` buttons, below a group label at `labelY`.
sf::FloatRect buttonRect(float labelY, std::size_t count, std::size_t index) {
    const float rowW = count * BUTTON_SIZE.x + (count - 1) * BUTTON_GAP;
    const float x = CENTER_X - rowW / 2.f + index * (BUTTON_SIZE.x + BUTTON_GAP);
    return {{x, labelY + LABEL_TO_BUTTONS}, BUTTON_SIZE};
}

sf::FloatRect startButtonRect() {
    return {{CENTER_X - START_BUTTON_SIZE.x / 2.f, START_Y - START_BUTTON_SIZE.y / 2.f}, START_BUTTON_SIZE};
}

std::optional<std::size_t> clickedButton(sf::Vector2f pos, float labelY, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (buttonRect(labelY, count, i).contains(pos)) return i;
    return std::nullopt;
}

void drawGroup(const RenderContext& ctx, const std::string& title, float labelY, const std::vector<std::string>& labels,
               std::size_t selected) {
    const Palette& p = ctx.palette;
    Draw::text(ctx, title, FONT_GROUP_LABEL, {buttonRect(labelY, labels.size(), 0).position.x, labelY},
               p.textSecondary);
    for (std::size_t i = 0; i < labels.size(); ++i) {
        const sf::FloatRect rect = buttonRect(labelY, labels.size(), i);
        Draw::rect(ctx, rect, i == selected ? p.accent : p.border);
        Draw::centeredText(ctx, labels[i], FONT_BUTTON, rect.position + rect.size / 2.f, p.text);
    }
}

}  // namespace

std::optional<GameConfig> StartScreen::handleClick(sf::Vector2f pos) {
    if (const auto i = clickedButton(pos, MODE_Y, MODES.size())) {
        m_config.mode = MODES[*i];
        m_config.humanColor = Player::BLACK;
        return std::nullopt;
    }
    if (m_config.mode == GameMode::HUMAN_VS_AI) {
        if (const auto i = clickedButton(pos, FIRST_PLAYER_Y, HUMAN_COLORS.size())) {
            m_config.humanColor = HUMAN_COLORS[*i];
            return std::nullopt;
        }
    }
    if (const auto i = clickedButton(pos, RULE_Y, RULES.size())) {
        m_config.openingRule = RULES[*i];
        return std::nullopt;
    }
    if (startButtonRect().contains(pos)) return m_config;
    return std::nullopt;
}

void StartScreen::draw(const RenderContext& ctx) const {
    const Palette& p = ctx.palette;
    Draw::rect(ctx, {{0.f, 0.f}, {Layout::WINDOW_W, Layout::WINDOW_H}}, p.surface);

    sf::Text title(ctx.font, "Gomoku", FONT_TITLE);
    const sf::FloatRect bounds = title.getLocalBounds();
    title.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
    title.setPosition({CENTER_X, TITLE_Y});
    title.setFillColor(p.text);
    ctx.target.draw(title);

    drawGroup(ctx, "Game mode", MODE_Y, {Labels::gameMode(MODES[0]), Labels::gameMode(MODES[1])},
              indexOf(MODES, m_config.mode));
    if (m_config.mode == GameMode::HUMAN_VS_AI)
        drawGroup(ctx, "Who starts?", FIRST_PLAYER_Y, {"Human first", "AI first"},
                  indexOf(HUMAN_COLORS, m_config.humanColor));

    std::vector<std::string> ruleLabels;
    for (OpeningRule rule : RULES) ruleLabels.push_back(Labels::openingRule(rule));
    drawGroup(ctx, "Opening rule", RULE_Y, ruleLabels, indexOf(RULES, m_config.openingRule));

    Draw::rect(ctx, startButtonRect(), p.accentActive);
    Draw::centeredText(ctx, "Start game", FONT_START_BUTTON, {CENTER_X, START_Y}, p.textOnAccent);
}
