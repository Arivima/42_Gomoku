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
constexpr float LABEL_OFFSET = 22.f;
constexpr unsigned LABEL_FONT_SIZE = 14u;
constexpr unsigned SMALL_FONT_SIZE = 10u;  // move numbers, candidate ranks
constexpr unsigned CROSS_FONT_SIZE = 26u;
constexpr std::uint8_t GHOST_ALPHA = 100;
constexpr std::uint8_t EXPECTED_ALPHA = 150;
constexpr float RING_RADIUS = STONE_RADIUS + 1.f;
constexpr float RING_THICKNESS = 3.f;
constexpr float MOVE_DISC_RADIUS = 9.f;
constexpr float DOT_RADIUS = 4.f;
constexpr float LINE_MARK_THICKNESS = 5.f;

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

bool isFree(const UIState& state, Position pos) {
    return std::none_of(state.stones.begin(), state.stones.end(),
                        [&](const UIState::Stone& stone) { return stone.pos == pos; });
}

// Each stone's move number; the last move's in the mark color.
void drawMoveNumbers(const RenderContext& ctx, const UIState& state) {
    if (!state.showMoveNumbers) return;
    for (const UIState::Stone& stone : state.stones) {
        if (stone.moveNumber == 0) continue;
        sf::Color color = stone.player == Player::BLACK ? ctx.palette.stoneWhite : ctx.palette.stoneBlack;
        if (state.lastMove && stone.pos == *state.lastMove) color = ctx.palette.markLastMove;
        Draw::centeredText(ctx, std::to_string(stone.moveNumber), SMALL_FONT_SIZE, boardToScreen(stone.pos), color);
    }
}

// Alignments are lines: the winning one, and the five that can still be broken.
void drawLines(const RenderContext& ctx, const UIState& state) {
    const auto line = [&](const std::vector<Position>& stones, sf::Color color) {
        if (stones.size() < 2) return;
        Draw::line(ctx, boardToScreen(stones.front()), boardToScreen(stones.back()), LINE_MARK_THICKNESS, color);
    };
    line(state.winLine, ctx.palette.markWinLine);
    line(state.pendingLine, ctx.palette.markEndgame);
}

// Marks on stones: a dot on the last move (unless its number shows it), a ring around threats.
void drawStoneMarks(const RenderContext& ctx, const UIState& state) {
    if (state.lastMove && !state.showMoveNumbers)
        Draw::disc(ctx, boardToScreen(*state.lastMove), DOT_RADIUS, ctx.palette.markLastMove);
    for (Position pos : state.threats)
        Draw::ring(ctx, boardToScreen(pos), RING_RADIUS, ctx.palette.markThreat, RING_THICKNESS);
}

// Marks on empty cells. Crosses are captures (done: red, possible: orange), the no-entry sign a
// forbidden move, discs are moves to play: numbered by rank for the AI's, plain for a saving capture.
void drawCellMarks(const RenderContext& ctx, const UIState& state) {
    const Palette& p = ctx.palette;
    for (Position pos : state.capturedStones) Draw::cross(ctx, boardToScreen(pos), CROSS_FONT_SIZE, p.markCaptured);
    for (Position pos : state.captureRisks) Draw::cross(ctx, boardToScreen(pos), CROSS_FONT_SIZE, p.markThreat);
    for (Position pos : state.forbidden) Draw::noEntry(ctx, boardToScreen(pos), MOVE_DISC_RADIUS, p.markForbidden);

    const auto ranked = [&](const std::vector<UIState::RankedMove>& moves, sf::Color color) {
        for (const UIState::RankedMove& move : moves) {
            if (!isFree(state, move.pos)) continue;  // played since the search
            Draw::disc(ctx, boardToScreen(move.pos), MOVE_DISC_RADIUS, color);
            Draw::centeredText(ctx, std::to_string(move.rank), SMALL_FONT_SIZE, boardToScreen(move.pos),
                               p.textOnAccent);
        }
    };
    ranked(state.studiedMoves, p.markStudied);
    ranked(state.suggestions, p.markSuggestion);  // on top: a suggested move is also a studied one
    for (Position pos : state.savingCaptures) Draw::disc(ctx, boardToScreen(pos), MOVE_DISC_RADIUS, p.markEndgame);
}

// Debug: the line of play the AI expects, as see-through numbered stones on the cells still empty
// (against the AI, its first move has already been played).
void drawExpectedLine(const RenderContext& ctx, const UIState& state) {
    ShapeBatch shapes;
    for (const UIState::Stone& step : state.expectedLine) {
        if (!isFree(state, step.pos)) continue;
        sf::Color ghost = step.player == Player::BLACK ? ctx.palette.stoneBlack : ctx.palette.stoneWhite;
        ghost.a = EXPECTED_ALPHA;
        shapes.disc(boardToScreen(step.pos), STONE_RADIUS, ghost);
    }
    shapes.draw(ctx);
    for (const UIState::Stone& step : state.expectedLine)
        if (isFree(state, step.pos))
            Draw::centeredText(ctx, std::to_string(step.moveNumber), SMALL_FONT_SIZE, boardToScreen(step.pos),
                               step.player == Player::BLACK ? ctx.palette.stoneWhite : ctx.palette.stoneBlack);
}

// Pro opening: the square around the centre where Black's second stone may not go.
void drawProZone(const RenderContext& ctx, const UIState& state) {
    if (!state.showProZone) return;
    const int reach = Rules::PRO_MIN_DISTANCE - 1;
    const sf::Vector2f half{Layout::CELL_SIZE / 2.f, Layout::CELL_SIZE / 2.f};
    const sf::Vector2f topLeft = boardToScreen(Rules::BOARD_CENTER.moved({-1, -1}, reach)) - half;
    const sf::Vector2f bottomRight = boardToScreen(Rules::BOARD_CENTER.moved({1, 1}, reach)) + half;
    Draw::rect(ctx, {topLeft, bottomRight - topLeft}, sf::Color::Transparent, ctx.palette.markForbidden,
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
    drawLines(ctx, state);
    drawStoneMarks(ctx, state);
    drawMoveNumbers(ctx, state);
    drawCellMarks(ctx, state);
    drawExpectedLine(ctx, state);
    drawProZone(ctx, state);
    drawHover(ctx, state);
}
