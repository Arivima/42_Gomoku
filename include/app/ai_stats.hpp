#pragma once

#include <algorithm>
#include <optional>

// The subject fails the project if the AI takes more than this on average to find a move.
inline constexpr float AI_TIME_LIMIT_MS = 500.f;

// Thinking time and search depth of the AI moves played so far.
struct AiStats {
    float lastMs = 0, minMs = 0, maxMs = 0, avgMs = 0;
    int lastDepth = 0, minDepth = 0, maxDepth = 0, avgDepth = 0;
};

class AiStatsAccumulator {
public:
    void record(float ms, int depth) {
        const bool first = (m_count == 0);
        m_stats.lastMs = ms;
        m_stats.minMs = first ? ms : std::min(m_stats.minMs, ms);
        m_stats.maxMs = first ? ms : std::max(m_stats.maxMs, ms);
        m_stats.lastDepth = depth;
        m_stats.minDepth = first ? depth : std::min(m_stats.minDepth, depth);
        m_stats.maxDepth = first ? depth : std::max(m_stats.maxDepth, depth);
        m_totalMs += ms;
        m_totalDepth += depth;
        ++m_count;
    }

    // nullopt until the AI has played once.
    std::optional<AiStats> summary() const {
        if (m_count == 0) return std::nullopt;
        AiStats stats = m_stats;
        stats.avgMs = m_totalMs / static_cast<float>(m_count);
        stats.avgDepth = m_totalDepth / m_count;
        return stats;
    }

private:
    AiStats m_stats;
    float m_totalMs = 0;
    int m_totalDepth = 0;
    int m_count = 0;
};
