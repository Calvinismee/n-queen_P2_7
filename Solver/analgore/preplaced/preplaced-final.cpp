#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kMaxN = 12;
constexpr int kMaxSols = 14200;

struct PreplacedSolver {
    uint8_t buf[kMaxSols * kMaxN];
    int solCount = 0;
    int n = 0, nm1 = 0;
    uint32_t mask = 0, freeMask = 0, fixedRows = 0;
    bool transposed = false, vflip = false;
    uint32_t rmask[kMaxN];
    uint32_t allow[kMaxN];
    uint8_t cur[kMaxN];

    inline void pushRaw(const uint8_t* p) {
        uint8_t* dst = buf + solCount * n;
        if (!transposed) {
            if (!vflip) { for (int i = 0; i < n; ++i) dst[i] = p[i]; }
            else { for (int i = 0; i < n; ++i) dst[nm1 - i] = p[i]; }
        } else {
            if (!vflip) { for (int i = 0; i < n; ++i) dst[p[i]] = static_cast<uint8_t>(i); }
            else { for (int i = 0; i < n; ++i) dst[p[i]] = static_cast<uint8_t>(nm1 - i); }
        }
        ++solCount;
    }

    inline void emitAll8(const uint8_t* p) {
        uint8_t* d0 = buf + solCount * n;
        uint8_t* d1 = d0 + n; uint8_t* d2 = d1 + n; uint8_t* d3 = d2 + n;
        uint8_t* d4 = d3 + n; uint8_t* d5 = d4 + n; uint8_t* d6 = d5 + n; uint8_t* d7 = d6 + n;
        for (int i = 0; i < n; ++i) {
            uint8_t c = p[i], nc = static_cast<uint8_t>(nm1 - c), ni = static_cast<uint8_t>(nm1 - i);
            d0[i] = c; d1[c] = ni; d2[ni] = nc; d3[nc] = static_cast<uint8_t>(i);
            d4[i] = nc; d5[c] = static_cast<uint8_t>(i); d6[ni] = c; d7[nc] = ni;
        }
        solCount += 8;
    }

    __attribute__((noinline)) void emitD4Tied(const uint8_t* p) {
        uint8_t orb[8][kMaxN];
        for (int i = 0; i < n; ++i) orb[0][i] = p[i];
        for (int k = 1; k < 4; ++k)
            for (int i = 0; i < n; ++i) orb[k][orb[k - 1][i]] = static_cast<uint8_t>(nm1 - i);
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < n; ++i) orb[k + 4][i] = static_cast<uint8_t>(nm1 - orb[k][i]);

        const uint8_t c0 = p[0];
        for (int k = 1; k < 8; ++k) {
            if (orb[k][0] != c0) continue;
            for (int i = 1; i < n; ++i) {
                if (orb[k][i] != orb[0][i]) {
                    if (orb[k][i] < orb[0][i]) return;
                    break;
                }
            }
        }

