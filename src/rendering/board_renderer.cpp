#include "rendering/board_renderer.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

BoardRenderer::BoardRenderer(const Palette& palette)
    : m_palette(palette),
      m_cellSize(DEFAULT_CELL_SIZE),
      m_offsetX(DEFAULT_OFFSET_X),
      m_offsetY(DEFAULT_OFFSET_Y),
      m_stoneRadius(DEFAULT_STONE_RADIUS),
      m_lineWidth(DEFAULT_LINE_WIDTH) {}

void BoardRenderer::drawBoard(sf::RenderWindow& window, const sf::Font& font) {
    const float gridSize = m_cellSize * (GomokuBoard::BOARD_SIZE - 1);

    sf::RectangleShape boardBg({gridSize + PADDING * 2.f, gridSize + PADDING * 2.f});
    boardBg.setPosition({m_offsetX - PADDING, m_offsetY - PADDING});
    boardBg.setFillColor(m_palette.boardBackground);
    window.draw(boardBg);

    sf::RectangleShape line;
    line.setFillColor(m_palette.boardLine);

    for (int i = 0; i < GomokuBoard::BOARD_SIZE; ++i) {
        const float x = m_offsetX + i * m_cellSize;
        const float y = m_offsetY + i * m_cellSize;

        line.setSize({gridSize, m_lineWidth});
        line.setPosition({m_offsetX, y - m_lineWidth / 2.f});
        window.draw(line);

        line.setSize({m_lineWidth, gridSize});
        line.setPosition({x - m_lineWidth / 2.f, m_offsetY});
        window.draw(line);
    }

    sf::CircleShape star(STAR_RADIUS);
    star.setOrigin({STAR_RADIUS, STAR_RADIUS});
    star.setFillColor(m_palette.boardLine);

    for (int sx : STAR_POINTS) {
        for (int sy : STAR_POINTS) {
            star.setPosition({m_offsetX + sx * m_cellSize, m_offsetY + sy * m_cellSize});
            window.draw(star);
        }
    }

    drawCoordinateLabels(window, font);
}

void BoardRenderer::drawCoordinateLabels(sf::RenderWindow& window, const sf::Font& font) const {
    for (int i = 0; i < GomokuBoard::BOARD_SIZE; ++i) {
        sf::Text colLabel(font, std::string(1, COL_LABELS[i]), LABEL_FONT_SIZE);
        colLabel.setFillColor(m_palette.boardCoordinate);
        auto cb = colLabel.getLocalBounds();
        colLabel.setOrigin({cb.position.x + cb.size.x / 2.f, cb.position.y + cb.size.y / 2.f});
        colLabel.setPosition({m_offsetX + i * m_cellSize, m_offsetY - LABEL_OFFSET});
        window.draw(colLabel);

        sf::Text rowLabel(font, std::to_string(i + 1), LABEL_FONT_SIZE);
        rowLabel.setFillColor(m_palette.boardCoordinate);
        auto rb = rowLabel.getLocalBounds();
        rowLabel.setOrigin({rb.position.x + rb.size.x / 2.f, rb.position.y + rb.size.y / 2.f});
        rowLabel.setPosition({m_offsetX - LABEL_OFFSET, m_offsetY + i * m_cellSize});
        window.draw(rowLabel);
    }
}

void BoardRenderer::drawStones(sf::RenderWindow& window, const GomokuBoard& board, const sf::Font& font,
                               bool showMoveNumbers, bool catMode, bool dogMode, const sf::Font* /*emojiFont*/) {
    for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y) {
        for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x) {
            const Cell cell = board.getCell(x, y);
            if (cell == Cell::EMPTY) continue;

            if (catMode) {
                // Try sprite first; fall back to primitive cat shape
                const sf::Texture* tex = (cell == Cell::BLACK) ? m_blackCatTexture : m_whiteCatTexture;
                if (tex) {
                    sf::Sprite sprite(*tex);
                    auto ts = tex->getSize();
                    float scale = (m_stoneRadius * 2.4f) / static_cast<float>(std::max(ts.x, ts.y));
                    sprite.setScale({scale, scale});
                    sprite.setOrigin({ts.x / 2.f, ts.y / 2.f});
                    auto [px, py] = boardToScreen({x, y});
                    sprite.setPosition({px, py});
                    window.draw(sprite);
                } else {
                    drawCatStone(window, {x, y}, cell);
                }
            } else if (dogMode) {
                drawDogStone(window, {x, y}, cell);
            } else {
                window.draw(createStoneShape({x, y}, cell));
            }

            if (showMoveNumbers) {
                int num = board.getMoveNumber({x, y});
                if (num > 0) {
                    sf::Text numText(font, std::to_string(num), MOVE_NUM_FONT_SIZE);
                    numText.setFillColor(cell == Cell::BLACK ? sf::Color::White : sf::Color::Black);
                    auto bounds = numText.getLocalBounds();
                    numText.setOrigin(
                        {bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
                    auto [px, py] = boardToScreen({x, y});
                    numText.setPosition({px, py});
                    window.draw(numText);
                }
            }
        }
    }
}

