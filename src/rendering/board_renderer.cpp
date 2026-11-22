#include "rendering/board_renderer.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

#include "rendering/layout.hpp"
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
constexpr std::uint8_t GHOST_ALPHA = 100;
constexpr float RING_RADIUS = STONE_RADIUS + 1.f;
constexpr float RING_THICKNESS = 3.f;
constexpr float HEAT_DOT_RADIUS = STONE_RADIUS * 0.65f;
constexpr float BADGE_RADIUS = STONE_RADIUS * 0.55f;

void drawGrid(const RenderContext& ctx) {
    using namespace Layout;
    const Palette& p = ctx.palette;
    const float wood = GRID_SIZE + 2.f * BOARD_PADDING;
    Draw::rect(ctx, {{GRID_X - BOARD_PADDING, GRID_Y - BOARD_PADDING}, {wood, wood}}, p.boardBackground);

    for (int i = 0; i < Gomoku::BOARD_SIZE; ++i) {
        const float offset = i * CELL_SIZE - LINE_WIDTH / 2.f;
        Draw::rect(ctx, {{GRID_X, GRID_Y + offset}, {GRID_SIZE, LINE_WIDTH}}, p.boardLine);
        Draw::rect(ctx, {{GRID_X + offset, GRID_Y}, {LINE_WIDTH, GRID_SIZE}}, p.boardLine);
    }
    for (int x : STAR_POINTS)
        for (int y : STAR_POINTS) Draw::circle(ctx, boardToScreen({x, y}), STAR_RADIUS, p.boardLine);

    for (int i = 0; i < Gomoku::BOARD_SIZE; ++i) {
        const sf::Vector2f top = boardToScreen({i, 0}) - sf::Vector2f{0.f, LABEL_OFFSET};
        const sf::Vector2f left = boardToScreen({0, i}) - sf::Vector2f{LABEL_OFFSET, 0.f};
        Draw::centeredText(ctx, Labels::column(i), LABEL_FONT_SIZE, top, p.boardCoordinate);
        Draw::centeredText(ctx, std::to_string(i + 1), LABEL_FONT_SIZE, left, p.boardCoordinate);
    }
}

void drawStones(const RenderContext& ctx, const UIState& state) {
    for (const UIState::Stone& stone : state.stones) {
        const sf::Vector2f center = boardToScreen(stone.pos);
        Draw::stone(ctx, center, STONE_RADIUS, stone.player);
        if (state.showMoveNumbers && stone.moveNumber > 0) {
            const sf::Color color = stone.player == Player::BLACK ? ctx.palette.stoneWhite : ctx.palette.stoneBlack;
            Draw::centeredText(ctx, std::to_string(stone.moveNumber), SMALL_FONT_SIZE, center, color);
        }
    }
}

// Debug: every legal move as a dot from blue (low score) to red (high score),
// and the best candidates as numbered badges.
void drawHeatMap(const RenderContext& ctx, const UIState& state) {
    if (state.heatMap.empty()) return;
    const auto [lowest, highest] =
        std::minmax_element(state.heatMap.begin(), state.heatMap.end(),
                            [](const MoveScore& a, const MoveScore& b) { return a.score < b.score; });
    const float range = static_cast<float>(highest->score - lowest->score);

    if (range > 0.f) {
        for (const MoveScore& s : state.heatMap) {
            const float t = static_cast<float>(s.score - lowest->score) / range;
            const sf::Color heat(static_cast<std::uint8_t>(t * 220.f), 20, static_cast<std::uint8_t>((1.f - t) * 220.f),
                                 75);
            Draw::circle(ctx, boardToScreen(s.pos), HEAT_DOT_RADIUS, heat);
        }
    }

    for (std::size_t rank = 0; rank < state.topCandidates.size(); ++rank) {
        const sf::Vector2f center = boardToScreen(state.topCandidates[rank].pos);
        Draw::circle(ctx, center, BADGE_RADIUS, ctx.palette.candidateBadge);
        Draw::centeredText(ctx, std::to_string(rank + 1), SMALL_FONT_SIZE, center, ctx.palette.candidateText);
    }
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
    }
    return p.ringLastMove;
}

void drawOverlays(const RenderContext& ctx, const UIState& state) {
    for (const UIState::Overlay& overlay : state.overlays)
        Draw::ring(ctx, boardToScreen(overlay.pos), RING_RADIUS, overlayColor(ctx.palette, overlay.kind),
                   RING_THICKNESS);
}

void drawHover(const RenderContext& ctx, const UIState& state) {
    if (!state.hoverPos) return;
    sf::Color ghost = state.currentPlayer == Player::BLACK ? ctx.palette.stoneBlack : ctx.palette.stoneWhite;
    ghost.a = GHOST_ALPHA;
    Draw::circle(ctx, boardToScreen(*state.hoverPos), STONE_RADIUS, ghost);
}

}  // namespace

void drawBoard(const RenderContext& ctx, const UIState& state) {
    drawGrid(ctx);
    drawStones(ctx, state);
    drawHeatMap(ctx, state);
    drawOverlays(ctx, state);
    drawHover(ctx, state);
}
