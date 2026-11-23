#pragma once

// The subject fails the project if the AI takes more than this on average to find a move.
inline constexpr float AI_TIME_LIMIT_MS = 500.f;

// Thinking time and search depth of the AI: its last move, then the extremes and the average
// over its moves so far.
struct AiStats {
    float lastMs = 0, minMs = 0, maxMs = 0, avgMs = 0;
    int lastDepth = 0, minDepth = 0, maxDepth = 0, avgDepth = 0;
};