void BoardRenderer::drawCatStone(sf::RenderWindow& window, Position pos, Cell cell) const {
    const auto [px, py] = boardToScreen(pos);
    const float r = m_stoneRadius;

    const sf::Color bodyColor = (cell == Cell::BLACK) ? sf::Color(30, 30, 30) : sf::Color(240, 240, 240);
    const sf::Color outlineColor = (cell == Cell::BLACK) ? sf::Color(80, 80, 80) : sf::Color(100, 100, 100);
    const sf::Color innerEarColor = sf::Color(255, 105, 180);  // hot pink inner ear
    const sf::Color eyeColor = (cell == Cell::BLACK) ? sf::Color(180, 255, 180) : sf::Color(30, 30, 30);

    // ── Head (circle) ─────────────────────────────────────────────────────────
    sf::CircleShape head(r);
    head.setOrigin({r, r});
    head.setPosition({px, py});
    head.setFillColor(bodyColor);
    head.setOutlineColor(outlineColor);
    head.setOutlineThickness(1.2f);
    window.draw(head);

    // ── Ears (two triangles) ──────────────────────────────────────────────────
    // Left ear: apex above-left, base sits on top of head circle
    const float earW = r * 0.55f;           // half-width of ear base
    const float earH = r * 0.70f;           // ear height
    const float earBaseY = py - r * 0.55f;  // where ear base meets head
    const float earLeftX = px - r * 0.48f;
    const float earRightX = px + r * 0.48f;

    auto makeEar = [&](float cx) -> sf::ConvexShape {
        sf::ConvexShape ear(3);
        ear.setPoint(0, {cx - earW, earBaseY});
        ear.setPoint(1, {cx + earW, earBaseY});
        ear.setPoint(2, {cx, earBaseY - earH});
        ear.setFillColor(bodyColor);
        ear.setOutlineColor(outlineColor);
        ear.setOutlineThickness(1.2f);
        return ear;
    };
    window.draw(makeEar(earLeftX));
    window.draw(makeEar(earRightX));

    // ── Inner ear (smaller pink triangle inside each ear) ─────────────────────
    auto makeInnerEar = [&](float cx) -> sf::ConvexShape {
        const float iw = earW * 0.55f;
        const float ih = earH * 0.55f;
        const float iy = earBaseY - earH * 0.15f;
        sf::ConvexShape inner(3);
        inner.setPoint(0, {cx - iw, iy});
        inner.setPoint(1, {cx + iw, iy});
        inner.setPoint(2, {cx, iy - ih});
        inner.setFillColor(innerEarColor);
        return inner;
    };
    window.draw(makeInnerEar(earLeftX));
    window.draw(makeInnerEar(earRightX));

    // ── Eyes (two small filled circles) ───────────────────────────────────────
    const float eyeR = r * 0.18f;
    const float eyeY = py - r * 0.12f;
    for (float ex : {px - r * 0.32f, px + r * 0.32f}) {
        sf::CircleShape eye(eyeR);
        eye.setOrigin({eyeR, eyeR});
        eye.setPosition({ex, eyeY});
        eye.setFillColor(eyeColor);
        window.draw(eye);
    }

    // ── Nose (tiny pink dot) ──────────────────────────────────────────────────
    const float noseR = r * 0.10f;
    sf::CircleShape nose(noseR);
    nose.setOrigin({noseR, noseR});
    nose.setPosition({px, py + r * 0.12f});
    nose.setFillColor(sf::Color(255, 105, 180));
    window.draw(nose);
}

