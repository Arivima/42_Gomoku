#include "rendering/panel_renderer.hpp"

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <sstream>

#include "ui/text_utils.hpp"

static constexpr const char* COL_LABELS = "ABCDEFGHIJKLMNOPQRS";

PanelRenderer::PanelRenderer(const sf::Font& font, const Palette& palette) : m_font(font), m_palette(palette) {}

void PanelRenderer::draw(sf::RenderWindow& window, const UIState& state) const {
    drawBackground(window);

    float y = Y_PANEL_START;

    // Title
    drawTitle(window, y);
    y += TITLE_BLOCK_HEIGHT;

    // Turn button (top slot, immediately after title)
    drawSeparator(window, y + SEP_MARGIN);
    y += SEP_BLOCK;
    drawTurnButton(window, state, y);
    y += TURN_BUTTON_HEIGHT;

    // Mode / Coach / Debug info
    drawSeparator(window, y + SEP_MARGIN);
    y += SEP_BLOCK;
    drawModeSection(window, state, y);
    y += 4.f * ROW_HEIGHT;

    // Captures
    drawSeparator(window, y + SEP_MARGIN);
    y += SEP_BLOCK;
    drawCaptures(window, state, y);
    y += ROW_HEIGHT;

    // Stats + debug trace rows (HvAI only)
    if (state.gameMode == GameMode::HUMAN_VS_AI) {
        drawSeparator(window, y + SEP_MARGIN);
        y += SEP_BLOCK;
        drawStatsSection(window, state, y);
        y += 3.f * ROW_HEIGHT;  // header + timer + depth
        if (state.debugEnabled && state.searchTrace.has_value())
            y += DEBUG_SUB_GAP + 2.f * ROW_HEIGHT;  // nodes/cuts + branch
    }

    // Principal variation (debug + HvAI only)
    if (state.debugEnabled && state.searchTrace.has_value()) {
        drawSeparator(window, y + SEP_MARGIN);
        y += SEP_BLOCK;
        drawPVSection(window, state, y);
        int pvMoves = static_cast<int>(state.searchTrace->pv.size());
        int pvRows = std::max(1, (pvMoves + 2) / 3);                // 3 moves per row, ≥ 1
        y += ROW_HEIGHT + static_cast<float>(pvRows) * ROW_HEIGHT;  // header + rows
    }

    // Warning (conditional)
    if (state.warningMessage.has_value()) {
        drawSeparator(window, y + SEP_MARGIN);
        y += SEP_BLOCK;
        drawWarningBox(window, state, y);
        y += WARNING_HEIGHT;
    }

    // Cell info on hover (conditional)
    if (state.hoveredCellInfo.has_value()) {
        drawSeparator(window, y + SEP_MARGIN);
        y += SEP_BLOCK;
        drawCellInfo(window, state, y);
    }
}

void PanelRenderer::drawBackground(sf::RenderWindow& window) const {
    auto winSize = window.getView().getSize();
    sf::RectangleShape bg({PANEL_WIDTH + PANEL_PADDING, winSize.y});
    bg.setPosition({PANEL_X - PANEL_PADDING, 0.f});
    bg.setFillColor(m_palette.surface);
    window.draw(bg);
}

void PanelRenderer::drawTitle(sf::RenderWindow& window, float y) const {
    const float cx = PANEL_X + PANEL_WIDTH / 2.f;

    sf::Text title(m_font, TITLE_TEXT, FONT_SIZE_TITLE);
    auto bounds = title.getLocalBounds();
    title.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
    title.setPosition({cx, y});
    title.setFillColor(m_palette.text);
    window.draw(title);

    float tw = bounds.size.x;
    sf::RectangleShape underline({tw, 2.f});
    underline.setPosition({cx - tw / 2.f, y + bounds.size.y + 6.f});
    underline.setFillColor(m_palette.accent);
    window.draw(underline);
}

void PanelRenderer::drawSeparator(sf::RenderWindow& window, float y) const {
    sf::RectangleShape sep({PANEL_WIDTH, SEPARATOR_HEIGHT});
    sep.setPosition({PANEL_X, y});
    sep.setFillColor(m_palette.border);
    window.draw(sep);
}

