#include "nqueens.h"
#include <cstdint>
#include <string>
#include <vector>

#if defined(__GNUC__) || defined(__clang__)
#define NQ_INLINE __attribute__((always_inline)) inline
#else
#define NQ_INLINE inline
#endif

namespace {
const int kCounts[13] = {0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};

struct NormalSolver {
    int n, m, c0;
    uint32_t fullMask;
    uint32_t bitAt[12], rmask[12];
    int cur[12];
    std::vector<int>* outPtr;

    NQ_INLINE void emit8() {
        int* __restrict__ d0 = outPtr[0].data(); int* __restrict__ d1 = outPtr[1].data();
        int* __restrict__ d2 = outPtr[2].data(); int* __restrict__ d3 = outPtr[3].data();
        int* __restrict__ d4 = outPtr[4].data(); int* __restrict__ d5 = outPtr[5].data();
        int* __restrict__ d6 = outPtr[6].data(); int* __restrict__ d7 = outPtr[7].data();
        outPtr += 8;
        const int* __restrict__ p = cur;
        const int last = m;
        auto fill = [&](int cnt, int mx) {
            #pragma clang loop unroll(full)
            for (int r = 0; r < cnt; ++r) {
                const int c = p[r], mr = mx - r, mc = mx - c;
                d0[r] = c; d1[r] = mc; d2[mr] = c; d3[mr] = mc;
                d4[c] = r; d5[c] = mr; d6[mc] = r; d7[mc] = mr;
            }
        };
        if (last == 11) fill(12, 11);
        else if (last == 10) fill(11, 10);
        else for (int r = 0; r <= last; ++r) {
            const int c = p[r], mr = last - r, mc = last - c;
            d0[r] = c; d1[r] = mc; d2[mr] = c; d3[mr] = mc;
            d4[c] = r; d5[c] = mr; d6[mc] = r; d7[mc] = mr;
        }
    }

    inline void emitSide() {
        const int col0 = c0, last = m, hi = last - col0;
        if (cur[last] != hi && cur[hi] != 0 && cur[col0] != last) { emit8(); return; }
        if (cur[last] == hi) {
            for (int i = 1; i <= last; ++i) {
                const int v = last - cur[last - i];
                if (v != cur[i]) { if (v < cur[i]) return; break; }
            }
        }
        int orb[8][12];
        for (int r = 0; r <= last; ++r) {
            const int c = cur[r], mr = last - r, mc = last - c;
            orb[0][r] = c; orb[1][r] = mc; orb[2][mr] = c; orb[3][mr] = mc;
            orb[4][c] = r; orb[5][c] = mr; orb[6][mc] = r; orb[7][mc] = mr;
        }
        if (cur[hi] == 0) for (int i = 1; i <= last; ++i) if (orb[5][i] != orb[0][i]) { if (orb[5][i] < orb[0][i]) return; break; }
        if (cur[col0] == last) for (int i = 1; i <= last; ++i) if (orb[6][i] != orb[0][i]) { if (orb[6][i] < orb[0][i]) return; break; }
        for (int k = 0; k < 8; ++k) {
            bool dup = false;
            for (int j = 0; j < k && !dup; ++j) {
                if (orb[k][0] != orb[j][0] || orb[k][1] != orb[j][1]) continue;
                dup = true;
                for (int i = 2; i <= last; ++i) if (orb[k][i] != orb[j][i]) { dup = false; break; }
            }
            if (!dup) {
                int* __restrict__ dst = (outPtr++)->data();
                for (int i = 0; i <= last; ++i) dst[i] = orb[k][i];
            }
        }
    }

