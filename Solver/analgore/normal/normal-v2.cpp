// Solver/analgore/normal/normal-v2.cpp

// Intinya adalah ada sebuah pattern kalau bener bener merhatiin
// Kalau sebuah kasus valid, maka pasti 90°, 180°, 270° nya pasti akan valid juga
// Udah dapet total 4 tuh wkwkwk
// Ditambah juga kalau flip secara horizontal dari kasus valid tersebut, dapet tambahan 4 lagi tuh awoawokaowk

// Juga ada perubahan tipe data dari yang punya calvin sebelumnya,
// Sebelumnya calvin pakai Int, nah masalahnya ini kita pake bitwise
// Maksud gw yak, kalo semisal hasil akhirnya negatif gimana?
// berabe tuh gegara ada signednya, ya masalah itu udah belajar di OAK lah ya
#include "nqueens.h"
#include <cstdint>
#include <string>
#include <vector>

namespace {

std::vector<int> rot90(const std::vector<int>& s) {
    int n = static_cast<int>(s.size());
    std::vector<int> r(n);
    for (int i = 0; i < n; ++i) r[s[i]] = n - 1 - i;
    return r;
}

std::vector<int> flipH(const std::vector<int>& s) {
    int n = static_cast<int>(s.size());
    std::vector<int> r(n);
    for (int i = 0; i < n; ++i) r[i] = n - 1 - s[i];
    return r;
}

void emitOrbit(const std::vector<int>& cur, std::vector<std::vector<int>>& sols, bool checkCanonical) {
    std::vector<int> orb[8];
    orb[0] = cur;
    for (int i = 1; i < 4; ++i) orb[i] = rot90(orb[i - 1]);
    for (int i = 0; i < 4; ++i) orb[i + 4] = flipH(orb[i]);

    if (checkCanonical) {
        for (int i = 1; i < 8; ++i)
            if (orb[i] < orb[0]) return;
    }

    bool keep[8];
    for (int i = 0; i < 8; ++i) {
        keep[i] = true;
        for (int j = 0; j < i; ++j)
            if (orb[i] == orb[j]) { keep[i] = false; break; }
    }
    for (int i = 0; i < 8; ++i) {
        if (keep[i]) {
            sols.push_back(std::move(orb[i]));
            NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi " + std::to_string(sols.size()));
        }
    }
}

void dfsCorner(int r, int n, int c1, uint64_t mask, uint64_t cols, uint64_t d1, uint64_t d2,
               std::vector<int>& cur, std::vector<std::vector<int>>& sols) {
    if (r == n) { emitOrbit(cur, sols, false); return; }
    uint64_t safe = (~(cols | d1 | d2)) & mask;
    if (r < c1) safe &= ~2ULL;
    while (safe) {
        uint64_t bit = safe & -safe;
        cur[r] = __builtin_ctzll(bit);
        dfsCorner(r + 1, n, c1, mask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, sols);
        safe &= safe - 1;
    }
}

void dfsSide(int r, int n, int c0, uint64_t mask, uint64_t sideMask, uint64_t botMask,
             uint64_t cols, uint64_t d1, uint64_t d2,
             std::vector<int>& cur, std::vector<std::vector<int>>& sols) {
    if (r == n) { emitOrbit(cur, sols, true); return; }
    uint64_t rowMask = (r == n - 1) ? botMask : ((r < c0 || r > n - 1 - c0) ? sideMask : mask);
    uint64_t safe = (~(cols | d1 | d2)) & rowMask;
    while (safe) {
        uint64_t bit = safe & -safe;
        cur[r] = __builtin_ctzll(bit);
        dfsSide(r + 1, n, c0, mask, sideMask, botMask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, sols);
        safe &= safe - 1;
    }
}

} // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> sols;
    if (n <= 0 || n > 64) return sols;
    if (n == 1) {
        sols.push_back({0});
        NQ_SNAPSHOT(nq::queensOf(sols.back()), "solusi 1");
        return sols;
    }

    const uint64_t mask = (n == 64) ? ~0ULL : (1ULL << n) - 1;
    const uint64_t sideMask = mask & ~(1ULL | (1ULL << (n - 1)));
    std::vector<int> cur(n);

    cur[0] = 0;
    for (int c1 = 2; c1 < n; ++c1) {
        cur[1] = c1;
        uint64_t b1 = 1ULL << c1;
        dfsCorner(2, n, c1, mask, 1ULL | b1, (2ULL | b1) << 1, b1 >> 1, cur, sols);
    }

    for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
        cur[0] = c0;
        uint64_t b0 = 1ULL << c0;
        uint64_t botMask = ((1ULL << (n - 2 * c0)) - 1ULL) << c0;
        dfsSide(1, n, c0, mask, sideMask, botMask, b0, b0 << 1, b0 >> 1, cur, sols);
    }

    return sols;
}