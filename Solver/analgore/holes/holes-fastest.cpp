#include "nqueens.h"
#include <cstdint>
#include <string>
#include <vector>

namespace {

constexpr int kMaxN = 12;
constexpr int kMaxSols = 14200;

inline uint32_t revBits(uint32_t x, int n) {
    uint32_t out = 0;
    for (int i = 0; i < n; ++i)
        if (x & (1u << i)) out |= (1u << (n - 1 - i));
    return out;
}

struct HolesSolver {
    uint8_t buf[kMaxSols * kMaxN];
    int solCount = 0;
    uint32_t rmask[kMaxN];
    uint8_t ok[kMaxN][kMaxN];

    inline void pushRaw(int n, const uint8_t* cur) {
        uint8_t* dst = buf + solCount * n;
        for (int i = 0; i < n; ++i) dst[i] = cur[i];
        ++solCount;
    }

    __attribute__((noinline)) void emitOneOrient(int n, const uint8_t* cur, int k) {
        uint8_t* dst = buf + solCount * n;
        switch (k) {
            case 0: for (int i = 0; i < n; ++i) dst[i] = cur[i]; break;
            case 1: for (int i = 0; i < n; ++i) dst[cur[i]] = static_cast<uint8_t>(n - 1 - i); break;
            case 2: for (int i = 0; i < n; ++i) dst[n - 1 - i] = static_cast<uint8_t>(n - 1 - cur[i]); break;
            case 3: for (int i = 0; i < n; ++i) dst[n - 1 - cur[i]] = static_cast<uint8_t>(i); break;
            case 4: for (int i = 0; i < n; ++i) dst[i] = static_cast<uint8_t>(n - 1 - cur[i]); break;
            case 5: for (int i = 0; i < n; ++i) dst[cur[i]] = static_cast<uint8_t>(i); break;
            case 6: for (int i = 0; i < n; ++i) dst[n - 1 - i] = cur[i]; break;
            case 7: for (int i = 0; i < n; ++i) dst[n - 1 - cur[i]] = static_cast<uint8_t>(n - 1 - i); break;
        }
        ++solCount;
    }

    inline void emitAll8(int n, const uint8_t* cur) {
        uint8_t* d0 = buf + solCount * n;
        uint8_t* d1 = d0 + n; uint8_t* d2 = d1 + n; uint8_t* d3 = d2 + n;
        uint8_t* d4 = d3 + n; uint8_t* d5 = d4 + n; uint8_t* d6 = d5 + n; uint8_t* d7 = d6 + n;
        const int nm1 = n - 1;
        for (int i = 0; i < n; ++i) {
            uint8_t c = cur[i], nc = static_cast<uint8_t>(nm1 - c), ni = static_cast<uint8_t>(nm1 - i);
            d0[i] = c; d1[c] = ni; d2[ni] = nc; d3[nc] = static_cast<uint8_t>(i);
            d4[i] = nc; d5[c] = static_cast<uint8_t>(i); d6[ni] = c; d7[nc] = ni;
        }
        solCount += 8;
    }

    __attribute__((noinline)) void emitD4Tied(int n, const uint8_t* cur, uint32_t emitMask) {
        uint8_t orb[8][kMaxN];
        for (int i = 0; i < n; ++i) orb[0][i] = cur[i];
        for (int k = 1; k < 4; ++k)
            for (int i = 0; i < n; ++i) orb[k][orb[k - 1][i]] = static_cast<uint8_t>(n - 1 - i);
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < n; ++i) orb[k + 4][i] = static_cast<uint8_t>(n - 1 - orb[k][i]);

        const uint8_t c0 = cur[0];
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
        while (emitMask) {
            int k = __builtin_ctz(emitMask);
            emitMask &= emitMask - 1;
            bool dup = false;
            for (int j = 0; j < nKept && !dup; ++j) {
                const uint8_t* prev = orb[kept[j]];
                bool eq = true;
                for (int i = 0; i < n; ++i)
                    if (orb[k][i] != prev[i]) { eq = false; break; }
                if (eq) dup = true;
            }
            if (!dup) { kept[nKept++] = k; pushRaw(n, orb[k]); }
        }
    }