void BoardRenderer::drawDogStone(sf::RenderWindow& window, Position pos, Cell cell) const {
    const auto [px, py] = boardToScreen(pos);
    const float r = m_stoneRadius;

    const sf::Color bodyColor = (cell == Cell::BLACK) ? sf::Color(40, 30, 60) : sf::Color(200, 190, 230);
    const sf::Color outlineColor = (cell == Cell::BLACK) ? sf::Color(90, 70, 140) : sf::Color(130, 110, 180);
    const sf::Color earColor = (cell == Cell::BLACK) ? sf::Color(60, 45, 90) : sf::Color(170, 155, 210);
    const sf::Color muzzleColor = (cell == Cell::BLACK) ? sf::Color(70, 55, 100) : sf::Color(220, 205, 245);
    const sf::Color noseColor = (cell == Cell::BLACK) ? sf::Color(20, 15, 30) : sf::Color(60, 45, 90);
    const sf::Color eyeColor = (cell == Cell::BLACK) ? sf::Color(140, 200, 255) : sf::Color(60, 40, 120);

    // ── Head (circle) ─────────────────────────────────────────────────────────
    sf::CircleShape head(r);
    head.setOrigin({r, r});
    head.setPosition({px, py});
    head.setFillColor(bodyColor);
    head.setOutlineColor(outlineColor);
    head.setOutlineThickness(1.2f);
    window.draw(head);

    // ── Floppy ears (two rectangles hanging at each side) ────────────────────
    const float earW = r * 0.50f;
    const float earH = r * 0.95f;
    const float earTopY = py - r * 0.45f;

    // Left ear
    sf::RectangleShape earL({earW, earH});
    earL.setOrigin({earW, 0.f});
    earL.setPosition({px - r * 0.65f, earTopY});
    earL.setFillColor(earColor);
    earL.setOutlineColor(outlineColor);
    earL.setOutlineThickness(1.0f);
    window.draw(earL);

    // Right ear
    sf::RectangleShape earR({earW, earH});
    earR.setOrigin({0.f, 0.f});
    earR.setPosition({px + r * 0.65f, earTopY});
    earR.setFillColor(earColor);
    earR.setOutlineColor(outlineColor);
    earR.setOutlineThickness(1.0f);
    window.draw(earR);

    // ── Muzzle (wide ellipse at bottom of head) ───────────────────────────────
    const float muzzleRx = r * 0.48f;
    const float muzzleRy = r * 0.30f;
    sf::CircleShape muzzle(muzzleRx);
    muzzle.setScale({1.f, muzzleRy / muzzleRx});
    muzzle.setOrigin({muzzleRx, muzzleRy});
    muzzle.setPosition({px, py + r * 0.28f});
    muzzle.setFillColor(muzzleColor);
    window.draw(muzzle);

    // ── Nose (small circle on muzzle) ─────────────────────────────────────────
    const float noseR = r * 0.12f;
    sf::CircleShape nose(noseR);
    nose.setOrigin({noseR, noseR});
    nose.setPosition({px, py + r * 0.15f});
    nose.setFillColor(noseColor);
    window.draw(nose);

    // ── Eyes (two small filled circles) ───────────────────────────────────────
    const float eyeR = r * 0.16f;
    const float eyeY = py - r * 0.15f;
    for (float ex : {px - r * 0.30f, px + r * 0.30f}) {
        sf::CircleShape eye(eyeR);
        eye.setOrigin({eyeR, eyeR});
        eye.setPosition({ex, eyeY});
        eye.setFillColor(eyeColor);
        window.draw(eye);
    }
}

void BoardRenderer::drawOverlays(sf::RenderWindow& window, const UIState& state) {
    for (const auto& overlay : state.overlays) {
        sf::Color color;
        switch (overlay.kind) {
            case UIState::OverlayKind::LAST_MOVE:
                color = m_palette.ringLastMove;
                break;
            case UIState::OverlayKind::FORBIDDEN:
                color = m_palette.ringForbidden;
                break;
            case UIState::OverlayKind::THREAT:
                color = m_palette.ringThreat;
                break;
            case UIState::OverlayKind::COACH_SUGGESTION:
                color = m_palette.ringSuggestion;
                break;
        }
        drawRing(window, overlay.pos, color);
    }
}