        int kept[8], nKept = 0;
        for (int k = 0; k < 8; ++k) {
            bool dup = false;
            for (int j = 0; j < nKept && !dup; ++j) {
                const uint8_t* prev = orb[kept[j]];
                bool eq = true;
                for (int i = 0; i < n; ++i)
                    if (orb[k][i] != prev[i]) { eq = false; break; }
                if (eq) dup = true;
            }
            if (!dup) {
                kept[nKept++] = k;
                uint8_t* dst = buf + solCount * n;
                for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
                ++solCount;
            }
        }
    }

    // mode: 0 = D4 corner, 1 = D4 side, 2 = preplaced fast 5-row unroll
    inline void emitFast5Leaf(const uint32_t* curBits, int mode) {
        uint8_t p[kMaxN] = {};
        for (int i = 0; i < n; ++i) p[i] = static_cast<uint8_t>(__builtin_ctz(curBits[i]));
        if (mode == 2) { pushRaw(p); return; }
        if (mode == 1) {
            const int c0 = p[0], hi = nm1 - c0;
            if ((p[nm1] == hi) || (p[hi] == 0) || (p[c0] == nm1)) {
                emitD4Tied(p);
                return;
            }
        }
        emitAll8(p);
    }

    void dfsFast5(int r, int mode, uint32_t cols, uint32_t d1, uint32_t d2, uint32_t* curBits) {
        if (r == n - 5) {
            const uint32_t rem = freeMask & ~cols;
            uint32_t safe4 = rem & ~(d1 | d2) & rmask[n - 5];
            if (!safe4) return;
            const uint32_t a3 = rem & ~((d1 << 1) | (d2 >> 1)) & rmask[n - 4];
            if (!a3) return;
            const uint32_t a2 = rem & ~((d1 << 2) | (d2 >> 2)) & rmask[n - 3];
            if (!a2) return;
            const uint32_t a1 = rem & ~((d1 << 3) | (d2 >> 3)) & rmask[n - 2];
            if (!a1) return;
            const uint32_t a0 = rem & ~((d1 << 4) | (d2 >> 4)) & rmask[n - 1];
            if (!a0) return;
            if ((safe4 | a3 | a2 | a1 | a0) != rem) return;

            do {
                uint32_t b4 = safe4 & -safe4; safe4 &= safe4 - 1;
                uint32_t rem4 = rem ^ b4;
                uint32_t safe3 = a3 & ~(b4 | (b4 << 1) | (b4 >> 1));
                if (!safe3) continue;
                uint32_t c2 = a2 & ~(b4 | (b4 << 2) | (b4 >> 2));
                if (!c2) continue;
                uint32_t c1 = a1 & ~(b4 | (b4 << 3) | (b4 >> 3));
                if (!c1) continue;
                uint32_t c0 = a0 & ~(b4 | (b4 << 4) | (b4 >> 4));
                if (!c0) continue;
                if ((safe3 | c2 | c1 | c0) != rem4) continue;
                curBits[n - 5] = b4;
                do {
                    uint32_t b3 = safe3 & -safe3; safe3 &= safe3 - 1;
                    uint32_t rem3 = rem4 ^ b3;
                    uint32_t safe0 = c2 & ~(b3 | (b3 << 1) | (b3 >> 1));
                    if (!safe0) continue;
                    uint32_t cand1 = c1 & ~(b3 | (b3 << 2) | (b3 >> 2));
                    if (!cand1) continue;
                    uint32_t cand2 = c0 & ~(b3 | (b3 << 3) | (b3 >> 3));
                    if (!cand2) continue;
                    if ((safe0 | cand1 | cand2) != rem3) continue;
                    curBits[n - 4] = b3;
                    do {
                        uint32_t b0 = safe0 & -safe0; safe0 &= safe0 - 1;
                        uint32_t s1 = cand1 & ~(b0 | (b0 << 1) | (b0 >> 1));
                        if (!s1) continue;
                        uint32_t s2base = cand2 & ~(b0 | (b0 << 2) | (b0 >> 2));
                        if (!s2base) continue;
                        curBits[n - 3] = b0;
                        do {
                            uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                            uint32_t b2 = s2base & ~(b1 | (b1 << 1) | (b1 >> 1));
                            if (!b2) continue;
                            curBits[n - 2] = b1; curBits[n - 1] = b2;
                            emitFast5Leaf(curBits, mode);
                        } while (s1);
                    } while (safe0);
                } while (safe3);
            } while (safe4);
            return;
        }

        if (fixedRows & (1u << r)) {
            dfsFast5(r + 1, mode, cols, d1 << 1, d2 >> 1, curBits);
            return;
        }
        uint32_t safe = (~(cols | d1 | d2)) & rmask[r];
        while (safe) {
            uint32_t bit = safe & -safe; safe &= safe - 1;
            curBits[r] = bit;
            dfsFast5(r + 1, mode, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, curBits);
        }
    }

    __attribute__((noinline)) void solveD4Empty() {
        freeMask = mask;
        fixedRows = 0;
        const uint32_t sideMask = mask & ~(1u | (1u << nm1));
        uint32_t curBits[kMaxN] = {};

        curBits[0] = 1u;
        for (int c1 = 2; c1 < n; ++c1) {
            for (int r = 2; r < n; ++r) rmask[r] = (r < c1) ? (mask & ~2u) : mask;
            uint32_t b1 = 1u << c1;
            curBits[1] = b1;
            dfsFast5(2, 0, 1u | b1, (2u | b1) << 1, b1 >> 1, curBits);
        }

        for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
            for (int r = 1; r < nm1; ++r) rmask[r] = (r < c0 || r > nm1 - c0) ? sideMask : mask;
            rmask[nm1] = ((1u << (n - 2 * c0)) - 1u) << c0;
            uint32_t b0 = 1u << c0;
            curBits[0] = b0;
            dfsFast5(1, 1, b0, b0 << 1, b0 >> 1, curBits);
        }
    }

    inline uint32_t safeOf(int r, uint32_t cols, uint32_t d1, uint32_t d2) const {
        return allow[r] & ~(cols | (d1 >> (nm1 - r)) | (d2 >> r));
    }

    void dfsMRV(uint32_t remRows, uint32_t cols, uint32_t d1, uint32_t d2) {
        while (true) {
            if (!remRows) { pushRaw(cur); return; }

            uint32_t rem2 = remRows & (remRows - 1);
            if (!rem2) {
                int r = __builtin_ctz(remRows);
                uint32_t safe = safeOf(r, cols, d1, d2);
                if (safe) { cur[r] = static_cast<uint8_t>(__builtin_ctz(safe)); pushRaw(cur); }
                return;
            }

            uint32_t rem3 = rem2 & (rem2 - 1);
            if (!rem3) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2);
                uint32_t s1 = safeOf(r1, cols, d1, d2); if (!s1) return;
                uint32_t s2 = safeOf(r2, cols, d1, d2); if (!s2) return;
                if ((s1 | s2) != (freeMask & ~cols)) return;
                const int d12 = r2 - r1;
                do {
                    uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                    uint32_t b2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12));
                    if (b2) {
                        cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                        cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                        pushRaw(cur);
                    }
                } while (s1);
                return;
            }

            uint32_t rem4 = rem3 & (rem3 - 1);
            if (!rem4) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2), r3 = __builtin_ctz(rem3);
                uint32_t s1 = safeOf(r1, cols, d1, d2); if (!s1) return;
                uint32_t s2 = safeOf(r2, cols, d1, d2); if (!s2) return;
                uint32_t s3 = safeOf(r3, cols, d1, d2); if (!s3) return;
                const uint32_t remCols = freeMask & ~cols;
                if ((s1 | s2 | s3) != remCols) return;
                const int d12 = r2 - r1, d13 = r3 - r1, d23 = r3 - r2;
                do {
                    uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                    uint32_t k2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12)); if (!k2) continue;
                    uint32_t k3 = s3 & ~(b1 | (b1 << d13) | (b1 >> d13)); if (!k3) continue;
                    if ((k2 | k3) != (remCols ^ b1)) continue;
                    do {
                        uint32_t b2 = k2 & -k2; k2 &= k2 - 1;
                        uint32_t b3 = k3 & ~(b2 | (b2 << d23) | (b2 >> d23));
                        if (b3) {
                            cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                            cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                            cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                            pushRaw(cur);
                        }
                    } while (k2);
                } while (s1);
                return;
            }

            if ((rem4 & (rem4 - 1)) == 0) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2), r3 = __builtin_ctz(rem3), r4 = __builtin_ctz(rem4);
                uint32_t s1 = safeOf(r1, cols, d1, d2); if (!s1) return;
                uint32_t s2 = safeOf(r2, cols, d1, d2); if (!s2) return;
                uint32_t s3 = safeOf(r3, cols, d1, d2); if (!s3) return;
                uint32_t s4 = safeOf(r4, cols, d1, d2); if (!s4) return;
                const uint32_t remCols = freeMask & ~cols;
                if ((s1 | s2 | s3 | s4) != remCols) return;
                const int d12 = r2 - r1, d13 = r3 - r1, d14 = r4 - r1;
                const int d23 = r3 - r2, d24 = r4 - r2, d34 = r4 - r3;
                do {
                    uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                    uint32_t m2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12)); if (!m2) continue;
                    uint32_t m3 = s3 & ~(b1 | (b1 << d13) | (b1 >> d13)); if (!m3) continue;
                    uint32_t m4 = s4 & ~(b1 | (b1 << d14) | (b1 >> d14)); if (!m4) continue;
                    if ((m2 | m3 | m4) != (remCols ^ b1)) continue;
                    do {
                        uint32_t b2 = m2 & -m2; m2 &= m2 - 1;
                        uint32_t k3 = m3 & ~(b2 | (b2 << d23) | (b2 >> d23)); if (!k3) continue;
                        uint32_t k4 = m4 & ~(b2 | (b2 << d24) | (b2 >> d24)); if (!k4) continue;
                        if ((k3 | k4) != (remCols ^ b1 ^ b2)) continue;
                        do {
                            uint32_t b3 = k3 & -k3; k3 &= k3 - 1;
                            uint32_t b4 = k4 & ~(b3 | (b3 << d34) | (b3 >> d34));
                            if (b4) {
                                cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                                cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                                cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                                cur[r4] = static_cast<uint8_t>(__builtin_ctz(b4));
                                pushRaw(cur);
                            }
                        } while (k3);
                    } while (m2);
                } while (s1);
                return;
            }

            int bestR = -1, bestCnt = 32;
            uint32_t bestSafe = 0, seen1 = 0, seen2 = 0, seen3 = 0;
            uint32_t rowSafe[kMaxN];

            for (uint32_t m = remRows; m; m &= m - 1) {
                int r = __builtin_ctz(m);
                uint32_t safe = safeOf(r, cols, d1, d2);
                if (!safe) return;
                rowSafe[r] = safe;
                seen3 |= (seen2 & safe);
                seen2 |= (seen1 & safe);
                seen1 |= safe;
                int cnt = __builtin_popcount(safe);
                if (cnt < bestCnt) {
                    bestCnt = cnt; bestR = r; bestSafe = safe;
                    if (cnt == 1) break;
                }
            }

            if (bestCnt == 1) {
                int c = __builtin_ctz(bestSafe);
                cur[bestR] = static_cast<uint8_t>(c);
                remRows ^= (1u << bestR);
                cols |= bestSafe;
                d1 |= (1u << (nm1 - bestR + c));
                d2 |= (1u << (bestR + c));
                continue;
            }

            const uint32_t remCols = freeMask & ~cols;
            if (seen1 != remCols) return;

            uint32_t uniq = seen1 & ~seen2;
            if (uniq) {
                uint32_t bit = uniq & -uniq;
                int c = __builtin_ctz(bit), ur = -1;
                for (uint32_t m = remRows; m; m &= m - 1) {
                    int r = __builtin_ctz(m);
                    if (rowSafe[r] & bit) { ur = r; break; }
                }
                cur[ur] = static_cast<uint8_t>(c);
                remRows ^= (1u << ur);
                cols |= bit;
                d1 |= (1u << (nm1 - ur + c));
                d2 |= (1u << (ur + c));
                continue;
            }

            uint32_t cnt2 = seen2 & ~seen3;
            if (bestCnt > 2 && cnt2) {
                uint32_t bit = cnt2 & -cnt2;
                int c = __builtin_ctz(bit);
                uint32_t ncols = cols | bit;
                for (uint32_t m = remRows; m; m &= m - 1) {
                    int r = __builtin_ctz(m);
                    if (rowSafe[r] & bit) {
                        cur[r] = static_cast<uint8_t>(c);
                        dfsMRV(remRows ^ (1u << r), ncols,
                               d1 | (1u << (nm1 - r + c)), d2 | (1u << (r + c)));
                    }
                }
                return;
            }

            uint32_t nextRows = remRows ^ (1u << bestR);
            do {
                uint32_t bit = bestSafe & -bestSafe; bestSafe &= bestSafe - 1;
                int c = __builtin_ctz(bit);
                cur[bestR] = static_cast<uint8_t>(c);
                dfsMRV(nextRows, cols | bit,
                       d1 | (1u << (nm1 - bestR + c)), d2 | (1u << (bestR + c)));
            } while (bestSafe);
            return;
        }
    }
};