    template <bool Filter>
    inline void emitD4Leaf(int n, const uint8_t* curIn, const uint32_t* curBits, bool isSide, uint32_t alive) {
        uint8_t cur[kMaxN];
        const uint8_t* p;
        if constexpr (Filter) {
            p = curIn;
        } else {
            for (int i = 0; i < n; ++i) cur[i] = static_cast<uint8_t>(__builtin_ctz(curBits[i]));
            p = cur;
        }

        if (isSide) {
            const int c0 = p[0], hi = n - 1 - c0;
            if ((p[n - 1] == hi) || (p[hi] == 0) || (p[c0] == n - 1)) {
                emitD4Tied(n, p, Filter ? alive : 0xFFu);
                return;
            }
        }
        if constexpr (!Filter) {
            emitAll8(n, p);
        } else if (alive == 0xFFu) {
            emitAll8(n, p);
        } else {
            while (alive) {
                emitOneOrient(n, p, __builtin_ctz(alive));
                alive &= alive - 1;
            }
        }
    }

    template <bool Filter>
    void dfsD4(int r, int n, uint32_t mask, bool isSide, uint32_t cols, uint32_t d1, uint32_t d2,
               uint32_t alive, uint8_t* cur, uint32_t* curBits) {
        if (r == n - 5) {
            const uint32_t rem = mask & ~cols;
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
                uint32_t al4 = alive;
                if constexpr (Filter) {
                    uint8_t c4 = static_cast<uint8_t>(__builtin_ctz(b4));
                    al4 &= ok[n - 5][c4];
                    if (!al4) continue;
                    cur[n - 5] = c4;
                }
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
                if constexpr (!Filter) curBits[n - 5] = b4;
                do {
                    uint32_t b3 = safe3 & -safe3; safe3 &= safe3 - 1;
                    uint32_t al3 = al4;
                    if constexpr (Filter) {
                        uint8_t c3 = static_cast<uint8_t>(__builtin_ctz(b3));
                        al3 &= ok[n - 4][c3];
                        if (!al3) continue;
                        cur[n - 4] = c3;
                    }
                    uint32_t rem3 = rem4 ^ b3;
                    uint32_t safe0 = c2 & ~(b3 | (b3 << 1) | (b3 >> 1));
                    if (!safe0) continue;
                    uint32_t cand1 = c1 & ~(b3 | (b3 << 2) | (b3 >> 2));
                    if (!cand1) continue;
                    uint32_t cand2 = c0 & ~(b3 | (b3 << 3) | (b3 >> 3));
                    if (!cand2) continue;
                    if ((safe0 | cand1 | cand2) != rem3) continue;
                    if constexpr (!Filter) curBits[n - 4] = b3;
                    do {
                        uint32_t b0 = safe0 & -safe0; safe0 &= safe0 - 1;
                        uint32_t al2 = al3;
                        if constexpr (Filter) {
                            uint8_t col0 = static_cast<uint8_t>(__builtin_ctz(b0));
                            al2 &= ok[n - 3][col0];
                            if (!al2) continue;
                            cur[n - 3] = col0;
                        }
                        uint32_t s1 = cand1 & ~(b0 | (b0 << 1) | (b0 >> 1));
                        if (!s1) continue;
                        uint32_t s2base = cand2 & ~(b0 | (b0 << 2) | (b0 >> 2));
                        if (!s2base) continue;
                        if constexpr (!Filter) curBits[n - 3] = b0;
                        do {
                            uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                            uint32_t b2 = s2base & ~(b1 | (b1 << 1) | (b1 >> 1));
                            if (!b2) continue;
                            if constexpr (Filter) {
                                uint8_t col1 = static_cast<uint8_t>(__builtin_ctz(b1));
                                uint8_t col2 = static_cast<uint8_t>(__builtin_ctz(b2));
                                uint32_t al0 = al2 & ok[n - 2][col1] & ok[n - 1][col2];
                                if (!al0) continue;
                                cur[n - 2] = col1; cur[n - 1] = col2;
                                emitD4Leaf<true>(n, cur, nullptr, isSide, al0);
                            } else {
                                curBits[n - 2] = b1; curBits[n - 1] = b2;
                                emitD4Leaf<false>(n, nullptr, curBits, isSide, 0xFFu);
                            }
                        } while (s1);
                    } while (safe0);
                } while (safe3);
            } while (safe4);
            return;
        }

