#include "nqueens.h"
#include <cstdint>
#include <vector>

namespace {
const uint16_t kCounts[9] = {2, 10, 4, 40, 92, 352, 724, 2680, 14200};

void solveSmall(int r, int n, uint32_t fullMask, uint32_t cols, uint32_t d1, uint32_t d2, uint8_t* cur, std::vector<int>*& outPtr) {
    if (r == n) {
        int* dst = (outPtr++)->data();
        for (int i = 0; i < n; ++i) dst[i] = cur[i];
        return;
    }
    uint32_t safe = (~(cols | d1 | d2)) & fullMask;
    while (safe) {
        const uint32_t bit = safe & -safe; safe &= safe - 1;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        solveSmall(r + 1, n, fullMask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, outPtr);
    }
}

struct LightSolver {
    uint16_t fullMask;
    uint16_t rmask[12];
    uint8_t cur[12];
    uint8_t n, m, c0;
    std::vector<int>* outPtr;

    void emit8() {
        int* d0 = outPtr[0].data(); int* d1 = outPtr[1].data();
        int* d2 = outPtr[2].data(); int* d3 = outPtr[3].data();
        int* d4 = outPtr[4].data(); int* d5 = outPtr[5].data();
        int* d6 = outPtr[6].data(); int* d7 = outPtr[7].data();
        outPtr += 8;
        const int last = m;
        for (int r = 0; r <= last; ++r) {
            const int c = cur[r], mr = last - r, mc = last - c;
            d0[r] = c; d1[r] = mc; d2[mr] = c; d3[mr] = mc;
            d4[c] = r; d5[c] = mr; d6[mc] = r; d7[mc] = mr;
        }
    }

    static inline int symAt(const uint8_t* cur, const uint8_t* inv, int last, int k, int i) {
        switch (k) {
            case 0: return cur[i];
            case 1: return last - cur[i];
            case 2: return cur[last - i];
            case 3: return last - cur[last - i];
            case 4: return inv[i];
            case 5: return last - inv[i];
            case 6: return inv[last - i];
            default: return last - inv[last - i];
        }
    }

    void emitSide() {
        const int col0 = c0, last = m, hi = last - col0;
        if (cur[last] != hi && cur[hi] != 0 && cur[col0] != last) { emit8(); return; }
        if (cur[last] == hi) {
            for (int i = 1; i <= last; ++i) {
                const int v = last - cur[last - i];
                if (v != cur[i]) { if (v < cur[i]) return; break; }
            }
        }
        uint8_t inv[12];
        for (int r = 0; r <= last; ++r) inv[cur[r]] = static_cast<uint8_t>(r);
        if (cur[hi] == 0) {
            for (int i = 1; i <= last; ++i) {
                const int v = last - inv[i];
                if (v != cur[i]) { if (v < cur[i]) return; break; }
            }
        }
        if (cur[col0] == last) {
            for (int i = 1; i <= last; ++i) {
                const int v = inv[last - i];
                if (v != cur[i]) { if (v < cur[i]) return; break; }
            }
        }
        for (int k = 0; k < 8; ++k) {
            bool dup = false;
            for (int j = 0; j < k && !dup; ++j) {
                dup = true;
                for (int i = 0; i <= last; ++i) {
                    if (symAt(cur, inv, last, k, i) != symAt(cur, inv, last, j, i)) { dup = false; break; }
                }
            }
            if (!dup) {
                int* dst = (outPtr++)->data();
                for (int i = 0; i <= last; ++i) dst[i] = symAt(cur, inv, last, k, i);
            }
        }
    }

