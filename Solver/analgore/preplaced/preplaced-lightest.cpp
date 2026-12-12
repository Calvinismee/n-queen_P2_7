#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kMaxN = 32;

inline void emitDirect(int n, const uint8_t* cur, std::vector<std::vector<int>>& sols) {
    int tmp[kMaxN];
    for (int i = 0; i < n; ++i) tmp[i] = cur[i];
    sols.emplace_back(tmp, tmp + n);
}

inline void emitTransposedDirect(int n, const uint8_t* cur, std::vector<std::vector<int>>& sols) {
    int tmp[kMaxN];
    for (int i = 0; i < n; ++i) tmp[cur[i]] = i;
    sols.emplace_back(tmp, tmp + n);
}

inline void emitAll8(int n, const uint8_t* cur, std::vector<std::vector<int>>& sols) {
    int orb[8][16];
    const int nm1 = n - 1;
    for (int i = 0; i < n; ++i) {
        const int c = cur[i];
        const int nc = nm1 - c;
        const int ni = nm1 - i;
        orb[0][i] = c;
        orb[1][c] = ni;
        orb[2][ni] = nc;
        orb[3][nc] = i;
        orb[4][i] = nc;
        orb[5][c] = i;
        orb[6][ni] = c;
        orb[7][nc] = ni;
    }
    for (int k = 0; k < 8; ++k) sols.emplace_back(orb[k], orb[k] + n);
}

template <bool IsSide>
inline void emitD4Leaf(int n, const uint8_t* cur, std::vector<std::vector<int>>& sols) {
    if constexpr (!IsSide) {
        emitAll8(n, cur, sols);
        return;
    }

    const int c0 = cur[0];
    const int hi = n - 1 - c0;
    const bool tied = (cur[n - 1] == hi) || (cur[hi] == 0) || (cur[c0] == n - 1);
    if (!tied) {
        emitAll8(n, cur, sols);
        return;
    }

    int orb[8][16];
    const int nm1 = n - 1;
    for (int i = 0; i < n; ++i) {
        const int c = cur[i];
        const int nc = nm1 - c;
        const int ni = nm1 - i;
        orb[0][i] = c;
        orb[1][c] = ni;
        orb[2][ni] = nc;
        orb[3][nc] = i;
        orb[4][i] = nc;
        orb[5][c] = i;
        orb[6][ni] = c;
        orb[7][nc] = ni;
    }

    for (int k = 1; k < 8; ++k) {
        if (orb[k][0] != c0) continue;
        for (int i = 1; i < n; ++i) {
            if (orb[k][i] != orb[0][i]) {
                if (orb[k][i] < orb[0][i]) return;
                break;
            }
        }
    }

    int kept[8];
    int nKept = 0;
    for (int k = 0; k < 8; ++k) {
        bool dup = false;
        for (int j = 0; j < nKept; ++j) {
            const int* prev = orb[kept[j]];
            bool eq = true;
            for (int i = 0; i < n; ++i) {
                if (orb[k][i] != prev[i]) { eq = false; break; }
            }
            if (eq) { dup = true; break; }
        }
        if (!dup) {
            kept[nKept++] = k;
            sols.emplace_back(orb[k], orb[k] + n);
        }
    }
}

template <bool IsSide>
void dfsD4(int r, int n, uint32_t mask, uint32_t cols, uint32_t d1, uint32_t d2,
           const uint32_t* rmask, uint8_t* cur, std::vector<std::vector<int>>& sols) {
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
            uint32_t b4 = safe4 & -safe4;
            safe4 &= safe4 - 1;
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
            cur[n - 5] = static_cast<uint8_t>(__builtin_ctz(b4));
            do {
                uint32_t b3 = safe3 & -safe3;
                safe3 &= safe3 - 1;
                uint32_t rem3 = rem4 ^ b3;
                uint32_t safe0 = c2 & ~(b3 | (b3 << 1) | (b3 >> 1));
                if (!safe0) continue;
                uint32_t cand1 = c1 & ~(b3 | (b3 << 2) | (b3 >> 2));
                if (!cand1) continue;
                uint32_t cand2 = c0 & ~(b3 | (b3 << 3) | (b3 >> 3));
                if (!cand2) continue;
                if ((safe0 | cand1 | cand2) != rem3) continue;
                cur[n - 4] = static_cast<uint8_t>(__builtin_ctz(b3));
                do {
                    uint32_t b0 = safe0 & -safe0;
                    safe0 &= safe0 - 1;
                    uint32_t s1 = cand1 & ~(b0 | (b0 << 1) | (b0 >> 1));
                    if (!s1) continue;
                    uint32_t s2base = cand2 & ~(b0 | (b0 << 2) | (b0 >> 2));
                    if (!s2base) continue;
                    cur[n - 3] = static_cast<uint8_t>(__builtin_ctz(b0));
                    do {
                        uint32_t b1 = s1 & -s1;
                        s1 &= s1 - 1;
                        uint32_t b2 = s2base & ~(b1 | (b1 << 1) | (b1 >> 1));
                        if (!b2) continue;
                        cur[n - 2] = static_cast<uint8_t>(__builtin_ctz(b1));
                        cur[n - 1] = static_cast<uint8_t>(__builtin_ctz(b2));
                        emitD4Leaf<IsSide>(n, cur, sols);
                    } while (s1);
                } while (safe0);
            } while (safe3);
        } while (safe4);
        return;
    }

    uint32_t safe = (~(cols | d1 | d2)) & rmask[r];
    while (safe) {
        uint32_t bit = safe & -safe;
        safe &= safe - 1;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsD4<IsSide>(r + 1, n, mask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, rmask, cur, sols);
    }
}

