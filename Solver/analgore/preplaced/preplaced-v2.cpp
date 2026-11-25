// Solver/analgore/preplaced/preplaced-v2.cpp (Bitmask + MRV Fail-First, Stack-Only)

// Malas menjelaskan, intinya mirip kyk holes sebelumnya

#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

void dfsMRV(int n, uint32_t mask, uint32_t remRows, uint32_t cols, uint64_t d1, uint64_t d2,
            int* cur, std::vector<std::vector<int>>& sols) {
    if (!remRows) {
        sols.emplace_back(cur, cur + n);
        NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi " + std::to_string(sols.size()));
        return;
    }

    int bestR = -1, bestCnt = 64;
    uint32_t bestSafe = 0;
    for (uint32_t m = remRows; m; m &= m - 1) {
        int r = __builtin_ctz(m);
        uint32_t atkD1 = static_cast<uint32_t>(d1 >> (n - 1 - r)) & mask;
        uint32_t atkD2 = static_cast<uint32_t>(d2 >> r) & mask;
        uint32_t safe = mask & ~(cols | atkD1 | atkD2);
        int cnt = __builtin_popcount(safe);
        if (cnt == 0) return;
        if (cnt < bestCnt) {
            bestCnt = cnt;
            bestR = r;
            bestSafe = safe;
            if (cnt == 1) break;
        }
    }

    uint32_t nextRows = remRows ^ (1u << bestR);
    while (bestSafe) {
        uint32_t bit = bestSafe & -bestSafe;
        int c = __builtin_ctz(bit);
        cur[bestR] = c;
        dfsMRV(n, mask, nextRows, cols | bit,
               d1 | (1ULL << (n - 1 - bestR + c)),
               d2 | (1ULL << (bestR + c)),
               cur, sols);
        bestSafe &= bestSafe - 1;
    }
}

} // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
    std::vector<std::vector<int>> sols;
    if (n <= 0 || n > 31) return sols;

    const uint32_t mask = (1u << n) - 1u;
    uint32_t remRows = mask, cols = 0;
    uint64_t d1 = 0, d2 = 0;
    int cur[32];

    for (const auto& [r, c] : preplaced) {
        if (r < 0 || r >= n || c < 0 || c >= n) return sols;
        uint32_t rBit = 1u << r, cBit = 1u << c;
        uint64_t d1Bit = 1ULL << (n - 1 - r + c);
        uint64_t d2Bit = 1ULL << (r + c);
        if (!(remRows & rBit) || (cols & cBit) || (d1 & d1Bit) || (d2 & d2Bit)) return sols;
        remRows ^= rBit;
        cols |= cBit;
        d1 |= d1Bit;
        d2 |= d2Bit;
        cur[r] = c;
    }

    dfsMRV(n, mask, remRows, cols, d1, d2, cur, sols);
    return sols;
}