void PanelRenderer::drawTurnButton(sf::RenderWindow& window, const UIState& state, float y) const {
    sf::RectangleShape btn({PANEL_WIDTH, TURN_BUTTON_HEIGHT});
    btn.setPosition({PANEL_X, y});
    btn.setFillColor(m_palette.accent);
    window.draw(btn);

    const float cy = y + TURN_BUTTON_HEIGHT / 2.f;

    if (!state.isGameOver) {
        const bool isBlack = state.currentPlayer == Player::BLACK;
        const sf::Color fill = isBlack ? sf::Color::Black : sf::Color::White;
        const sf::Color outline = isBlack ? sf::Color(130, 130, 130) : sf::Color::Black;
        drawSmallCircle(window, {PANEL_X + TURN_STONE_PAD, cy}, TURN_STONE_RADIUS, fill, outline);
    }

    sf::Text label(m_font, state.turnLabel, FONT_SIZE_TURN);
    auto bounds = label.getLocalBounds();
    label.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
    label.setPosition({PANEL_X + PANEL_WIDTH / 2.f, cy});
    label.setFillColor(sf::Color::White);
    window.draw(label);
}

void PanelRenderer::drawModeSection(sf::RenderWindow& window, const UIState& state, float y) const {
    drawInfoRow(window, y, "Mode :", gameModeStr(state.gameMode), m_palette.text);
    drawInfoRow(window, y + ROW_HEIGHT, "Opening rule :", openingRuleStr(state.openingRule), m_palette.text);
    drawInfoRow(window, y + ROW_HEIGHT * 2, "AI Coach :", state.coachEnabled ? "Active" : "Inactive",
                state.coachEnabled ? m_palette.accentActive : m_palette.accentInactive);
    drawInfoRow(window, y + ROW_HEIGHT * 3, "Debug :", state.debugEnabled ? "Active" : "Inactive",
                state.debugEnabled ? m_palette.accentActive : m_palette.accentInactive);
}

void PanelRenderer::drawCaptures(sf::RenderWindow& window, const UIState& state, float y) const {
    const float cx = PANEL_X + CAPTURE_COL_X;
    drawText(window, "Captures", FONT_SIZE_BODY, {PANEL_X, y}, m_palette.text);

    drawSmallCircle(window, {cx, y + CAPTURE_STONE_RADIUS + 1.f}, CAPTURE_STONE_RADIUS, sf::Color::White,
                    sf::Color::Black);
    drawText(window, std::to_string(state.whiteCaptures), FONT_SIZE_BODY, {cx + CAPTURE_TEXT_OFFSET, y},
             m_palette.text);

    drawSmallCircle(window, {cx + CAPTURE_COL_GAP, y + CAPTURE_STONE_RADIUS + 1.f}, CAPTURE_STONE_RADIUS,
                    sf::Color::Black, sf::Color(100, 100, 100));
    drawText(window, std::to_string(state.blackCaptures), FONT_SIZE_BODY,
             {cx + CAPTURE_COL_GAP + CAPTURE_TEXT_OFFSET, y}, m_palette.text);
}