void solveD4(int n, const uint32_t* baseAllow, std::vector<std::vector<int>>& sols) {
    const uint32_t mask = (1u << n) - 1u;
    const uint32_t sideMask = mask & ~(1u | (1u << (n - 1)));
    uint32_t rmask[16];
    uint8_t cur[16] = {};

    if (baseAllow[0] & 1u) {
        cur[0] = 0;
        for (int c1 = 2; c1 < n; ++c1) {
            uint32_t b1 = 1u << c1;
            if (!(baseAllow[1] & b1)) continue;
            for (int r = 2; r < n; ++r)
                rmask[r] = baseAllow[r] & ((r < c1) ? (mask & ~2u) : mask);
            cur[1] = static_cast<uint8_t>(c1);
            dfsD4<false>(2, n, mask, 1u | b1, (2u | b1) << 1, b1 >> 1, rmask, cur, sols);
        }
    }

    for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
        uint32_t b0 = 1u << c0;
        if (!(baseAllow[0] & b0)) continue;
        for (int r = 1; r < n - 1; ++r)
            rmask[r] = baseAllow[r] & ((r < c0 || r > n - 1 - c0) ? sideMask : mask);
        rmask[n - 1] = baseAllow[n - 1] & (((1u << (n - 2 * c0)) - 1u) << c0);
        cur[0] = static_cast<uint8_t>(c0);
        dfsD4<true>(1, n, mask, b0, b0 << 1, b0 >> 1, rmask, cur, sols);
    }
}

// Symmetry emit modes for P >= 1 (N <= 16)
enum SymMode : uint8_t {
    kSymNone = 0,
    kSymTransposed = 1,
    kSymVFlippedRows = 2, // internal rows flipped: orig[nm1 - i] = cur[i]
    kSymD1 = 3,           // (r, c) -> (c, r)
    kSymD2 = 4,           // (r, c) -> (n-1-c, n-1-r)
    kSymHFlip = 5,        // (r, c) -> (n-1-r, c)
    kSymVFlip = 6,        // (r, c) -> (r, n-1-c)
    kSymR180 = 7          // (r, c) -> (n-1-r, n-1-c)
};

struct EmitCtx {
    int n;
    int symRow; // canonical row for SymMode
    SymMode mode;
    std::vector<std::vector<int>>& sols;

    inline void emit(const uint8_t* cur) const {
        if (mode == kSymNone) {
            emitDirect(n, cur, sols);
            return;
        }
        if (mode == kSymTransposed) {
            emitTransposedDirect(n, cur, sols);
            return;
        }
        if (mode == kSymVFlippedRows) {
            int tmp[16];
            const int nm1 = n - 1;
            for (int i = 0; i < n; ++i) tmp[nm1 - i] = cur[i];
            sols.emplace_back(tmp, tmp + n);
            return;
        }
        int a[16], b[16];
        for (int i = 0; i < n; ++i) a[i] = cur[i];
        const int nm1 = n - 1;
        if (mode == kSymD1) {
            for (int i = 0; i < n; ++i) b[a[i]] = i;
            if (b[symRow] == a[symRow]) {
                for (int i = 0; i < n; ++i) {
                    if (b[i] != a[i]) {
                        if (b[i] < a[i]) return;
                        sols.emplace_back(a, a + n);
                        sols.emplace_back(b, b + n);
                        return;
                    }
                }
                sols.emplace_back(a, a + n);
                return;
            }
            sols.emplace_back(a, a + n);
            sols.emplace_back(b, b + n);
            return;
        }
        if (mode == kSymD2) {
            for (int i = 0; i < n; ++i) b[nm1 - a[i]] = nm1 - i;
            if (b[symRow] == a[symRow]) {
                for (int i = 0; i < n; ++i) {
                    if (b[i] != a[i]) {
                        if (b[i] < a[i]) return;
                        sols.emplace_back(a, a + n);
                        sols.emplace_back(b, b + n);
                        return;
                    }
                }
                sols.emplace_back(a, a + n);
                return;
            }
            sols.emplace_back(a, a + n);
            sols.emplace_back(b, b + n);
            return;
        }
        if (mode == kSymHFlip) {
            for (int i = 0; i < n; ++i) b[nm1 - i] = a[i];
            sols.emplace_back(a, a + n);
            sols.emplace_back(b, b + n);
            return;
        }
        if (mode == kSymVFlip) {
            for (int i = 0; i < n; ++i) b[i] = nm1 - a[i];
            if (b[symRow] == a[symRow]) {
                for (int i = 0; i < n; ++i) {
                    if (b[i] != a[i]) {
                        if (b[i] < a[i]) return;
                        sols.emplace_back(a, a + n);
                        sols.emplace_back(b, b + n);
                        return;
                    }
                }
                sols.emplace_back(a, a + n);
                return;
            }
            sols.emplace_back(a, a + n);
            sols.emplace_back(b, b + n);
            return;
        }
        // kSymR180
        for (int i = 0; i < n; ++i) b[nm1 - i] = nm1 - a[i];
        if (b[symRow] == a[symRow]) {
            for (int i = 0; i < n; ++i) {
                if (b[i] != a[i]) {
                    if (b[i] < a[i]) return;
                    sols.emplace_back(a, a + n);
                    sols.emplace_back(b, b + n);
                    return;
                }
            }
            sols.emplace_back(a, a + n);
            return;
        }
        sols.emplace_back(a, a + n);
        sols.emplace_back(b, b + n);
    }
};

// Leaf unrollers for 1..5 remaining rows (N <= 31)
template <typename DiagT>
inline void leaf1(int n, int r, uint32_t cols, DiagT d1, DiagT d2, const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    uint32_t safe = allow[r] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r)) | static_cast<uint32_t>(d2 >> r));
    if (safe) {
        cur[r] = static_cast<uint8_t>(__builtin_ctz(safe));
        ctx.emit(cur);
    }
}

template <typename DiagT>
inline void leaf2(int n, int r1, int r2, uint32_t remCols, uint32_t cols, DiagT d1, DiagT d2,
                  const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    uint32_t s1 = allow[r1] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r1)) | static_cast<uint32_t>(d2 >> r1));
    if (!s1) return;
    uint32_t s2 = allow[r2] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r2)) | static_cast<uint32_t>(d2 >> r2));
    if (!s2) return;
    if ((s1 | s2) != remCols) return;
    const int d12 = r2 - r1;
    do {
        uint32_t b1 = s1 & -s1;
        s1 &= s1 - 1;
        uint32_t b2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12));
        if (b2) {
            cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
            cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
            ctx.emit(cur);
        }
    } while (s1);
}