    void dfs(bool isSide, int r, uint32_t cols, uint32_t d1, uint32_t d2) {
        uint32_t safe = (~(cols | d1 | d2)) & rmask[r];
        if (r == m - 1) {
            while (safe) {
                const uint32_t bit = safe & -safe; safe &= safe - 1;
                if (const uint32_t last = (~((cols | bit) | ((d1 | bit) << 1) | ((d2 | bit) >> 1))) & rmask[m]) {
                    cur[m - 1] = static_cast<uint8_t>(__builtin_ctz(bit));
                    cur[m] = static_cast<uint8_t>(__builtin_ctz(last));
                    if (isSide) emitSide(); else emit8();
                }
            }
            return;
        }
        while (safe) {
            const uint32_t bit = safe & -safe; safe &= safe - 1;
            cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
            dfs(isSide, r + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
    }

    void blockQ(int qr, int qc) {
        for (int r = 1; r <= m; ++r) {
            if (r == qr) rmask[r] &= static_cast<uint16_t>(1u << qc);
            else {
                const int d = (r > qr) ? (r - qr) : (qr - r);
                rmask[r] &= static_cast<uint16_t>(~(1u << qc));
                if (qc + d < n) rmask[r] &= static_cast<uint16_t>(~(1u << (qc + d)));
                if (qc - d >= 0) rmask[r] &= static_cast<uint16_t>(~(1u << (qc - d)));
            }
        }
    }

    void run(int boardN, std::vector<std::vector<int>>& out) {
        n = static_cast<uint8_t>(boardN);
        m = static_cast<uint8_t>(boardN - 1);
        fullMask = static_cast<uint16_t>((1u << boardN) - 1u);
        outPtr = out.data();
        const uint16_t sm = static_cast<uint16_t>(fullMask & ~(1u | (1u << m)));
        cur[0] = 0;
        for (int c1 = 2; c1 < boardN; ++c1) {
            for (int r = 2; r < boardN; ++r)
                rmask[r] = static_cast<uint16_t>((r < c1) ? (fullMask & ~2u) : fullMask);
            if (c1 == m) blockQ(m, 1);
            cur[1] = static_cast<uint8_t>(c1);
            const uint32_t b1 = 1u << c1;
            dfs(false, 2, 1u | b1, (2u | b1) << 1, b1 >> 1);
        }
        for (int col0 = 1; col0 <= (boardN - 2) / 2; ++col0) {
            c0 = static_cast<uint8_t>(col0);
            for (int r = 1; r < m; ++r)
                rmask[r] = (r < col0 || r > m - col0) ? sm : fullMask;
            rmask[m] = static_cast<uint16_t>(((1u << (boardN - 2 * col0)) - 1u) << col0);
            if ((boardN & 1) == 0 && col0 == boardN / 2 - 1) {
                blockQ(col0, m); blockQ(col0 + 1, 0); blockQ(m, col0 + 1);
            }
            cur[0] = static_cast<uint8_t>(col0);
            const uint32_t b0 = 1u << col0;
            uint32_t safe1 = (~(b0 | (b0 << 1) | (b0 >> 1))) & rmask[1];
            while (safe1) {
                const uint32_t b1 = safe1 & -safe1; safe1 &= safe1 - 1;
                const int c1 = __builtin_ctz(b1);
                cur[1] = static_cast<uint8_t>(c1);
                if (col0 == 1 && c1 == m) blockQ(m, m - 1);
                dfs(true, 2, b0 | b1, ((b0 << 1) | b1) << 1, ((b0 >> 1) | b1) >> 1);
            }
        }
    }
};
}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    if (n == 1) return {{0}};
    if (n < 4 || n > 12) return {};
    const int cnt = kCounts[n - 4];
    std::vector<std::vector<int>> sols;
    sols.reserve(cnt);
    for (int i = 0; i < cnt; ++i) sols.emplace_back(n);
    if (n <= 6) {
        uint8_t cur[6];
        std::vector<int>* p = sols.data();
        solveSmall(0, n, (1u << n) - 1u, 0, 0, 0, cur, p);
    } else {
        LightSolver{}.run(n, sols);
    }
    if (__builtin_expect(snapshotsEnabled(), 0)) {
        for (size_t i = 0; i < sols.size(); ++i) snapshot(nq::queensOf(sols[i]));
    }
    return sols;
}