void PanelRenderer::drawStatsSection(sf::RenderWindow& window, const UIState& state, float y) const {
    const float x0 = PANEL_X;
    const float xL = x0 + STATS_COL_LAST;
    const float xMn = x0 + STATS_COL_MIN;
    const float xMx = x0 + STATS_COL_MAX;
    const float xAv = x0 + STATS_COL_AVG;

    // Header row
    drawText(window, "Stats", FONT_SIZE_SMALL, {x0, y}, m_palette.textSecondary);
    drawText(window, "last", FONT_SIZE_SMALL, {xL, y}, m_palette.textSecondary);
    drawText(window, "min", FONT_SIZE_SMALL, {xMn, y}, m_palette.textSecondary);
    drawText(window, "max", FONT_SIZE_SMALL, {xMx, y}, m_palette.textSecondary);
    drawText(window, "avg", FONT_SIZE_SMALL, {xAv, y}, m_palette.textSecondary);

    if (state.aiStats.has_value()) {
        const auto& s = *state.aiStats;

        auto fmtMs = [](float ms) { return std::to_string(static_cast<int>(ms)) + "ms"; };

        drawText(window, "Timer", FONT_SIZE_SMALL, {x0, y + ROW_HEIGHT}, m_palette.text);
        drawText(window, fmtMs(s.lastMs), FONT_SIZE_SMALL, {xL, y + ROW_HEIGHT}, m_palette.text);
        drawText(window, fmtMs(s.minMs), FONT_SIZE_SMALL, {xMn, y + ROW_HEIGHT}, m_palette.text);
        drawText(window, fmtMs(s.maxMs), FONT_SIZE_SMALL, {xMx, y + ROW_HEIGHT}, m_palette.text);
        drawText(window, fmtMs(s.avgMs), FONT_SIZE_SMALL, {xAv, y + ROW_HEIGHT}, m_palette.text);

        drawText(window, "Depth", FONT_SIZE_SMALL, {x0, y + 2.f * ROW_HEIGHT}, m_palette.text);
        drawText(window, std::to_string(s.lastDepth), FONT_SIZE_SMALL, {xL, y + 2.f * ROW_HEIGHT}, m_palette.text);
        drawText(window, std::to_string(s.minDepth), FONT_SIZE_SMALL, {xMn, y + 2.f * ROW_HEIGHT}, m_palette.text);
        drawText(window, std::to_string(s.maxDepth), FONT_SIZE_SMALL, {xMx, y + 2.f * ROW_HEIGHT}, m_palette.text);
        drawText(window, std::to_string(s.avgDepth), FONT_SIZE_SMALL, {xAv, y + 2.f * ROW_HEIGHT}, m_palette.text);
    }

    // Debug trace rows appended after the base stats
    if (state.debugEnabled && state.searchTrace.has_value()) {
        const float dy = y + 3.f * ROW_HEIGHT + DEBUG_SUB_GAP;
        const auto& trace = *state.searchTrace;

        drawText(window, "Nodes: " + std::to_string(trace.nodesEvaluated), FONT_SIZE_SMALL, {x0, dy}, m_palette.text);
        drawText(window, "Cuts: " + std::to_string(trace.cutoffs), FONT_SIZE_SMALL, {x0 + 140.f, dy}, m_palette.text);

        std::ostringstream ss;
        ss << std::fixed << std::setprecision(1) << trace.branchFactor;
        drawText(window, "Branch: " + ss.str() + "\xc3\x97", FONT_SIZE_SMALL, {x0, dy + ROW_HEIGHT}, m_palette.text);
    }
}

void PanelRenderer::drawPVSection(sf::RenderWindow& window, const UIState& state, float y) const {
    drawText(window, "Principal Variation", FONT_SIZE_BODY, {PANEL_X, y}, m_palette.accent);
    y += ROW_HEIGHT;

    const auto& pv = state.searchTrace->pv;
    if (pv.empty()) {
        drawText(window, "\xe2\x80\x94", FONT_SIZE_SMALL, {PANEL_X, y}, m_palette.textSecondary);
        return;
    }

    int row = 0;
    for (int i = 0; i < static_cast<int>(pv.size()); i += 3) {
        std::string line;
        for (int j = 0; j < 3 && i + j < static_cast<int>(pv.size()); ++j) {
            if (!line.empty()) line += "   ";
            line += std::to_string(i + j + 1);
            line += '.';
            line += COL_LABELS[pv[i + j].x];
            line += std::to_string(pv[i + j].y + 1);
        }
        drawText(window, line, FONT_SIZE_SMALL, {PANEL_X, y + static_cast<float>(row) * ROW_HEIGHT}, m_palette.text);
        ++row;
    }
}