template <typename DiagT>
inline void leaf3(int n, int r1, int r2, int r3, uint32_t remCols, uint32_t cols, DiagT d1, DiagT d2,
                  const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    uint32_t s1 = allow[r1] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r1)) | static_cast<uint32_t>(d2 >> r1));
    if (!s1) return;
    uint32_t s2 = allow[r2] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r2)) | static_cast<uint32_t>(d2 >> r2));
    if (!s2) return;
    uint32_t s3 = allow[r3] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r3)) | static_cast<uint32_t>(d2 >> r3));
    if (!s3) return;
    if ((s1 | s2 | s3) != remCols) return;
    const int d12 = r2 - r1, d13 = r3 - r1, d23 = r3 - r2;
    do {
        uint32_t b1 = s1 & -s1;
        s1 &= s1 - 1;
        uint32_t k2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12));
        if (!k2) continue;
        uint32_t k3 = s3 & ~(b1 | (b1 << d13) | (b1 >> d13));
        if (!k3) continue;
        if ((k2 | k3) != (remCols ^ b1)) continue;
        cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
        do {
            uint32_t b2 = k2 & -k2;
            k2 &= k2 - 1;
            uint32_t b3 = k3 & ~(b2 | (b2 << d23) | (b2 >> d23));
            if (b3) {
                cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                ctx.emit(cur);
            }
        } while (k2);
    } while (s1);
}

template <typename DiagT>
inline void leaf4(int n, int r1, int r2, int r3, int r4, uint32_t remCols, uint32_t cols, DiagT d1, DiagT d2,
                  const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    uint32_t s1 = allow[r1] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r1)) | static_cast<uint32_t>(d2 >> r1));
    if (!s1) return;
    uint32_t s2 = allow[r2] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r2)) | static_cast<uint32_t>(d2 >> r2));
    if (!s2) return;
    uint32_t s3 = allow[r3] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r3)) | static_cast<uint32_t>(d2 >> r3));
    if (!s3) return;
    uint32_t s4 = allow[r4] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r4)) | static_cast<uint32_t>(d2 >> r4));
    if (!s4) return;
    if ((s1 | s2 | s3 | s4) != remCols) return;
    const int d12 = r2 - r1, d13 = r3 - r1, d14 = r4 - r1;
    const int d23 = r3 - r2, d24 = r4 - r2, d34 = r4 - r3;
    do {
        uint32_t b1 = s1 & -s1;
        s1 &= s1 - 1;
        uint32_t m2 = s2 & ~(b1 | (b1 << d12) | (b1 >> d12));
        if (!m2) continue;
        uint32_t m3 = s3 & ~(b1 | (b1 << d13) | (b1 >> d13));
        if (!m3) continue;
        uint32_t m4 = s4 & ~(b1 | (b1 << d14) | (b1 >> d14));
        if (!m4) continue;
        uint32_t rC1 = remCols ^ b1;
        if ((m2 | m3 | m4) != rC1) continue;
        cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
        do {
            uint32_t b2 = m2 & -m2;
            m2 &= m2 - 1;
            uint32_t k3 = m3 & ~(b2 | (b2 << d23) | (b2 >> d23));
            if (!k3) continue;
            uint32_t k4 = m4 & ~(b2 | (b2 << d24) | (b2 >> d24));
            if (!k4) continue;
            if ((k3 | k4) != (rC1 ^ b2)) continue;
            cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
            do {
                uint32_t b3 = k3 & -k3;
                k3 &= k3 - 1;
                uint32_t b4 = k4 & ~(b3 | (b3 << d34) | (b3 >> d34));
                if (b4) {
                    cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                    cur[r4] = static_cast<uint8_t>(__builtin_ctz(b4));
                    ctx.emit(cur);
                }
            } while (k3);
        } while (m2);
    } while (s1);
}

template <typename DiagT>
inline void leaf5(int n, int r0, int r1, int r2, int r3, int r4, uint32_t remCols, uint32_t cols, DiagT d1, DiagT d2,
                  const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    uint32_t s0 = allow[r0] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r0)) | static_cast<uint32_t>(d2 >> r0));
    if (!s0) return;
    uint32_t s1 = allow[r1] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r1)) | static_cast<uint32_t>(d2 >> r1));
    if (!s1) return;
    uint32_t s2 = allow[r2] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r2)) | static_cast<uint32_t>(d2 >> r2));
    if (!s2) return;
    uint32_t s3 = allow[r3] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r3)) | static_cast<uint32_t>(d2 >> r3));
    if (!s3) return;
    uint32_t s4 = allow[r4] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r4)) | static_cast<uint32_t>(d2 >> r4));
    if (!s4) return;
    if ((s0 | s1 | s2 | s3 | s4) != remCols) return;
    const int d01 = r1 - r0, d02 = r2 - r0, d03 = r3 - r0, d04 = r4 - r0;
    const int d12 = r2 - r1, d13 = r3 - r1, d14 = r4 - r1;
    const int d23 = r3 - r2, d24 = r4 - r2, d34 = r4 - r3;
    do {
        uint32_t b0 = s0 & -s0;
        s0 &= s0 - 1;
        uint32_t m1 = s1 & ~(b0 | (b0 << d01) | (b0 >> d01));
        if (!m1) continue;
        uint32_t m2 = s2 & ~(b0 | (b0 << d02) | (b0 >> d02));
        if (!m2) continue;
        uint32_t m3 = s3 & ~(b0 | (b0 << d03) | (b0 >> d03));
        if (!m3) continue;
        uint32_t m4 = s4 & ~(b0 | (b0 << d04) | (b0 >> d04));
        if (!m4) continue;
        uint32_t rC1 = remCols ^ b0;
        if ((m1 | m2 | m3 | m4) != rC1) continue;
        cur[r0] = static_cast<uint8_t>(__builtin_ctz(b0));
        do {
            uint32_t b1 = m1 & -m1;
            m1 &= m1 - 1;
            uint32_t k2 = m2 & ~(b1 | (b1 << d12) | (b1 >> d12));
            if (!k2) continue;
            uint32_t k3 = m3 & ~(b1 | (b1 << d13) | (b1 >> d13));
            if (!k3) continue;
            uint32_t k4 = m4 & ~(b1 | (b1 << d14) | (b1 >> d14));
            if (!k4) continue;
            uint32_t rC2 = rC1 ^ b1;
            if ((k2 | k3 | k4) != rC2) continue;
            cur[r1] = static_cast<uint8_t>(__builtin_ctz(b1));
            do {
                uint32_t b2 = k2 & -k2;
                k2 &= k2 - 1;
                uint32_t p3 = k3 & ~(b2 | (b2 << d23) | (b2 >> d23));
                if (!p3) continue;
                uint32_t p4 = k4 & ~(b2 | (b2 << d24) | (b2 >> d24));
                if (!p4) continue;
                if ((p3 | p4) != (rC2 ^ b2)) continue;
                cur[r2] = static_cast<uint8_t>(__builtin_ctz(b2));
                do {
                    uint32_t b3 = p3 & -p3;
                    p3 &= p3 - 1;
                    uint32_t b4 = p4 & ~(b3 | (b3 << d34) | (b3 >> d34));
                    if (b4) {
                        cur[r3] = static_cast<uint8_t>(__builtin_ctz(b3));
                        cur[r4] = static_cast<uint8_t>(__builtin_ctz(b4));
                        ctx.emit(cur);
                    }
                } while (p3);
            } while (k2);
        } while (m1);
    } while (s0);
}

