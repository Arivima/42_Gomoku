#include <algorithm>
#include <cstdint>
#include <string>

#include "rendering/layout.hpp"
#include "rendering/renderers.hpp"
#include "ui/labels.hpp"

namespace {

using Layout::boardToScreen;

constexpr float LINE_WIDTH = 1.5f;
constexpr float STONE_RADIUS = 13.f;
constexpr float STAR_RADIUS = 4.f;
constexpr int STAR_POINTS[] = {3, 9, 15};  // 4th, 10th and 16th lines
constexpr float LABEL_OFFSET = 18.f;
constexpr unsigned LABEL_FONT_SIZE = 14u;
constexpr unsigned SMALL_FONT_SIZE = 10u;  // move numbers, candidate ranks
constexpr unsigned CAPTURE_MARK_FONT_SIZE = 26u;
constexpr std::uint8_t GHOST_ALPHA = 100;
constexpr std::uint8_t EXPECTED_ALPHA = 150;
constexpr float RING_RADIUS = STONE_RADIUS + 1.f;
constexpr float RING_THICKNESS = 3.f;
constexpr float HEAT_DOT_RADIUS = STONE_RADIUS * 0.65f;
constexpr float BADGE_RADIUS = STONE_RADIUS * 0.55f;

// Wood, grid lines and star points.
void addGrid(ShapeBatch& shapes, const Palette& p) {
    using namespace Layout;
    const float wood = GRID_SIZE + 2.f * BOARD_PADDING;
    shapes.rect({{GRID_X - BOARD_PADDING, GRID_Y - BOARD_PADDING}, {wood, wood}}, p.boardBackground);
    for (int i = 0; i < Gomoku::BOARD_SIZE; ++i) {
        const float offset = i * CELL_SIZE - LINE_WIDTH / 2.f;
        shapes.rect({{GRID_X, GRID_Y + offset}, {GRID_SIZE, LINE_WIDTH}}, p.boardLine);
        shapes.rect({{GRID_X + offset, GRID_Y}, {LINE_WIDTH, GRID_SIZE}}, p.boardLine);
    }
    for (int x : STAR_POINTS)
        for (int y : STAR_POINTS) shapes.disc(boardToScreen({x, y}), STAR_RADIUS, p.boardLine);
}

void drawCoordinates(const RenderContext& ctx) {
    for (int i = 0; i < Gomoku::BOARD_SIZE; ++i) {
        const sf::Vector2f top = boardToScreen({i, 0}) - sf::Vector2f{0.f, LABEL_OFFSET};
        const sf::Vector2f left = boardToScreen({0, i}) - sf::Vector2f{LABEL_OFFSET, 0.f};
        Draw::centeredText(ctx, Labels::column(i), LABEL_FONT_SIZE, top, ctx.palette.boardCoordinate);
        Draw::centeredText(ctx, std::to_string(i + 1), LABEL_FONT_SIZE, left, ctx.palette.boardCoordinate);
    }
}

void drawMoveNumbers(const RenderContext& ctx, const UIState& state) {
    if (!state.showMoveNumbers) return;
    for (const UIState::Stone& stone : state.stones) {
        if (stone.moveNumber == 0) continue;
        const sf::Color color = stone.player == Player::BLACK ? ctx.palette.stoneWhite : ctx.palette.stoneBlack;
        Draw::centeredText(ctx, std::to_string(stone.moveNumber), SMALL_FONT_SIZE, boardToScreen(stone.pos), color);
    }
}

// Linear blend from `a` (t = 0) to `b` (t = 1).
sf::Color mix(sf::Color a, sf::Color b, float t) {
    auto channel = [t](std::uint8_t from, std::uint8_t to) {
        return static_cast<std::uint8_t>(from + (static_cast<float>(to) - from) * t);
    };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), channel(a.a, b.a)};
}

// Debug: every scored move as a dot from blue (low score) to red (high score),
// and the best candidates as numbered badges.
void drawHeatMap(const RenderContext& ctx, const UIState& state) {
    if (state.heatMap.empty()) return;
    const auto [lowest, highest] =
        std::minmax_element(state.heatMap.begin(), state.heatMap.end(),
                            [](const MoveScore& a, const MoveScore& b) { return a.score < b.score; });
    const float range = static_cast<float>(highest->score - lowest->score);

    ShapeBatch shapes;
    if (range > 0.f) {
        for (const MoveScore& s : state.heatMap) {
            const float t = static_cast<float>(s.score - lowest->score) / range;
            shapes.disc(boardToScreen(s.pos), HEAT_DOT_RADIUS, mix(ctx.palette.heatLow, ctx.palette.heatHigh, t));
        }
    }
    for (const MoveScore& candidate : state.topCandidates)
        shapes.disc(boardToScreen(candidate.pos), BADGE_RADIUS, ctx.palette.candidateBadge);
    shapes.draw(ctx);

    for (std::size_t rank = 0; rank < state.topCandidates.size(); ++rank)
        Draw::centeredText(ctx, std::to_string(rank + 1), SMALL_FONT_SIZE, boardToScreen(state.topCandidates[rank].pos),
                           ctx.palette.candidateText);
}

