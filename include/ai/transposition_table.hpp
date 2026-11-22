#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// Memory of the positions already searched. The same position is reached through many move
// orders (A then B, or B then A), and again at each deepening pass: its result is stored under
// the position's hash and reused instead of being searched again. Even when the stored search
// was too shallow to reuse its score, its best move is tried first, which is what makes
// alpha-beta prune the most.
//
// Fixed size: a new entry simply replaces the one in its slot, so memory never grows.
class TranspositionTable {
public:
    // Alpha-beta often proves only a bound on a score, not its exact value.
    enum Bound : std::uint8_t { EXACT, LOWER, UPPER };

    struct Entry {
        std::uint64_t key = 0;
        std::int32_t score = 0;
        std::int16_t move = -1;  // best move found (SearchBoard index), -1 if none
        std::int8_t depth = -1;  // how many moves ahead the score looks
        Bound bound = EXACT;
    };

    explicit TranspositionTable(std::size_t entries = std::size_t{1} << 18) : m_entries(entries) {}

    const Entry* find(std::uint64_t key) const {
        const Entry& entry = m_entries[key & (m_entries.size() - 1)];
        return entry.key == key && entry.depth >= 0 ? &entry : nullptr;
    }

    void store(std::uint64_t key, int depth, int score, Bound bound, int move) {
        m_entries[key & (m_entries.size() - 1)] = {key, score, static_cast<std::int16_t>(move),
                                                   static_cast<std::int8_t>(depth), bound};
    }

private:
    std::vector<Entry> m_entries;  // size is a power of two
};