    NQ_INLINE void solveLast6(bool isSide, int r0, uint32_t fm, uint32_t cols, uint32_t d1, uint32_t d2) {
        const uint32_t* rm = rmask + r0;
        int* cptr = cur + r0;
        const uint32_t rem = fm ^ cols;
        uint32_t safe5 = rem & ~(d1 | d2) & rm[0]; if (!safe5) return;
        const uint32_t a0 = rem & ~((d1 << 5) | (d2 >> 5)) & rm[5]; if (!a0) return;
        const uint32_t a4 = rem & ~((d1 << 1) | (d2 >> 1)) & rm[1]; if (!a4) return;
        const uint32_t a3 = rem & ~((d1 << 2) | (d2 >> 2)) & rm[2]; if (!a3) return;
        const uint32_t a2 = rem & ~((d1 << 3) | (d2 >> 3)) & rm[3]; if (!a2) return;
        const uint32_t a1 = rem & ~((d1 << 4) | (d2 >> 4)) & rm[4]; if (!a1) return;
        const uint32_t below5 = a4 | a3 | a2 | a1 | a0;
        if ((safe5 | below5) != rem) return;
        if (const uint32_t must5 = rem & ~below5) { if (must5 & (must5 - 1)) return; safe5 = must5; }
        do {
            const uint32_t b5 = safe5 & -safe5; safe5 &= safe5 - 1;
            uint32_t safe4 = a4 & ~(b5 | (b5 << 1) | (b5 >> 1)); if (!safe4) continue;
            const uint32_t b0m = a0 & ~(b5 | (b5 << 5) | (b5 >> 5)); if (!b0m) continue;
            const uint32_t b3m = a3 & ~(b5 | (b5 << 2) | (b5 >> 2)); if (!b3m) continue;
            const uint32_t b2m = a2 & ~(b5 | (b5 << 3) | (b5 >> 3)); if (!b2m) continue;
            const uint32_t b1m = a1 & ~(b5 | (b5 << 4) | (b5 >> 4)); if (!b1m) continue;
            const uint32_t rem5 = rem ^ b5, below4 = b3m | b2m | b1m | b0m;
            if ((safe4 | below4) != rem5) continue;
            if (const uint32_t must4 = rem5 & ~below4) { if (must4 & (must4 - 1)) continue; safe4 = must4; }
            do {
                const uint32_t b4 = safe4 & -safe4; safe4 &= safe4 - 1;
                uint32_t safe3 = b3m & ~(b4 | (b4 << 1) | (b4 >> 1)); if (!safe3) continue;
                const uint32_t c0m = b0m & ~(b4 | (b4 << 4) | (b4 >> 4)); if (!c0m) continue;
                const uint32_t c2 = b2m & ~(b4 | (b4 << 2) | (b4 >> 2)); if (!c2) continue;
                const uint32_t c1 = b1m & ~(b4 | (b4 << 3) | (b4 >> 3)); if (!c1) continue;
                const uint32_t rem4 = rem5 ^ b4, below3 = c2 | c1 | c0m;
                if ((safe3 | below3) != rem4) continue;
                if (const uint32_t must3 = rem4 & ~below3) { if (must3 & (must3 - 1)) continue; safe3 = must3; }
                do {
                    const uint32_t b3 = safe3 & -safe3; safe3 &= safe3 - 1;
                    uint32_t safe2 = c2 & ~(b3 | (b3 << 1) | (b3 >> 1)); if (!safe2) continue;
                    const uint32_t d0m = c0m & ~(b3 | (b3 << 3) | (b3 >> 3)); if (!d0m) continue;
                    const uint32_t d1m = c1 & ~(b3 | (b3 << 2) | (b3 >> 2)); if (!d1m) continue;
                    const uint32_t rem3 = rem4 ^ b3, below2 = d1m | d0m;
                    if ((safe2 | below2) != rem3) continue;
                    if (const uint32_t must2 = rem3 & ~below2) { if (must2 & (must2 - 1)) continue; safe2 = must2; }
                    do {
                        const uint32_t b2 = safe2 & -safe2; safe2 &= safe2 - 1;
                        const uint32_t rem2 = rem3 ^ b2;
                        if (rem2 & (rem2 << 1)) continue;
                        const uint32_t s1 = d1m & ~(b2 | (b2 << 1) | (b2 >> 1)); if (!s1) continue;
                        const uint32_t s0 = d0m & ~(b2 | (b2 << 2) | (b2 >> 2));
                        if (!s0 || (s1 | s0) != rem2) continue;
                        if (r0 == 6) { cur[2] = __builtin_ctz(bitAt[2]); cur[3] = __builtin_ctz(bitAt[3]); cur[4] = __builtin_ctz(bitAt[4]); cur[5] = __builtin_ctz(bitAt[5]); }
                        else if (r0 == 5) { cur[2] = __builtin_ctz(bitAt[2]); cur[3] = __builtin_ctz(bitAt[3]); cur[4] = __builtin_ctz(bitAt[4]); }
                        else { for (int r = 2; r < r0; ++r) cur[r] = __builtin_ctz(bitAt[r]); }
                        const uint32_t b1 = (s0 != rem2) ? (rem2 ^ s0) : (s1 & -s1);
                        const int q1 = __builtin_ctz(b1), q0 = __builtin_ctz(rem2 ^ b1);
                        cptr[0] = __builtin_ctz(b5); cptr[1] = __builtin_ctz(b4); cptr[2] = __builtin_ctz(b3); cptr[3] = __builtin_ctz(b2); cptr[4] = q1; cptr[5] = q0;
                        if (isSide) emitSide(); else emit8();
                        if (__builtin_expect((s1 & s0) == rem2, 0)) { cptr[4] = q0; cptr[5] = q1; if (isSide) emitSide(); else emit8(); }
                    } while (safe2);
                } while (safe3);
            } while (safe4);
        } while (safe5);
    }