// Debug: the line of play the AI expects, as see-through numbered stones on the cells still empty
// (against the AI, its first move has already been played).
void drawExpectedLine(const RenderContext& ctx, const UIState& state) {
    const auto isFree = [&](const UIState::Stone& step) {
        return std::none_of(state.stones.begin(), state.stones.end(),
                            [&](const UIState::Stone& stone) { return stone.pos == step.pos; });
    };
    ShapeBatch shapes;
    for (const UIState::Stone& step : state.expectedLine) {
        if (!isFree(step)) continue;
        sf::Color ghost = step.player == Player::BLACK ? ctx.palette.stoneBlack : ctx.palette.stoneWhite;
        ghost.a = EXPECTED_ALPHA;
        shapes.disc(boardToScreen(step.pos), STONE_RADIUS, ghost);
    }
    shapes.draw(ctx);
    for (const UIState::Stone& step : state.expectedLine)
        if (isFree(step))
            Draw::centeredText(ctx, std::to_string(step.moveNumber), SMALL_FONT_SIZE, boardToScreen(step.pos),
                               step.player == Player::BLACK ? ctx.palette.stoneWhite : ctx.palette.stoneBlack);
}

sf::Color overlayColor(const Palette& p, UIState::OverlayKind kind) {
    switch (kind) {
        case UIState::OverlayKind::LAST_MOVE:
            return p.ringLastMove;
        case UIState::OverlayKind::FORBIDDEN:
            return p.ringForbidden;
        case UIState::OverlayKind::THREAT:
            return p.ringThreat;
        case UIState::OverlayKind::SUGGESTION:
            return p.ringSuggestion;
        case UIState::OverlayKind::WIN_LINE:
            return p.ringWinLine;
        case UIState::OverlayKind::CAPTURED:
            return p.captureMark;
        case UIState::OverlayKind::ENDGAME:
            return p.ringEndgame;
    }
    return p.ringLastMove;
}

// Rings around stones or cells; a cross where the last move captured a stone.
void drawOverlays(const RenderContext& ctx, const UIState& state) {
    for (const UIState::Overlay& overlay : state.overlays) {
        const sf::Vector2f center = boardToScreen(overlay.pos);
        const sf::Color color = overlayColor(ctx.palette, overlay.kind);
        if (overlay.kind == UIState::OverlayKind::CAPTURED)
            Draw::centeredText(ctx, "×", CAPTURE_MARK_FONT_SIZE, center, color);
        else
            Draw::ring(ctx, center, RING_RADIUS, color, RING_THICKNESS);
    }
}

// Pro opening: the square around the centre where Black's second stone may not go.
void drawProZone(const RenderContext& ctx, const UIState& state) {
    if (!state.showProZone) return;
    const int reach = Rules::PRO_MIN_DISTANCE - 1;
    const sf::Vector2f half{Layout::CELL_SIZE / 2.f, Layout::CELL_SIZE / 2.f};
    const sf::Vector2f topLeft = boardToScreen(Rules::BOARD_CENTER.moved({-1, -1}, reach)) - half;
    const sf::Vector2f bottomRight = boardToScreen(Rules::BOARD_CENTER.moved({1, 1}, reach)) + half;
    Draw::rect(ctx, {topLeft, bottomRight - topLeft}, sf::Color::Transparent, ctx.palette.ringForbidden,
               RING_THICKNESS);
}

void drawHover(const RenderContext& ctx, const UIState& state) {
    if (!state.hoverPos || !state.showGhost) return;
    sf::Color ghost = state.currentPlayer == Player::BLACK ? ctx.palette.stoneBlack : ctx.palette.stoneWhite;
    ghost.a = GHOST_ALPHA;
    ShapeBatch shapes;
    shapes.disc(boardToScreen(*state.hoverPos), STONE_RADIUS, ghost);
    shapes.draw(ctx);
}

}  // namespace

// Shapes are batched into a few draw calls; text and rings are drawn in between to keep the layering.
void drawBoard(const RenderContext& ctx, const UIState& state) {
    ShapeBatch shapes;
    addGrid(shapes, ctx.palette);
    const bool images = ctx.stoneImages[0] != nullptr;  // easter eggs: one sprite per stone
    if (!images)
        for (const UIState::Stone& stone : state.stones)
            shapes.stone(boardToScreen(stone.pos), STONE_RADIUS, stone.player, ctx.palette);
    shapes.draw(ctx);
    if (images)
        for (const UIState::Stone& stone : state.stones)
            Draw::stone(ctx, boardToScreen(stone.pos), STONE_RADIUS, stone.player);

    drawCoordinates(ctx);
    drawMoveNumbers(ctx, state);
    drawHeatMap(ctx, state);
    drawExpectedLine(ctx, state);
    drawProZone(ctx, state);
    drawOverlays(ctx, state);
    drawHover(ctx, state);
}