template <typename DiagT>
inline bool dispatchSmallRows(int n, uint32_t freeMask, uint32_t remRows, uint32_t cols, DiagT d1, DiagT d2,
                              const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    if (!remRows) {
        ctx.emit(cur);
        return true;
    }
    int cnt = __builtin_popcount(remRows);
    if (cnt > 5) return false;
    uint32_t remCols = freeMask & ~cols;
    int r0 = __builtin_ctz(remRows);
    if (cnt == 1) { leaf1<DiagT>(n, r0, cols, d1, d2, allow, cur, ctx); return true; }
    uint32_t m1 = remRows & (remRows - 1);
    int r1 = __builtin_ctz(m1);
    if (cnt == 2) { leaf2<DiagT>(n, r0, r1, remCols, cols, d1, d2, allow, cur, ctx); return true; }
    uint32_t m2 = m1 & (m1 - 1);
    int r2 = __builtin_ctz(m2);
    if (cnt == 3) { leaf3<DiagT>(n, r0, r1, r2, remCols, cols, d1, d2, allow, cur, ctx); return true; }
    uint32_t m3 = m2 & (m2 - 1);
    int r3 = __builtin_ctz(m3);
    if (cnt == 4) { leaf4<DiagT>(n, r0, r1, r2, r3, remCols, cols, d1, d2, allow, cur, ctx); return true; }
    int r4 = __builtin_ctz(m3 & (m3 - 1));
    leaf5<DiagT>(n, r0, r1, r2, r3, r4, remCols, cols, d1, d2, allow, cur, ctx);
    return true;
}

// Ultra-fast bitwise shift DFS for contiguous wide boards (N <= 16, remCnt >= 10, minRow >= 8)
void dfsFastShiftContig(int r, int remCnt, uint32_t freeMask, const uint32_t* allow,
                        uint32_t cols, uint32_t d1, uint32_t d2, uint8_t* cur, const EmitCtx& ctx) {
    if (remCnt == 5) {
        const uint32_t remCols = freeMask & ~cols;
        uint32_t s0 = allow[r] & ~(cols | d1 | d2);
        if (!s0) return;
        uint32_t s1 = allow[r + 1] & ~(cols | (d1 << 1) | (d2 >> 1));
        if (!s1) return;
        uint32_t s2 = allow[r + 2] & ~(cols | (d1 << 2) | (d2 >> 2));
        if (!s2) return;
        uint32_t s3 = allow[r + 3] & ~(cols | (d1 << 3) | (d2 >> 3));
        if (!s3) return;
        uint32_t s4 = allow[r + 4] & ~(cols | (d1 << 4) | (d2 >> 4));
        if (!s4) return;
        if ((s0 | s1 | s2 | s3 | s4) != remCols) return;
        do {
            uint32_t b0 = s0 & -s0; s0 &= s0 - 1;
            uint32_t m1 = s1 & ~(b0 | (b0 << 1) | (b0 >> 1)); if (!m1) continue;
            uint32_t m2 = s2 & ~(b0 | (b0 << 2) | (b0 >> 2)); if (!m2) continue;
            uint32_t m3 = s3 & ~(b0 | (b0 << 3) | (b0 >> 3)); if (!m3) continue;
            uint32_t m4 = s4 & ~(b0 | (b0 << 4) | (b0 >> 4)); if (!m4) continue;
            uint32_t rC1 = remCols ^ b0;
            if ((m1 | m2 | m3 | m4) != rC1) continue;
            cur[r] = static_cast<uint8_t>(__builtin_ctz(b0));
            do {
                uint32_t b1 = m1 & -m1; m1 &= m1 - 1;
                uint32_t k2 = m2 & ~(b1 | (b1 << 1) | (b1 >> 1)); if (!k2) continue;
                uint32_t k3 = m3 & ~(b1 | (b1 << 2) | (b1 >> 2)); if (!k3) continue;
                uint32_t k4 = m4 & ~(b1 | (b1 << 3) | (b1 >> 3)); if (!k4) continue;
                uint32_t rC2 = rC1 ^ b1;
                if ((k2 | k3 | k4) != rC2) continue;
                cur[r + 1] = static_cast<uint8_t>(__builtin_ctz(b1));
                do {
                    uint32_t b2 = k2 & -k2; k2 &= k2 - 1;
                    uint32_t p3 = k3 & ~(b2 | (b2 << 1) | (b2 >> 1)); if (!p3) continue;
                    uint32_t p4 = k4 & ~(b2 | (b2 << 2) | (b2 >> 2)); if (!p4) continue;
                    if ((p3 | p4) != (rC2 ^ b2)) continue;
                    cur[r + 2] = static_cast<uint8_t>(__builtin_ctz(b2));
                    do {
                        uint32_t b3 = p3 & -p3; p3 &= p3 - 1;
                        uint32_t b4 = p4 & ~(b3 | (b3 << 1) | (b3 >> 1));
                        if (b4) {
                            cur[r + 3] = static_cast<uint8_t>(__builtin_ctz(b3));
                            cur[r + 4] = static_cast<uint8_t>(__builtin_ctz(b4));
                            ctx.emit(cur);
                        }
                    } while (p3);
                } while (k2);
            } while (m1);
        } while (s0);
        return;
    }

    uint32_t safe = allow[r] & ~(cols | d1 | d2);
    while (safe) {
        uint32_t bit = safe & -safe;
        safe &= safe - 1;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsFastShiftContig(r + 1, remCnt - 1, freeMask, allow,
                           cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, ctx);
    }
}