void BoardRenderer::drawDebugHeatmap(sf::RenderWindow& window, const UIState& state, const sf::Font& font) const {
    if (state.heatMap.empty()) return;

    // Find min/max among valid (non-occupied) scores for normalisation
    bool found = false;
    float minScore = 0.f, maxScore = 0.f;
    for (float s : state.heatMap) {
        if (s < 0.f) continue;
        if (!found) {
            minScore = maxScore = s;
            found = true;
        } else {
            minScore = std::min(minScore, s);
            maxScore = std::max(maxScore, s);
        }
    }
    if (!found || maxScore <= minScore) return;

    const float range = maxScore - minScore;
    const float dotR = m_stoneRadius * 0.65f;

    // Semi-transparent heat circles: cold-blue (low score) → hot-red (high score)
    for (int y = 0; y < GomokuBoard::BOARD_SIZE; ++y) {
        for (int x = 0; x < GomokuBoard::BOARD_SIZE; ++x) {
            float score = state.heatMap[y * GomokuBoard::BOARD_SIZE + x];
            if (score < 0.f) continue;

            float t = (score - minScore) / range;
            sf::Color col(static_cast<std::uint8_t>(t * 220.f), 20u, static_cast<std::uint8_t>((1.f - t) * 220.f), 75u);

            sf::CircleShape dot(dotR);
            dot.setOrigin({dotR, dotR});
            auto [px, py] = boardToScreen({x, y});
            dot.setPosition({px, py});
            dot.setFillColor(col);
            window.draw(dot);
        }
    }

    // Gold badges with rank number for the top-5 candidates
    const float badgeR = m_stoneRadius * 0.55f;
    for (int i = 0; i < static_cast<int>(state.topCandidates.size()); ++i) {
        const auto& [pos, score] = state.topCandidates[i];
        auto [px, py] = boardToScreen(pos);

        sf::CircleShape badge(badgeR);
        badge.setOrigin({badgeR, badgeR});
        badge.setPosition({px, py});
        badge.setFillColor(sf::Color(255, 195, 0, 220));
        window.draw(badge);

        sf::Text label(font, std::to_string(i + 1), CANDIDATE_FONT_SIZE);
        auto bounds = label.getLocalBounds();
        label.setOrigin({bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f});
        label.setPosition({px, py});
        label.setFillColor(sf::Color::Black);
        window.draw(label);
    }
}

void BoardRenderer::drawHover(sf::RenderWindow& window, const UIState& state) {
    if (!state.hoverPos.has_value()) return;

    const auto [px, py] = boardToScreen(*state.hoverPos);
    const auto alpha = static_cast<std::uint8_t>(GHOST_ALPHA);

    sf::Color ghostColor =
        (state.currentPlayer == Player::BLACK) ? sf::Color(0, 0, 0, alpha) : sf::Color(255, 255, 255, alpha);

    sf::CircleShape ghost(m_stoneRadius);
    ghost.setOrigin({m_stoneRadius, m_stoneRadius});
    ghost.setPosition({px, py});
    ghost.setFillColor(ghostColor);
    window.draw(ghost);
}

void BoardRenderer::drawRing(sf::RenderWindow& window, Position pos, sf::Color color) const {
    const float r = m_stoneRadius + RING_EXTRA;
    sf::CircleShape ring(r);
    ring.setOrigin({r, r});
    auto [px, py] = boardToScreen(pos);
    ring.setPosition({px, py});
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(color);
    ring.setOutlineThickness(RING_THICKNESS);
    window.draw(ring);
}

sf::CircleShape BoardRenderer::createStoneShape(Position pos, Cell cell) const {
    const auto [px, py] = boardToScreen(pos);

    sf::CircleShape stone(m_stoneRadius);
    stone.setOrigin({m_stoneRadius, m_stoneRadius});
    stone.setPosition({px, py});

    if (cell == Cell::BLACK) {
        stone.setFillColor(sf::Color::Black);
    } else {
        stone.setFillColor(sf::Color::White);
        stone.setOutlineThickness(STONE_OUTLINE_WIDTH);
        stone.setOutlineColor(sf::Color::Black);
    }

    return stone;
}

Position BoardRenderer::screenToBoard(sf::Vector2f screenPos) const {
    const int x = static_cast<int>((screenPos.x - m_offsetX + m_cellSize / 2.f) / m_cellSize);
    const int y = static_cast<int>((screenPos.y - m_offsetY + m_cellSize / 2.f) / m_cellSize);
    return {x, y};
}

sf::Vector2f BoardRenderer::boardToScreen(Position boardPos) const {
    return {m_offsetX + boardPos.x * m_cellSize, m_offsetY + boardPos.y * m_cellSize};
}

void BoardRenderer::setCellSize(float size) {
    m_cellSize = size;
    m_stoneRadius = size * STONE_RADIUS_RATIO;
}

void BoardRenderer::setBoardOffset(float offsetX, float offsetY) {
    m_offsetX = offsetX;
    m_offsetY = offsetY;
}