void PanelRenderer::drawWarningBox(sf::RenderWindow& window, const UIState& state, float y) const {
    sf::RectangleShape box({PANEL_WIDTH, WARNING_HEIGHT});
    box.setPosition({PANEL_X, y});
    box.setFillColor(m_palette.warningBackground);
    box.setOutlineColor(m_palette.accentWarning);
    box.setOutlineThickness(WARNING_OUTLINE_WIDTH);
    window.draw(box);

    drawText(window, "! Warning", FONT_SIZE_BODY, {PANEL_X + WARNING_PADDING_X, y + WARNING_PADDING_TOP},
             m_palette.warningText);

    const std::string& msg = *state.warningMessage;
    if (msg.size() <= WARNING_WRAP_LENGTH) {
        drawText(window, msg, FONT_SIZE_SMALL, {PANEL_X + WARNING_PADDING_X, y + WARNING_BODY_Y}, m_palette.text);
    } else {
        auto mid = msg.rfind(' ', WARNING_WRAP_LENGTH);
        if (mid == std::string::npos) mid = 40;
        drawText(window, msg.substr(0, mid), FONT_SIZE_SMALL, {PANEL_X + WARNING_PADDING_X, y + WARNING_BODY_Y},
                 m_palette.text);
        drawText(window, msg.substr(mid + 1), FONT_SIZE_SMALL, {PANEL_X + WARNING_PADDING_X, y + WARNING_BODY_Y2},
                 m_palette.text);
    }
}

void PanelRenderer::drawCellInfo(sf::RenderWindow& window, const UIState& state, float y) const {
    const auto& info = *state.hoveredCellInfo;

    drawText(window, "Cell info", FONT_SIZE_BODY, {PANEL_X, y}, m_palette.accent);
    drawText(window, info.coordLabel, FONT_SIZE_SMALL, {PANEL_X, y + ROW_HEIGHT}, m_palette.text);

    const std::string legalStr = info.isLegal ? "Legal" : "Illegal: " + info.illegalReason;
    const sf::Color legalCol = info.isLegal ? m_palette.accentActive : m_palette.accentDanger;
    drawText(window, legalStr, FONT_SIZE_SMALL, {PANEL_X, y + ROW_HEIGHT * 2.f}, legalCol);

    if (info.aiScore.has_value()) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(1) << *info.aiScore;
        drawText(window, "Score: " + ss.str(), FONT_SIZE_SMALL, {PANEL_X, y + ROW_HEIGHT * 3.f},
                 m_palette.textSecondary);
    }
}

void PanelRenderer::drawInfoRow(sf::RenderWindow& window, float y, const std::string& label, const std::string& value,
                                sf::Color valueColor) const {
    drawText(window, label, FONT_SIZE_BODY, {PANEL_X, y}, m_palette.textSecondary);
    drawText(window, value, FONT_SIZE_BODY, {PANEL_X + INFO_COLUMN_X, y}, valueColor);
}

void PanelRenderer::drawText(sf::RenderWindow& window, const std::string& text, unsigned int size, sf::Vector2f pos,
                             sf::Color color) const {
    TextUtils::drawMixed(window, m_font, m_emojiFont, text, size, pos, color);
}

void PanelRenderer::drawSmallCircle(sf::RenderWindow& window, sf::Vector2f center, float radius, sf::Color fill,
                                    sf::Color outline) const {
    sf::CircleShape c(radius);
    c.setOrigin({radius, radius});
    c.setPosition(center);
    c.setFillColor(fill);
    c.setOutlineColor(outline);
    c.setOutlineThickness(1.f);
    window.draw(c);
}

std::string PanelRenderer::gameModeStr(GameMode mode) const {
    return mode == GameMode::HUMAN_VS_AI ? "Human vs AI" : "Human vs Human";
}

std::string PanelRenderer::openingRuleStr(OpeningRule rule) const {
    switch (rule) {
        case OpeningRule::STANDARD:
            return "Standard";
        case OpeningRule::PRO:
            return "Pro";
        case OpeningRule::SWAP:
            return "Swap";
        case OpeningRule::SWAP2:
            return "Swap2";
    }
    return "Standard";
}