// Ultra-light MRV with tail-call elimination for tiny (n <= 9, P >= 1) and constrained (P >= 2) boards
template <typename DiagT>
void dfsLeanTinyMRV(int n, uint32_t mask, uint32_t remRows, uint32_t cols, DiagT d1, DiagT d2,
                    int* cur, std::vector<std::vector<int>>& sols) {
    while (true) {
        if (!remRows) {
            sols.emplace_back(cur, cur + n);
            return;
        }
        int bestR = -1, bestCnt = 64;
        uint32_t bestSafe = 0;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            uint32_t atkD1 = static_cast<uint32_t>(d1 >> (n - 1 - r)) & mask;
            uint32_t atkD2 = static_cast<uint32_t>(d2 >> r) & mask;
            uint32_t safe = mask & ~(cols | atkD1 | atkD2);
            if (!safe) return;
            int cnt = __builtin_popcount(safe);
            if (cnt < bestCnt) {
                bestCnt = cnt;
                bestR = r;
                bestSafe = safe;
                if (cnt == 1) break;
            }
        }
        uint32_t nextRows = remRows ^ (1u << bestR);
        if (bestCnt == 1) {
            int c = __builtin_ctz(bestSafe);
            cur[bestR] = c;
            remRows = nextRows;
            cols |= bestSafe;
            d1 |= (static_cast<DiagT>(1) << (n - 1 - bestR + c));
            d2 |= (static_cast<DiagT>(1) << (bestR + c));
            continue;
        }
        do {
            uint32_t bit = bestSafe & -bestSafe;
            bestSafe &= bestSafe - 1;
            int c = __builtin_ctz(bit);
            cur[bestR] = c;
            if (!bestSafe) {
                remRows = nextRows;
                cols |= bit;
                d1 |= (static_cast<DiagT>(1) << (n - 1 - bestR + c));
                d2 |= (static_cast<DiagT>(1) << (bestR + c));
                break;
            }
            dfsLeanTinyMRV<DiagT>(n, mask, nextRows, cols | bit,
                                  d1 | (static_cast<DiagT>(1) << (n - 1 - bestR + c)),
                                  d2 | (static_cast<DiagT>(1) << (bestR + c)),
                                  cur, sols);
        } while (true);
    }
}

// Lean MRV with 1..5 row leaf unrolling + tail-call elimination on last branch
template <typename DiagT>
void dfsLeanMRV(int n, uint32_t freeMask, uint32_t remRows, uint32_t cols, DiagT d1, DiagT d2,
                const uint32_t* allow, uint8_t* cur, const EmitCtx& ctx) {
    while (true) {
        if (dispatchSmallRows<DiagT>(n, freeMask, remRows, cols, d1, d2, allow, cur, ctx)) return;

        int bestR = -1, bestCnt = 32;
        uint32_t bestSafe = 0;

        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            uint32_t safe = allow[r] & ~(cols | static_cast<uint32_t>(d1 >> (n - 1 - r)) | static_cast<uint32_t>(d2 >> r));
            if (!safe) return;
            int cnt = __builtin_popcount(safe);
            if (cnt < bestCnt) {
                bestCnt = cnt;
                bestR = r;
                bestSafe = safe;
                if (cnt == 1) break;
            }
        }

        if (bestCnt == 1) {
            int c = __builtin_ctz(bestSafe);
            cur[bestR] = static_cast<uint8_t>(c);
            remRows ^= (1u << bestR);
            cols |= bestSafe;
            d1 |= (static_cast<DiagT>(1) << (n - 1 - bestR + c));
            d2 |= (static_cast<DiagT>(1) << (bestR + c));
            continue;
        }

        uint32_t nextRows = remRows ^ (1u << bestR);
        do {
            uint32_t bit = bestSafe & -bestSafe;
            bestSafe &= bestSafe - 1;
            int c = __builtin_ctz(bit);
            cur[bestR] = static_cast<uint8_t>(c);
            if (!bestSafe) {
                remRows = nextRows;
                cols |= bit;
                d1 |= (static_cast<DiagT>(1) << (n - 1 - bestR + c));
                d2 |= (static_cast<DiagT>(1) << (bestR + c));
                break;
            }
            dfsLeanMRV<DiagT>(n, freeMask, nextRows, cols | bit,
                              d1 | (static_cast<DiagT>(1) << (n - 1 - bestR + c)),
                              d2 | (static_cast<DiagT>(1) << (bestR + c)),
                              allow, cur, ctx);
        } while (true);
    }
}