        uint32_t safe = (~(cols | d1 | d2)) & rmask[r];
        while (safe) {
            uint32_t bit = safe & -safe; safe &= safe - 1;
            uint32_t na = alive;
            if constexpr (Filter) {
                uint8_t c = static_cast<uint8_t>(__builtin_ctz(bit));
                na &= ok[r][c];
                if (!na) continue;
                cur[r] = c;
            } else {
                curBits[r] = bit;
            }
            dfsD4<Filter>(r + 1, n, mask, isSide, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, na, cur, curBits);
        }
    }

    template <bool Filter>
    __attribute__((noinline)) void solveD4(int n, const uint32_t* rowAllow) {
        if constexpr (Filter) {
            for (int r = 0; r < n; ++r) {
                for (int c = 0; c < n; ++c) {
                    uint8_t m = 0;
                    if (rowAllow[r] & (1u << c)) m |= 1u << 0;
                    if (rowAllow[c] & (1u << (n - 1 - r))) m |= 1u << 1;
                    if (rowAllow[n - 1 - r] & (1u << (n - 1 - c))) m |= 1u << 2;
                    if (rowAllow[n - 1 - c] & (1u << r)) m |= 1u << 3;
                    if (rowAllow[r] & (1u << (n - 1 - c))) m |= 1u << 4;
                    if (rowAllow[c] & (1u << r)) m |= 1u << 5;
                    if (rowAllow[n - 1 - r] & (1u << c)) m |= 1u << 6;
                    if (rowAllow[n - 1 - c] & (1u << (n - 1 - r))) m |= 1u << 7;
                    ok[r][c] = m;
                }
            }
        }

        const uint32_t mask = (1u << n) - 1u;
        const uint32_t sideMask = mask & ~(1u | (1u << (n - 1)));
        uint8_t cur[kMaxN] = {};
        uint32_t curBits[kMaxN] = {};

        if (!Filter || ok[0][0]) {
            cur[0] = 0; curBits[0] = 1u;
            for (int c1 = 2; c1 < n; ++c1) {
                uint32_t al = Filter ? (ok[0][0] & ok[1][c1]) : 0xFFu;
                if (Filter && !al) continue;
                for (int r = 2; r < n; ++r) rmask[r] = (r < c1) ? (mask & ~2u) : mask;
                uint32_t b1 = 1u << c1;
                cur[1] = static_cast<uint8_t>(c1); curBits[1] = b1;
                dfsD4<Filter>(2, n, mask, false, 1u | b1, (2u | b1) << 1, b1 >> 1, al, cur, curBits);
            }
        }

        for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
            uint32_t al = Filter ? ok[0][c0] : 0xFFu;
            if (Filter && !al) continue;
            for (int r = 1; r < n - 1; ++r) rmask[r] = (r < c0 || r > n - 1 - c0) ? sideMask : mask;
            rmask[n - 1] = ((1u << (n - 2 * c0)) - 1u) << c0;
            uint32_t b0 = 1u << c0;
            cur[0] = static_cast<uint8_t>(c0); curBits[0] = b0;
            dfsD4<Filter>(1, n, mask, true, b0, b0 << 1, b0 >> 1, al, cur, curBits);
        }
    }

    static inline uint32_t safeOf(int r, int n, uint32_t cols, uint32_t d1, uint32_t d2, const uint32_t* allow) {
        return allow[r] & ~(cols | (d1 >> (n - 1 - r)) | (d2 >> r));
    }

    void dfsMRV(int n, uint32_t mask, uint32_t remRows, uint32_t cols, uint32_t d1, uint32_t d2,
                const uint32_t* allow, uint8_t* cur) {
        while (true) {
            if (!remRows) { pushRaw(n, cur); return; }
            uint32_t rem2 = remRows & (remRows - 1);
            if (!rem2) {
                int r = __builtin_ctz(remRows);
                uint32_t safe = safeOf(r, n, cols, d1, d2, allow);
                if (safe) { cur[r] = static_cast<uint8_t>(__builtin_ctz(safe)); pushRaw(n, cur); }
                return;
            }
            uint32_t rem3 = rem2 & (rem2 - 1);
            if (!rem3) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2);
                uint32_t s1 = safeOf(r1, n, cols, d1, d2, allow); if (!s1) return;
                uint32_t s2 = safeOf(r2, n, cols, d1, d2, allow); if (!s2) return;
                if ((s1 | s2 | cols) != mask) return;
                const int d12 = r2 - r1;
                do {
                    uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                    uint32_t b2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12));
                    if (b2) {
                        cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                        cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                        pushRaw(n, cur);
                    }
                } while (s1);
                return;
            }
            uint32_t rem4 = rem3 & (rem3 - 1);
            if (!rem4) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2), r3 = __builtin_ctz(rem3);
                uint32_t s1 = safeOf(r1, n, cols, d1, d2, allow); if (!s1) return;
                uint32_t s2 = safeOf(r2, n, cols, d1, d2, allow); if (!s2) return;
                uint32_t s3 = safeOf(r3, n, cols, d1, d2, allow); if (!s3) return;
                if ((s1 | s2 | s3 | cols) != mask) return;
                const int d12 = r2 - r1, d13 = r3 - r1, d23 = r3 - r2;
                do {
                    uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                    uint32_t k2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12)); if (!k2) continue;
                    uint32_t k3 = s3 & ~(b1 | (b1 << d13) | (b1 >> d13)); if (!k3) continue;
                    do {
                        uint32_t b2 = k2 & -k2; k2 &= k2 - 1;
                        uint32_t b3 = k3 & ~(b2 | (b2 << d23) | (b2 >> d23));
                        if (b3) {
                            cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                            cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                            cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                            pushRaw(n, cur);
                        }
                    } while (k2);
                } while (s1);
                return;
            }
            if ((rem4 & (rem4 - 1)) == 0) {
                int r1 = __builtin_ctz(remRows), r2 = __builtin_ctz(rem2), r3 = __builtin_ctz(rem3), r4 = __builtin_ctz(rem4);
                uint32_t s1 = safeOf(r1, n, cols, d1, d2, allow); if (!s1) return;
                uint32_t s2 = safeOf(r2, n, cols, d1, d2, allow); if (!s2) return;
                uint32_t s3 = safeOf(r3, n, cols, d1, d2, allow); if (!s3) return;
                uint32_t s4 = safeOf(r4, n, cols, d1, d2, allow); if (!s4) return;
                const uint32_t remCols = mask & ~cols;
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
                        do {
                            uint32_t b3 = k3 & -k3; k3 &= k3 - 1;
                            uint32_t b4 = k4 & ~(b3 | (b3 << d34) | (b3 >> d34));
                            if (b4) {
                                cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
                                cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                                cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                                cur[r4] = static_cast<uint8_t>(__builtin_ctz(b4));
                                pushRaw(n, cur);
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
                uint32_t safe = safeOf(r, n, cols, d1, d2, allow);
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
                d1 |= (1u << (n - 1 - bestR + c));
                d2 |= (1u << (bestR + c));
                continue;
            }

            if ((seen1 | cols) != mask) return;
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
                d1 |= (1u << (n - 1 - ur + c));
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
                        dfsMRV(n, mask, remRows ^ (1u << r), ncols,
                               d1 | (1u << (n - 1 - r + c)), d2 | (1u << (r + c)), allow, cur);
                    }
                }
                return;
            }

            uint32_t nextRows = remRows ^ (1u << bestR);
            do {
                uint32_t bit = bestSafe & -bestSafe; bestSafe &= bestSafe - 1;
                int c = __builtin_ctz(bit);
                cur[bestR] = static_cast<uint8_t>(c);
                dfsMRV(n, mask, nextRows, cols | bit,
                       d1 | (1u << (n - 1 - bestR + c)), d2 | (1u << (bestR + c)), allow, cur);
            } while (bestSafe);
            return;
        }
    }

    __attribute__((noinline)) void runMRVSym(int n, uint32_t mask, const uint32_t* allow) {
        uint8_t cur[kMaxN];
        const int half = n / 2;
        const uint32_t leftMask = (1u << half) - 1u;

        int r0 = 0, bestP0 = 32;
        for (int r = 0; r < n; ++r) {
            int p = __builtin_popcount(allow[r]);
            if (p < bestP0) { bestP0 = p; r0 = r; }
        }

        uint32_t rem0 = mask ^ (1u << r0);
        uint32_t s0 = allow[r0] & leftMask;
        while (s0) {
            uint32_t bit = s0 & -s0; s0 &= s0 - 1;
            int c = __builtin_ctz(bit);
            cur[r0] = static_cast<uint8_t>(c);
            dfsMRV(n, mask, rem0, bit, 1u << (n - 1 - r0 + c), 1u << (r0 + c), allow, cur);
        }

        if ((n & 1) && (allow[r0] & (1u << half))) {
            uint32_t midBit = 1u << half;
            uint32_t d1_0 = 1u << (n - 1 - r0 + half);
            uint32_t d2_0 = 1u << (r0 + half);
            cur[r0] = static_cast<uint8_t>(half);

            int r1 = -1, bestP1 = 32;
            uint32_t bestS1 = 0;
            for (uint32_t m = rem0; m; m &= m - 1) {
                int r = __builtin_ctz(m);
                uint32_t safe = safeOf(r, n, midBit, d1_0, d2_0, allow);
                if (!safe) return;
                int p = __builtin_popcount(safe);
                if (p < bestP1) { bestP1 = p; r1 = r; bestS1 = safe; }
            }

            uint32_t rem1 = rem0 ^ (1u << r1);
            uint32_t s1 = bestS1 & leftMask;
            while (s1) {
                uint32_t bit = s1 & -s1; s1 &= s1 - 1;
                int c = __builtin_ctz(bit);
                cur[r1] = static_cast<uint8_t>(c);
                dfsMRV(n, mask, rem1, midBit | bit,
                       d1_0 | (1u << (n - 1 - r1 + c)), d2_0 | (1u << (r1 + c)), allow, cur);
            }
        }
    }
};

} // namespace

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
    if (n < 1 || n > kMaxN || grid.size() != static_cast<size_t>(n)) return {};

    const uint32_t mask = (1u << n) - 1u;
    uint32_t rowAllow[kMaxN] = {}, colAllow[kMaxN] = {}, colUnion = 0;
    int totalHoles = 0;

    for (int r = 0; r < n; ++r) {
        if (grid[r].size() != static_cast<size_t>(n)) return {};
        uint32_t allow = 0;
        for (int c = 0; c < n; ++c) {
            char ch = grid[r][c];
            if (ch == '.') { allow |= (1u << c); colAllow[c] |= (1u << r); }
            else if (ch == 'H') ++totalHoles;
            else return {};
        }
        if (!allow) return {};
        rowAllow[r] = allow;
        colUnion |= allow;
    }
    if (colUnion != mask || (n >= 2 && n <= 3)) return {};

    HolesSolver hs;
    bool transposed = false, mirror = false;

    if (n == 1) {
        uint8_t one = 0;
        hs.pushRaw(1, &one);
    } else if (n <= 6) {
        uint8_t cur[kMaxN];
        hs.dfsMRV(n, mask, mask, 0, 0, 0, rowAllow, cur);
    } else if (totalHoles == 0) {
        hs.solveD4<false>(n, rowAllow);
    } else {
        int minRow = n, minCol = n, tightRows = 0, tightCols = 0;
        bool hSym = true, vSym = true;
        for (int i = 0; i < n; ++i) {
            int pr = __builtin_popcount(rowAllow[i]);
            int pc = __builtin_popcount(colAllow[i]);
            if (pr < minRow) minRow = pr;
            if (pc < minCol) minCol = pc;
            if (pr <= 3) ++tightRows;
            if (pc <= 3) ++tightCols;
            if (hSym && rowAllow[i] != revBits(rowAllow[i], n)) hSym = false;
            if (vSym && colAllow[i] != revBits(colAllow[i], n)) vSym = false;
        }

        const bool anySym = hSym || vSym;
        const bool useMRV = (anySym ? (totalHoles * 10 >= n * n) : (totalHoles * 6 >= n * n)) ||
                            (minRow <= 2) || (minCol <= 2) || (tightRows >= 2) || (tightCols >= 2);
        if (useMRV) {
            bool preferCol = (minCol < minRow) || (minCol == minRow && tightCols > tightRows);
            if (anySym) {
                transposed = (hSym && vSym) ? preferCol : vSym;
                mirror = true;
                hs.runMRVSym(n, mask, transposed ? colAllow : rowAllow);
            } else {
                transposed = preferCol;
                uint8_t cur[kMaxN];
                hs.dfsMRV(n, mask, mask, 0, 0, 0, transposed ? colAllow : rowAllow, cur);
            }
        } else {
            hs.solveD4<true>(n, rowAllow);
        }
    }

    if (hs.solCount == 0) return {};

    const int nm1 = n - 1;
    std::vector<std::vector<int>> sols;
    sols.reserve(static_cast<size_t>(mirror ? hs.solCount * 2 : hs.solCount));
    int tmp[kMaxN];
    if (!transposed) {
        for (int i = 0; i < hs.solCount; ++i) {
            const uint8_t* src = hs.buf + i * n;
            sols.emplace_back(src, src + n);
            if (mirror) {
                for (int j = 0; j < n; ++j) tmp[j] = nm1 - src[j];
                sols.emplace_back(tmp, tmp + n);
            }
        }
    } else {
        for (int i = 0; i < hs.solCount; ++i) {
            const uint8_t* src = hs.buf + i * n;
            for (int j = 0; j < n; ++j) tmp[src[j]] = j;
            sols.emplace_back(tmp, tmp + n);
            if (mirror) {
                for (int j = 0; j < n; ++j) tmp[nm1 - src[j]] = j;
                sols.emplace_back(tmp, tmp + n);
            }
        }
    }
    if (snapshotsEnabled()) {
        for (size_t i = 0; i < sols.size(); ++i)
            snapshot(nq::queensOf(sols[i]), "solusi " + std::to_string(i + 1));
    }
    return sols;
}
