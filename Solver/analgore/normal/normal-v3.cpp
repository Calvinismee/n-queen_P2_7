// Solver/analgore/normal/normal-v3.cpp
#include "nqueens.h"
#include <cstdint>
#include <string>
#include <vector>

namespace {

inline void emitOrbit(int n, const int* cur, std::vector<std::vector<int>>& sols, bool check) {
    int orb[8][32];
    for (int i = 0; i < n; ++i) orb[0][i] = cur[i];
    for (int k = 1; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k][orb[k - 1][i]] = n - 1 - i;
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k + 4][i] = n - 1 - orb[k][i];

    if (!check) {
        for (int k = 0; k < 8; ++k) {
            sols.emplace_back(orb[k], orb[k] + n);
            NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi " + std::to_string(sols.size()));
        }
        return;
    }

    for (int k = 1; k < 8; ++k) {
        for (int i = 0; i < n; ++i) {
            if (orb[k][i] != orb[0][i]) {
                if (orb[k][i] < orb[0][i]) return;
                break;
            }
        }
    }

    for (int k = 0; k < 8; ++k) {
        bool dup = false;
        for (int j = 0; j < k; ++j) {
            bool eq = true;
            for (int i = 0; i < n; ++i) {
                if (orb[k][i] != orb[j][i]) { eq = false; break; }
            }
            if (eq) { dup = true; break; }
        }
        if (!dup) {
            sols.emplace_back(orb[k], orb[k] + n);
            NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi " + std::to_string(sols.size()));
        }
    }
}

void dfsCorner(int r, int n, int c1, uint32_t mask, uint32_t cols, uint32_t d1, uint32_t d2,
               int* cur, std::vector<std::vector<int>>& sols) {
    if (r == n) { emitOrbit(n, cur, sols, false); return; }
    uint32_t safe = (~(cols | d1 | d2)) & mask;
    if (r < c1) safe &= ~2u;
    while (safe) {
        uint32_t bit = safe & -safe;
        cur[r] = __builtin_ctz(bit);
        dfsCorner(r + 1, n, c1, mask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, sols);
        safe &= safe - 1;
    }
}

void dfsSide(int r, int n, int c0, uint32_t mask, uint32_t sideMask, uint32_t botMask,
             uint32_t cols, uint32_t d1, uint32_t d2, int* cur, std::vector<std::vector<int>>& sols) {
    if (r == n) { emitOrbit(n, cur, sols, true); return; }
    uint32_t rowMask = (r == n - 1) ? botMask : ((r < c0 || r > n - 1 - c0) ? sideMask : mask);
    uint32_t safe = (~(cols | d1 | d2)) & rowMask;
    while (safe) {
        uint32_t bit = safe & -safe;
        cur[r] = __builtin_ctz(bit);
        dfsSide(r + 1, n, c0, mask, sideMask, botMask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, sols);
        safe &= safe - 1;
    }
}

} // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> sols;
    if (n <= 0 || n > 31) return sols;
    if (n == 1) {
        sols.push_back({0});
        NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi 1");
        return sols;
    }

    const uint32_t mask = (1u << n) - 1u;
    const uint32_t sideMask = mask & ~(1u | (1u << (n - 1)));
    int cur[32];

    cur[0] = 0;
    for (int c1 = 2; c1 < n; ++c1) {
        cur[1] = c1;
        uint32_t b1 = 1u << c1;
        dfsCorner(2, n, c1, mask, 1u | b1, (2u | b1) << 1, b1 >> 1, cur, sols);
    }

    for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
        cur[0] = c0;
        uint32_t b0 = 1u << c0;
        uint32_t botMask = ((1u << (n - 2 * c0)) - 1u) << c0;
        dfsSide(1, n, c0, mask, sideMask, botMask, b0, b0 << 1, b0 >> 1, cur, sols);
    }

    return sols;
}