inline bool propagateConstraints(int n, uint32_t mask, uint32_t& fixedRows, uint32_t& fixedCols,
                                 uint64_t& fixedD1, uint64_t& fixedD2, uint32_t* rowAllow, uint8_t* cur) {
    bool changed = true;
    while (changed) {
        changed = false;
        uint32_t remRows = mask ^ fixedRows;
        if (!remRows) break;

        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            uint32_t safe = rowAllow[r];
            if (!safe) return false;
            if ((safe & (safe - 1)) == 0) {
                int c = __builtin_ctz(safe);
                uint32_t rBit = 1u << r;
                uint32_t cBit = 1u << c;
                uint64_t d1Bit = 1ULL << (n - 1 - r + c);
                uint64_t d2Bit = 1ULL << (r + c);
                if ((fixedCols & cBit) || (fixedD1 & d1Bit) || (fixedD2 & d2Bit)) return false;
                fixedRows |= rBit;
                fixedCols |= cBit;
                fixedD1 |= d1Bit;
                fixedD2 |= d2Bit;
                cur[r] = static_cast<uint8_t>(c);
                changed = true;
                for (uint32_t m2 = mask ^ fixedRows; m2; m2 &= m2 - 1) {
                    int r2 = __builtin_ctz(m2);
                    uint32_t aD1 = static_cast<uint32_t>(d1Bit >> (n - 1 - r2)) & mask;
                    uint32_t aD2 = static_cast<uint32_t>(d2Bit >> r2) & mask;
                    rowAllow[r2] &= ~(cBit | aD1 | aD2);
                    if (!rowAllow[r2]) return false;
                }
                break;
            }
        }
        if (changed) continue;

        uint32_t freeCols = mask ^ fixedCols;
        uint32_t seen1 = 0, seen2 = 0;
        for (uint32_t m = remRows; m; m &= m - 1) {
            uint32_t safe = rowAllow[__builtin_ctz(m)];
            seen2 |= (seen1 & safe);
            seen1 |= safe;
        }
        if ((seen1 & freeCols) != freeCols) return false;

        uint32_t hiddenSingles = freeCols & seen1 & ~seen2;
        if (hiddenSingles) {
            uint32_t cBit = hiddenSingles & -hiddenSingles;
            int c = __builtin_ctz(cBit);
            int ur = -1;
            for (uint32_t m = remRows; m; m &= m - 1) {
                int r = __builtin_ctz(m);
                if (rowAllow[r] & cBit) { ur = r; break; }
            }
            rowAllow[ur] = cBit;
            uint32_t rBit = 1u << ur;
            uint64_t d1Bit = 1ULL << (n - 1 - ur + c);
            uint64_t d2Bit = 1ULL << (ur + c);
            fixedRows |= rBit;
            fixedCols |= cBit;
            fixedD1 |= d1Bit;
            fixedD2 |= d2Bit;
            cur[ur] = static_cast<uint8_t>(c);
            changed = true;
            for (uint32_t m2 = mask ^ fixedRows; m2; m2 &= m2 - 1) {
                int r2 = __builtin_ctz(m2);
                uint32_t aD1 = static_cast<uint32_t>(d1Bit >> (n - 1 - r2)) & mask;
                uint32_t aD2 = static_cast<uint32_t>(d2Bit >> r2) & mask;
                rowAllow[r2] &= ~(cBit | aD1 | aD2);
                if (!rowAllow[r2]) return false;
            }
        }
    }
    return true;
}

inline void solveSubboard(int n, uint32_t freeCols, uint32_t remRows, uint32_t cols, uint32_t d1, uint32_t d2,
                          const uint32_t* rowAllow, uint8_t* cur, const EmitCtx& ctx) {
    if (dispatchSmallRows<uint32_t>(n, freeCols, remRows, cols, d1, d2, rowAllow, cur, ctx)) return;

    int remCnt = __builtin_popcount(remRows);
    if (n <= 16 && remCnt >= 10) {
        const int lo = __builtin_ctz(remRows);
        const int hi = 31 - __builtin_clz(remRows);
        if (hi - lo + 1 == remCnt) {
            int minRow = n;
            int topScore = 0, botScore = 0;
            const int half = n / 2;
            for (uint32_t m = remRows; m; m &= m - 1) {
                int r = __builtin_ctz(m);
                int pr = __builtin_popcount(rowAllow[r] & ~(cols | (d1 >> (n - 1 - r)) | (d2 >> r)));
                if (pr == 0) return;
                if (pr < minRow) minRow = pr;
                if (r < half) topScore += pr;
                else botScore += pr;
            }
            if (minRow >= 8) {
                if (ctx.mode == kSymNone && cols == 0 && botScore < topScore) {
                    uint32_t flipAllow[16];
                    uint8_t flipCur[16] = {};
                    const int nm1 = n - 1;
                    for (int r = 0; r < n; ++r) {
                        flipAllow[nm1 - r] = rowAllow[r];
                        flipCur[nm1 - r] = cur[r];
                    }
                    EmitCtx flipCtx{n, 0, kSymVFlippedRows, ctx.sols};
                    dfsFastShiftContig(nm1 - hi, remCnt, freeCols, flipAllow, 0, 0, 0, flipCur, flipCtx);
                    return;
                }
                dfsFastShiftContig(lo, remCnt, freeCols, rowAllow,
                                   cols, d1 >> (n - 1 - lo), d2 >> lo, cur, ctx);
                return;
            }
        }
    }

    dfsLeanMRV<uint32_t>(n, freeCols, remRows, cols, d1, d2, rowAllow, cur, ctx);
}

__attribute__((noinline))
void solveHeavyP0(int n, std::vector<std::vector<int>>& sols) {
    if (n <= 16) {
        sols.reserve(n <= 9 ? 512 : (n == 10 ? 1024 : (n == 11 ? 4096 : 16384)));
        uint32_t mask = (1u << n) - 1u;
        uint32_t allow[16];
        for (int r = 0; r < n; ++r) allow[r] = mask;
        solveD4(n, allow, sols);
    } else {
        uint8_t cur[kMaxN] = {};
        const uint32_t mask = (1u << n) - 1u;
        uint32_t rowAllow[kMaxN];
        for (int r = 0; r < n; ++r) rowAllow[r] = mask;
        EmitCtx ctx{n, 0, kSymNone, sols};
        dfsLeanMRV<uint64_t>(n, mask, mask, 0, 0, 0, rowAllow, cur, ctx);
    }
}