inline std::vector<std::vector<int>> unpackSols(int n, const uint8_t* buf, int count) {
    if (count == 0) return {};
    std::vector<std::vector<int>> sols;
    sols.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        const uint8_t* src = buf + i * n;
        sols.emplace_back(src, src + n);
    }
    if (snapshotsEnabled())
        for (size_t i = 0; i < sols.size(); ++i)
            NQ_SNAPSHOT(nq::queensOf(sols[i]), "solusi " + std::to_string(i + 1));
    return sols;
}

} // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
    if (n < 1 || n > kMaxN) return {};
    const int P = static_cast<int>(preplaced.size());
    if (P > n) return {};

    if (n == 1) {
        if (P == 0 || (preplaced[0].first == 0 && preplaced[0].second == 0)) {
            std::vector<std::vector<int>> sols = {{0}};
            NQ_SNAPSHOT(nq::queensOf(sols[0]), "solusi 1");
            return sols;
        }
        return {};
    }
    if (n <= 3) return {};

    const uint32_t mask = (1u << n) - 1u;
    const int nm1 = n - 1;

    if (P == 0) {
        PreplacedSolver ps;
        ps.n = n; ps.nm1 = nm1; ps.mask = mask;
        if (n <= 6) {
            ps.freeMask = mask;
            for (int r = 0; r < n; ++r) ps.allow[r] = mask;
            ps.dfsMRV(mask, 0, 0, 0);
        } else {
            ps.solveD4Empty();
        }
        return unpackSols(n, ps.buf, ps.solCount);
    }

    uint32_t fixedRows = 0, fixedCols = 0, fixedD1 = 0, fixedD2 = 0;
    uint8_t cur[kMaxN];

    for (const auto& [r, c] : preplaced) {
        if (r < 0 || r >= n || c < 0 || c >= n) return {};
        uint32_t rBit = 1u << r, cBit = 1u << c;
        uint32_t d1Bit = 1u << (nm1 - r + c), d2Bit = 1u << (r + c);
        if ((fixedRows & rBit) || (fixedCols & cBit) || (fixedD1 & d1Bit) || (fixedD2 & d2Bit))
            return {};
        fixedRows |= rBit; fixedCols |= cBit; fixedD1 |= d1Bit; fixedD2 |= d2Bit;
        cur[r] = static_cast<uint8_t>(c);
    }

    uint32_t rowAllow[kMaxN];
    uint32_t remRows = mask ^ fixedRows;
    uint32_t freeCols = mask ^ fixedCols;

    if (remRows) {
        uint32_t seen1 = 0, seen2 = 0;
        bool hasSingle = false;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            uint32_t safe = freeCols & ~((fixedD1 >> (nm1 - r)) | (fixedD2 >> r));
            if (!safe) return {};
            rowAllow[r] = safe;
            if ((safe & (safe - 1)) == 0) hasSingle = true;
            seen2 |= (seen1 & safe);
            seen1 |= safe;
        }
        if (seen1 != freeCols) return {};

        auto placeFixed = [&](int r, int c) -> bool {
            uint32_t rBit = 1u << r, cBit = 1u << c;
            uint32_t d1Bit = 1u << (nm1 - r + c), d2Bit = 1u << (r + c);
            if ((fixedCols & cBit) || (fixedD1 & d1Bit) || (fixedD2 & d2Bit)) return false;
            fixedRows |= rBit; fixedCols |= cBit; fixedD1 |= d1Bit; fixedD2 |= d2Bit;
            remRows ^= rBit; freeCols ^= cBit;
            cur[r] = static_cast<uint8_t>(c);
            for (uint32_t m2 = remRows; m2; m2 &= m2 - 1) {
                int r2 = __builtin_ctz(m2);
                rowAllow[r2] &= ~(cBit | (d1Bit >> (nm1 - r2)) | (d2Bit >> r2));
                if (!rowAllow[r2]) return false;
            }
            return true;
        };

        bool needProp = hasSingle || ((seen1 & ~seen2) != 0);
        while (needProp && remRows) {
            needProp = false;
            for (uint32_t m = remRows; m; m &= m - 1) {
                int r = __builtin_ctz(m);
                uint32_t safe = rowAllow[r];
                if ((safe & (safe - 1)) == 0) {
                    if (!placeFixed(r, __builtin_ctz(safe))) return {};
                    needProp = true;
                    break;
                }
            }
            if (needProp || !remRows) continue;

            seen1 = 0; seen2 = 0;
            for (uint32_t m = remRows; m; m &= m - 1) {
                uint32_t safe = rowAllow[__builtin_ctz(m)];
                seen2 |= (seen1 & safe);
                seen1 |= safe;
            }
            if (seen1 != freeCols) return {};

            uint32_t hidden = seen1 & ~seen2;
            if (hidden) {
                uint32_t cBit = hidden & -hidden;
                int ur = -1;
                for (uint32_t m = remRows; m; m &= m - 1) {
                    int r = __builtin_ctz(m);
                    if (rowAllow[r] & cBit) { ur = r; break; }
                }
                if (!placeFixed(ur, __builtin_ctz(cBit))) return {};
                needProp = true;
            }
        }
    }

    if (!remRows) {
        std::vector<std::vector<int>> sols(1, std::vector<int>(cur, cur + n));
        NQ_SNAPSHOT(nq::queensOf(sols[0]), "solusi 1");
        return sols;
    }

    PreplacedSolver ps;
    ps.n = n; ps.nm1 = nm1; ps.mask = mask;

    const int remCnt = __builtin_popcount(remRows);
    if (n >= 8 && remCnt >= n - 2) {
        const uint32_t bot5 = 0x1Fu << (n - 5), top5 = 0x1Fu;
        const bool rBot = (fixedRows & bot5) == 0, rTop = (fixedRows & top5) == 0;
        const bool cBot = (fixedCols & bot5) == 0, cTop = (fixedCols & top5) == 0;
        if (rBot || rTop || cBot || cTop) {
            uint32_t curBits[kMaxN] = {};
            ps.fixedRows = 0;
            if (rBot || rTop) {
                ps.freeMask = freeCols;
                ps.vflip = !rBot;
                for (int r = 0; r < n; ++r) {
                    int nr = ps.vflip ? (nm1 - r) : r;
                    if (fixedRows & (1u << r)) {
                        ps.fixedRows |= (1u << nr);
                        curBits[nr] = 1u << cur[r];
                        ps.rmask[nr] = 0;
                    } else {
                        ps.rmask[nr] = rowAllow[r];
                    }
                }
            } else {
                ps.transposed = true;
                ps.freeMask = remRows;
                ps.vflip = !cBot;
                uint32_t colAllow[kMaxN] = {};
                for (uint32_t m = remRows; m; m &= m - 1) {
                    int r = __builtin_ctz(m);
                    for (uint32_t mc = rowAllow[r]; mc; mc &= mc - 1)
                        colAllow[__builtin_ctz(mc)] |= (1u << r);
                }
                for (int r = 0; r < n; ++r) {
                    if (fixedRows & (1u << r)) {
                        int nc = ps.vflip ? (nm1 - cur[r]) : cur[r];
                        ps.fixedRows |= (1u << nc);
                        curBits[nc] = 1u << r;
                    }
                }
                for (int c = 0; c < n; ++c) {
                    int nc = ps.vflip ? (nm1 - c) : c;
                    ps.rmask[nc] = (fixedCols & (1u << c)) ? 0u : colAllow[c];
                }
            }
            ps.dfsFast5(0, 2, 0, 0, 0, curBits);
            return unpackSols(n, ps.buf, ps.solCount);
        }
    }

    if (remCnt >= 5) {
        uint32_t colAllow[kMaxN] = {};
        int minRow = n, minCol = n, tightRows = 0, tightCols = 0;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            int pr = __builtin_popcount(rowAllow[r]);
            if (pr < minRow) minRow = pr;
            if (pr <= 2) ++tightRows;
            for (uint32_t mc = rowAllow[r]; mc; mc &= mc - 1)
                colAllow[__builtin_ctz(mc)] |= (1u << r);
        }
        for (uint32_t m = freeCols; m; m &= m - 1) {
            int pc = __builtin_popcount(colAllow[__builtin_ctz(m)]);
            if (pc < minCol) minCol = pc;
            if (pc <= 2) ++tightCols;
        }
        ps.transposed = (minCol < minRow) || (minCol == minRow && tightCols > tightRows);
        if (ps.transposed) {
            ps.freeMask = remRows;
            for (int r = 0; r < n; ++r) {
                if (fixedRows & (1u << r)) ps.cur[cur[r]] = static_cast<uint8_t>(r);
                ps.allow[r] = colAllow[r];
            }
            ps.dfsMRV(freeCols, 0, 0, 0);
        } else {
            ps.freeMask = freeCols;
            for (int r = 0; r < n; ++r) { ps.cur[r] = cur[r]; ps.allow[r] = rowAllow[r]; }
            ps.dfsMRV(remRows, 0, 0, 0);
        }
    } else {
        ps.freeMask = freeCols;
        for (int r = 0; r < n; ++r) { ps.cur[r] = cur[r]; ps.allow[r] = rowAllow[r]; }
        ps.dfsMRV(remRows, 0, 0, 0);
    }

    return unpackSols(n, ps.buf, ps.solCount);
}
