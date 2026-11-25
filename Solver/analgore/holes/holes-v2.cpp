// Solver/analgore/holes/holes-v2.cpp

// Intinya pakai konsep yang di matkul AI, yaitu CSP lebih tepatnya MRV
// Biasanya sih contohnya dipake buat nganuin peta, i mean coloring
// Tapi sekarang buat ngecek branch bawahnya perlu diprune atau kagak

#include "nqueens.h"
#include <cstdint>
#include <string>
#include <vector>

namespace {

void dfsMRV(int n, uint32_t mask, uint32_t remRows, uint32_t cols, uint64_t d1, uint64_t d2,
            const uint32_t* rowAllowed, int* cur, std::vector<std::vector<int>>& sols) {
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
        uint32_t safe = rowAllowed[r] & ~(cols | atkD1 | atkD2);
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
               rowAllowed, cur, sols);
        bestSafe &= bestSafe - 1;
    }
}

} // namespace

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
    std::vector<std::vector<int>> sols;
    if (n <= 0 || n > 31 || static_cast<int>(grid.size()) != n) return sols;

    const uint32_t mask = (1u << n) - 1u;
    uint32_t rowAllowed[32];
    for (int r = 0; r < n; ++r) {
        if (static_cast<int>(grid[r].size()) != n) return sols;
        uint32_t allow = 0;
        for (int c = 0; c < n; ++c)
            if (grid[r][c] == '.') allow |= (1u << c);
        if (!allow) return sols;
        rowAllowed[r] = allow;
    }

    int cur[32];
    dfsMRV(n, mask, mask, 0, 0, 0, rowAllowed, cur, sols);
    return sols;
}