__attribute__((noinline))
void solveHeavyPreplaced(int n, const std::vector<std::pair<int, int>>& preplaced,
                         uint32_t fixedRows, uint32_t fixedCols, uint64_t fixedD1, uint64_t fixedD2,
                         const int* curIn, std::vector<std::vector<int>>& sols) {
    const int P = static_cast<int>(preplaced.size());
    const uint32_t mask = (1u << n) - 1u;
    uint8_t cur[kMaxN];
    uint32_t rowAllow[kMaxN];

    for (int r = 0; r < n; ++r) {
        cur[r] = static_cast<uint8_t>(curIn[r]);
        if (fixedRows & (1u << r)) {
            rowAllow[r] = 1u << cur[r];
        } else {
            uint32_t atkD1 = static_cast<uint32_t>(fixedD1 >> (n - 1 - r)) & mask;
            uint32_t atkD2 = static_cast<uint32_t>(fixedD2 >> r) & mask;
            rowAllow[r] = mask & ~(fixedCols | atkD1 | atkD2);
            if (!rowAllow[r]) return;
        }
    }

    if (P >= 2) {
        if (!propagateConstraints(n, mask, fixedRows, fixedCols, fixedD1, fixedD2, rowAllow, cur))
            return;
    }

    uint32_t remRows = mask ^ fixedRows;
    uint32_t freeCols = mask ^ fixedCols;

    if (!remRows) {
        sols.reserve(1);
        emitDirect(n, cur, sols);
        return;
    }

    const int remCnt = __builtin_popcount(remRows);
    if (remCnt <= 5) {
        EmitCtx ctx{n, 0, kSymNone, sols};
        if (n <= 16) {
            dispatchSmallRows<uint32_t>(n, freeCols, remRows, 0, 0, 0, rowAllow, cur, ctx);
        } else {
            dispatchSmallRows<uint64_t>(n, freeCols, remRows, 0, 0, 0, rowAllow, cur, ctx);
        }
        return;
    }

    if (n > 16) {
        sols.reserve(64);
        uint32_t colAllow[kMaxN] = {};
        int minRow = n, minCol = n;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            int pr = __builtin_popcount(rowAllow[r]);
            if (pr < minRow) minRow = pr;
            for (uint32_t mc = rowAllow[r]; mc; mc &= mc - 1)
                colAllow[__builtin_ctz(mc)] |= (1u << r);
        }
        for (uint32_t m = freeCols; m; m &= m - 1) {
            int pc = __builtin_popcount(colAllow[__builtin_ctz(m)]);
            if (pc < minCol) minCol = pc;
        }
        if (minCol < minRow) {
            uint8_t transCur[kMaxN] = {};
            for (int r = 0; r < n; ++r)
                if (fixedRows & (1u << r)) transCur[cur[r]] = static_cast<uint8_t>(r);
            EmitCtx ctx{n, 0, kSymTransposed, sols};
            dfsLeanMRV<uint64_t>(n, remRows, freeCols, 0, 0, 0, colAllow, transCur, ctx);
        } else {
            EmitCtx ctx{n, 0, kSymNone, sols};
            dfsLeanMRV<uint64_t>(n, freeCols, remRows, 0, 0, 0, rowAllow, cur, ctx);
        }
        return;
    }

    // N <= 16: Check D4 symmetries when P <= 4 and remCnt >= 8
    const int nm1 = n - 1;
    bool invR90 = false, invR180 = false, invH = false, invV = false, invD1 = false, invD2 = false;
    if (P <= 4 && remCnt >= 8) {
        auto hasOrigQ = [&](int r, int c) -> bool {
            for (const auto& [pr, pc] : preplaced)
                if (pr == r && pc == c) return true;
            return false;
        };
        invR90 = invR180 = invH = invV = invD1 = invD2 = true;
        for (const auto& [r, c] : preplaced) {
            if (!hasOrigQ(c, nm1 - r)) invR90 = false;
            if (!hasOrigQ(nm1 - r, nm1 - c)) invR180 = false;
            if (!hasOrigQ(nm1 - r, c)) invH = false;
            if (!hasOrigQ(r, nm1 - c)) invV = false;
            if (!hasOrigQ(c, r)) invD1 = false;
            if (!hasOrigQ(nm1 - c, nm1 - r)) invD2 = false;
        }
    }

    // Full D4 symmetry (8x) when row 0 is free (e.g. P=1 at exact center on odd N)
    if (invR90 && invH && n >= 7 && (remRows & 1u)) {
        sols.reserve(256);
        uint32_t d4Allow[16] = {};
        for (int r = 0; r < n; ++r) {
            d4Allow[r] = (fixedRows & (1u << r)) ? (1u << cur[r]) : rowAllow[r];
        }
        solveD4(n, d4Allow, sols);
        return;
    }

    if (P <= 1 && n >= 11) sols.reserve(256);

    // 2-fold symmetry breaking (2x speedup)
    if (invD1) {
        int r0 = __builtin_ctz(remRows);
        uint32_t nextRows = remRows ^ (1u << r0);
        uint32_t cand = rowAllow[r0];
        EmitCtx ctx{n, r0, kSymD1, sols};
        uint32_t subAllow[16];
        while (cand) {
            uint32_t bit = cand & -cand;
            cand &= cand - 1;
            int c = __builtin_ctz(bit);
            for (int r = 0; r < n; ++r) subAllow[r] = rowAllow[r];
            if (c != r0) {
                uint32_t colR0Bit = 1u << r0;
                for (int r = 0; r < c; ++r) subAllow[r] &= ~colR0Bit;
            }
            cur[r0] = static_cast<uint8_t>(c);
            uint32_t d1 = 1u << (n - 1 - r0 + c);
            uint32_t d2 = 1u << (r0 + c);
            solveSubboard(n, freeCols, nextRows, bit, d1, d2, subAllow, cur, ctx);
        }
        return;
    }

    if (invD2) {
        int r0 = __builtin_ctz(remRows);
        uint32_t nextRows = remRows ^ (1u << r0);
        uint32_t cand = rowAllow[r0];
        EmitCtx ctx{n, r0, kSymD2, sols};
        uint32_t subAllow[16];
        int targetCol = nm1 - r0;
        uint32_t tColBit = 1u << targetCol;
        while (cand) {
            uint32_t bit = cand & -cand;
            cand &= cand - 1;
            int c = __builtin_ctz(bit);
            for (int r = 0; r < n; ++r) subAllow[r] = rowAllow[r];
            if (c != targetCol) {
                for (int r = nm1 - c + 1; r < n; ++r) subAllow[r] &= ~tColBit;
            }
            cur[r0] = static_cast<uint8_t>(c);
            uint32_t d1 = 1u << (n - 1 - r0 + c);
            uint32_t d2 = 1u << (r0 + c);
            solveSubboard(n, freeCols, nextRows, bit, d1, d2, subAllow, cur, ctx);
        }
        return;
    }

    if (invH) {
        int r0 = -1;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            if (nm1 - r != r) { r0 = r; break; }
        }
        if (r0 >= 0) {
            int r1 = nm1 - r0;
            uint32_t nextRows = remRows ^ (1u << r0);
            uint32_t cand = rowAllow[r0];
            EmitCtx ctx{n, r0, kSymHFlip, sols};
            uint32_t subAllow[16];
            while (cand) {
                uint32_t bit = cand & -cand;
                cand &= cand - 1;
                int c = __builtin_ctz(bit);
                for (int r = 0; r < n; ++r) subAllow[r] = rowAllow[r];
                subAllow[r1] &= ~((bit << 1) - 1u);
                if (subAllow[r1]) {
                    cur[r0] = static_cast<uint8_t>(c);
                    uint32_t d1 = 1u << (n - 1 - r0 + c);
                    uint32_t d2 = 1u << (r0 + c);
                    solveSubboard(n, freeCols, nextRows, bit, d1, d2, subAllow, cur, ctx);
                }
            }
            return;
        }
    }

    if (invV) {
        int r0 = __builtin_ctz(remRows);
        uint32_t nextRows = remRows ^ (1u << r0);
        uint32_t halfMask = (1u << ((n + 1) / 2)) - 1u;
        uint32_t cand = rowAllow[r0] & halfMask;
        EmitCtx ctx{n, r0, kSymVFlip, sols};
        while (cand) {
            uint32_t bit = cand & -cand;
            cand &= cand - 1;
            int c = __builtin_ctz(bit);
            cur[r0] = static_cast<uint8_t>(c);
            uint32_t d1 = 1u << (n - 1 - r0 + c);
            uint32_t d2 = 1u << (r0 + c);
            solveSubboard(n, freeCols, nextRows, bit, d1, d2, rowAllow, cur, ctx);
        }
        return;
    }

    if (invR180) {
        int r0 = -1;
        for (uint32_t m = remRows; m; m &= m - 1) {
            int r = __builtin_ctz(m);
            if (nm1 - r != r) { r0 = r; break; }
        }
        if (r0 >= 0) {
            int r1 = nm1 - r0;
            uint32_t nextRows = remRows ^ (1u << r0);
            uint32_t cand = rowAllow[r0];
            EmitCtx ctx{n, r0, kSymR180, sols};
            uint32_t subAllow[16];
            while (cand) {
                uint32_t bit = cand & -cand;
                cand &= cand - 1;
                int c = __builtin_ctz(bit);
                int maxC1 = nm1 - c;
                uint32_t c1Mask = (maxC1 == 31) ? ~0u : ((1u << (maxC1 + 1)) - 1u);
                for (int r = 0; r < n; ++r) subAllow[r] = rowAllow[r];
                subAllow[r1] &= c1Mask;
                if (subAllow[r1]) {
                    cur[r0] = static_cast<uint8_t>(c);
                    uint32_t d1 = 1u << (n - 1 - r0 + c);
                    uint32_t d2 = 1u << (r0 + c);
                    solveSubboard(n, freeCols, nextRows, bit, d1, d2, subAllow, cur, ctx);
                }
            }
            return;
        }
    }

    uint32_t colAllow[16] = {};
    int minRow = n, minCol = n;
    int tightRows = 0, tightCols = 0;

    for (uint32_t m = remRows; m; m &= m - 1) {
        int r = __builtin_ctz(m);
        int pr = __builtin_popcount(rowAllow[r]);
        if (pr < minRow) minRow = pr;
        if (pr <= 2) ++tightRows;
        for (uint32_t mc = rowAllow[r]; mc; mc &= mc - 1)
            colAllow[__builtin_ctz(mc)] |= (1u << r);
    }

    for (uint32_t m = freeCols; m; m &= m - 1) {
        int c = __builtin_ctz(m);
        int pc = __builtin_popcount(colAllow[c]);
        if (pc < minCol) minCol = pc;
        if (pc <= 2) ++tightCols;
    }

    if (minCol < minRow || (minCol == minRow && tightCols > tightRows)) {
        uint8_t transCur[16] = {};
        for (int r = 0; r < n; ++r)
            if (fixedRows & (1u << r)) transCur[cur[r]] = static_cast<uint8_t>(r);
        EmitCtx ctx{n, 0, kSymTransposed, sols};
        solveSubboard(n, remRows, freeCols, 0, 0, 0, colAllow, transCur, ctx);
    } else {
        EmitCtx ctx{n, 0, kSymNone, sols};
        solveSubboard(n, freeCols, remRows, 0, 0, 0, rowAllow, cur, ctx);
    }
}

} // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
    std::vector<std::vector<int>> sols;
    if (n < 1 || n > 31) return sols;
    const int P = static_cast<int>(preplaced.size());
    if (P > n) return sols;

    if (n == 2 || n == 3) return sols;

    if (P == 0 && n >= 7) {
        solveHeavyP0(n, sols);
        if (snapshotsEnabled()) {
            for (size_t i = 0; i < sols.size(); ++i)
                NQ_SNAPSHOT(nq::queensOf(sols[i]), "solusi " + std::to_string(i + 1));
        }
        return sols;
    }

    const uint32_t mask = (1u << n) - 1u;
    uint32_t remRows = mask, cols = 0;
    uint64_t d1 = 0, d2 = 0;
    int cur[kMaxN];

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

    if (n > 16 || (n >= 10 && P <= 1)) {
        solveHeavyPreplaced(n, preplaced, mask ^ remRows, cols, d1, d2, cur, sols);
    } else if (n <= 16) {
        dfsLeanTinyMRV<uint32_t>(n, mask, remRows, cols, static_cast<uint32_t>(d1), static_cast<uint32_t>(d2), cur, sols);
    } else {
        dfsLeanTinyMRV<uint64_t>(n, mask, remRows, cols, d1, d2, cur, sols);
    }

    if (snapshotsEnabled()) {
        for (size_t i = 0; i < sols.size(); ++i)
            NQ_SNAPSHOT(nq::queensOf(sols[i]), "solusi " + std::to_string(i + 1));
    }
    return sols;
}