    void dfs(bool isSide, int r, uint32_t cols, uint32_t d1, uint32_t d2) {
        if (n >= 8 && r == n - 6) { solveLast6(isSide, r, fullMask, cols, d1, d2); return; }
        uint32_t safe = (~(cols | d1 | d2)) & rmask[r];
        if (r == m - 1) {
            while (safe) {
                const uint32_t bit = safe & -safe; safe &= safe - 1;
                if (const uint32_t last = (~((cols | bit) | ((d1 | bit) << 1) | ((d2 | bit) >> 1))) & rmask[m]) {
                    cur[m - 1] = __builtin_ctz(bit); cur[m] = __builtin_ctz(last);
                    if (isSide) emitSide(); else emit8();
                }
            }
            return;
        }
        while (safe) {
            const uint32_t bit = safe & -safe; safe &= safe - 1;
            bitAt[r] = bit; cur[r] = __builtin_ctz(bit);
            dfs(isSide, r + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
    }

    void search(bool isSide, uint32_t c2, uint32_t d1_2, uint32_t d2_2) {
        if (n == 12) {
            const uint32_t rm2 = rmask[2], rm3 = rmask[3], rm4 = rmask[4], rm5 = rmask[5];
            for (uint32_t s2 = (~(c2 | d1_2 | d2_2)) & rm2; s2; s2 &= s2 - 1) {
                const uint32_t b2 = s2 & -s2; bitAt[2] = b2;
                const uint32_t c3 = c2 | b2, l3 = (d1_2 | b2) << 1, r3 = (d2_2 | b2) >> 1;
                for (uint32_t s3 = (~(c3 | l3 | r3)) & rm3; s3; s3 &= s3 - 1) {
                    const uint32_t b3 = s3 & -s3; bitAt[3] = b3;
                    const uint32_t c4 = c3 | b3, l4 = (l3 | b3) << 1, r4 = (r3 | b3) >> 1;
                    for (uint32_t s4 = (~(c4 | l4 | r4)) & rm4; s4; s4 &= s4 - 1) {
                        const uint32_t b4 = s4 & -s4; bitAt[4] = b4;
                        const uint32_t c5 = c4 | b4, l5 = (l4 | b4) << 1, r5 = (r4 | b4) >> 1;
                        for (uint32_t s5 = (~(c5 | l5 | r5)) & rm5; s5; s5 &= s5 - 1) {
                            const uint32_t b5 = s5 & -s5; bitAt[5] = b5;
                            solveLast6(isSide, 6, 4095u, c5 | b5, (l5 | b5) << 1, (r5 | b5) >> 1);
                        }
                    }
                }
            }
        } else if (n == 11) {
            const uint32_t rm2 = rmask[2], rm3 = rmask[3], rm4 = rmask[4];
            for (uint32_t s2 = (~(c2 | d1_2 | d2_2)) & rm2; s2; s2 &= s2 - 1) {
                const uint32_t b2 = s2 & -s2; bitAt[2] = b2;
                const uint32_t c3 = c2 | b2, l3 = (d1_2 | b2) << 1, r3 = (d2_2 | b2) >> 1;
                for (uint32_t s3 = (~(c3 | l3 | r3)) & rm3; s3; s3 &= s3 - 1) {
                    const uint32_t b3 = s3 & -s3; bitAt[3] = b3;
                    const uint32_t c4 = c3 | b3, l4 = (l3 | b3) << 1, r4 = (r3 | b3) >> 1;
                    for (uint32_t s4 = (~(c4 | l4 | r4)) & rm4; s4; s4 &= s4 - 1) {
                        const uint32_t b4 = s4 & -s4; bitAt[4] = b4;
                        solveLast6(isSide, 5, 2047u, c4 | b4, (l4 | b4) << 1, (r4 | b4) >> 1);
                    }
                }
            }
        } else dfs(isSide, 2, c2, d1_2, d2_2);
    }

    inline void blockQ(int qr, int qc) {
        for (int r = 1; r <= m; ++r) {
            if (r == qr) rmask[r] &= (1u << qc);
            else {
                const int d = (r > qr) ? (r - qr) : (qr - r);
                rmask[r] &= ~(1u << qc);
                if (qc + d < n) rmask[r] &= ~(1u << (qc + d));
                if (qc - d >= 0) rmask[r] &= ~(1u << (qc - d));
            }
        }
    }

    void run(int boardN, std::vector<std::vector<int>>& out) {
        n = boardN; m = boardN - 1; fullMask = (1u << n) - 1u;
        const uint32_t sm = fullMask & ~(1u | (1u << m));
        outPtr = out.data();
        cur[0] = 0;
        for (int c1 = 2; c1 < n; ++c1) {
            for (int r = 2; r < n; ++r) rmask[r] = (r < c1) ? (fullMask & ~2u) : fullMask;
            if (c1 == m) blockQ(m, 1);
            cur[1] = c1;
            const uint32_t b1 = 1u << c1;
            search(false, 1u | b1, (2u | b1) << 1, b1 >> 1);
        }
        for (int col0 = 1; col0 <= (n - 2) / 2; ++col0) {
            c0 = col0;
            for (int r = 1; r < m; ++r) rmask[r] = (r < col0 || r > m - col0) ? sm : fullMask;
            rmask[m] = ((1u << (n - 2 * col0)) - 1u) << col0;
            if ((n & 1) == 0 && col0 == n / 2 - 1) { blockQ(col0, m); blockQ(col0 + 1, 0); blockQ(m, col0 + 1); }
            cur[0] = col0;
            const uint32_t b0 = 1u << col0;
            uint32_t safe1 = (~(b0 | (b0 << 1) | (b0 >> 1))) & rmask[1];
            while (safe1) {
                const uint32_t b1 = safe1 & -safe1; safe1 &= safe1 - 1;
                const int c1 = __builtin_ctz(b1); cur[1] = c1;
                if (col0 == 1 && c1 == m) blockQ(m, m - 1);
                search(true, b0 | b1, ((b0 << 1) | b1) << 1, ((b0 >> 1) | b1) >> 1);
            }
        }
    }
};
}

std::vector<std::vector<int>> solveNQueens(int n) {
    if (n == 1) return {{0}};
    if (n < 4 || n > 12) return {};
    std::vector<std::vector<int>> sols(kCounts[n], std::vector<int>(n));
    NormalSolver{}.run(n, sols);
    if (__builtin_expect(snapshotsEnabled(), 0)) {
        for (size_t i = 0; i < sols.size(); ++i) snapshot(nq::queensOf(sols[i]), "solusi " + std::to_string(i + 1));
    }
    return sols;
}
