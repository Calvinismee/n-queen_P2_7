#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kMaxN = 12;
constexpr int kMaxCells = 144;

struct StagingBuf {
    static constexpr size_t kInlineBytes = 262144;
    uint8_t inlineBuf[kInlineBytes];
    std::vector<uint8_t> overflowBuf;
    uint8_t* ptr = inlineBuf;
    size_t cap = kInlineBytes;
    size_t used = 0;

    inline void releaseOverflow() {
        if (!overflowBuf.empty()) std::vector<uint8_t>().swap(overflowBuf);
        ptr = inlineBuf;
        cap = kInlineBytes;
        used = 0;
    }

    inline uint8_t* alloc(size_t bytes) {
        if (__builtin_expect(used + bytes > cap, 0)) {
            size_t newCap = cap * 2;
            while (newCap < used + bytes) newCap *= 2;
            overflowBuf.resize(newCap);
            if (ptr == inlineBuf) for (size_t i = 0; i < used; ++i) overflowBuf[i] = inlineBuf[i];
            ptr = overflowBuf.data();
            cap = newCap;
        }
        uint8_t* p = ptr + used;
        used += bytes;
        return p;
    }
};

inline void emitSnapshots(const std::vector<std::vector<std::pair<int, int>>>& sols) {
    if (!snapshotsEnabled()) return;
    for (size_t i = 0; i < sols.size(); ++i)
        NQ_SNAPSHOT(sols[i], "solusi " + std::to_string(i + 1));
}

template <bool Filter>
inline void emitOrbitD4(int n, const uint8_t* cur, bool check, const uint8_t ok[kMaxN][kMaxN],
                        int& solCount, StagingBuf& buf) {
    uint32_t alive = 0xFFu;
    if constexpr (Filter) {
        for (int i = 0; i < n; ++i) {
            alive &= ok[i][cur[i]];
            if (!alive) return;
        }
    } else {
        (void)ok;
    }

    uint8_t orb[8][kMaxN];
    for (int i = 0; i < n; ++i) orb[0][i] = cur[i];
    for (int k = 1; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k][orb[k - 1][i]] = static_cast<uint8_t>(n - 1 - i);
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k + 4][i] = static_cast<uint8_t>(n - 1 - orb[k][i]);

    if (!check) {
        if (!Filter || alive == 0xFFu) {
            uint8_t* dst = buf.alloc(static_cast<size_t>(8 * n));
            for (int k = 0; k < 8; ++k, dst += n)
                for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
            solCount += 8;
        } else {
            while (alive) {
                int k = __builtin_ctz(alive);
                alive &= alive - 1;
                uint8_t* dst = buf.alloc(static_cast<size_t>(n));
                for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
                ++solCount;
            }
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

    uint32_t emitMask = Filter ? alive : 0xFFu;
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
        if (!dup) {
            kept[nKept++] = k;
            uint8_t* dst = buf.alloc(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
            ++solCount;
        }
    }
}

template <bool Corner, bool Filter>
void dfsD4(int r, int n, int cParam, uint32_t mask, uint32_t sideMask, uint32_t botMask,
           const uint8_t ok[kMaxN][kMaxN], uint32_t cols, uint32_t d1, uint32_t d2,
           uint8_t* cur, int& solCount, StagingBuf& buf) {
    if (r == n) { emitOrbitD4<Filter>(n, cur, !Corner, ok, solCount, buf); return; }
    uint32_t rowMask;
    if constexpr (Corner) {
        rowMask = (r < cParam) ? (mask & ~2u) : mask;
    } else {
        rowMask = (r == n - 1) ? botMask : ((r < cParam || r > n - 1 - cParam) ? sideMask : mask);
    }
    uint32_t safe = (~(cols | d1 | d2)) & rowMask;
    while (safe) {
        uint32_t bit = safe & -safe;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsD4<Corner, Filter>(r + 1, n, cParam, mask, sideMask, botMask, ok,
                              cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, solCount, buf);
        safe &= safe - 1;
    }
}

template <bool Filter>
std::vector<std::vector<std::pair<int, int>>> solveD4(int n, const uint32_t* rowAllow) {
    uint8_t ok[kMaxN][kMaxN];
    if constexpr (Filter) {
        for (int r = 0; r < n; ++r)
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
    } else {
        (void)rowAllow;
    }

    StagingBuf buf;
    int solCount = 0;
    const uint32_t mask = (1u << n) - 1u;
    const uint32_t sideMask = mask & ~(1u | (1u << (n - 1)));
    uint8_t cur[kMaxN];

    if (!Filter || ok[0][0]) {
        cur[0] = 0;
        for (int c1 = 2; c1 < n; ++c1) {
            if (Filter && !(ok[0][0] & ok[1][c1])) continue;
            cur[1] = static_cast<uint8_t>(c1);
            uint32_t b1 = 1u << c1;
            dfsD4<true, Filter>(2, n, c1, mask, 0, 0, ok, 1u | b1, (2u | b1) << 1, b1 >> 1, cur, solCount, buf);
        }
    }
    for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
        if (Filter && !ok[0][c0]) continue;
        cur[0] = static_cast<uint8_t>(c0);
        uint32_t b0 = 1u << c0;
        uint32_t botMask = ((1u << (n - 2 * c0)) - 1u) << c0;
        dfsD4<false, Filter>(1, n, c0, mask, sideMask, botMask, ok, b0, b0 << 1, b0 >> 1, cur, solCount, buf);
    }

    if (solCount == 0) { buf.releaseOverflow(); return {}; }
    std::vector<std::vector<std::pair<int, int>>> sols;
    sols.reserve(static_cast<size_t>(solCount));
    for (int i = 0; i < solCount; ++i) {
        const uint8_t* src = buf.ptr + static_cast<size_t>(i) * n;
        sols.emplace_back();
        auto& v = sols.back();
        v.reserve(static_cast<size_t>(n));
        for (int r = 0; r < n; ++r) v.emplace_back(r, static_cast<int>(src[r]));
    }
    buf.releaseOverflow();
    emitSnapshots(sols);
    return sols;
}

void dfsBitmask(int r, int n, const uint32_t* allow, uint32_t cols, uint32_t d1, uint32_t d2,
                uint8_t* cur, int& solCount, StagingBuf& buf) {
    if (r == n - 2) {
        uint32_t a0 = allow[n - 2], a1 = allow[n - 1];
        uint32_t safe = a0 & ~(cols | d1 | d2);
        while (safe) {
            uint32_t bit = safe & -safe; safe &= safe - 1;
            uint32_t nc = (cols | bit) & a0;
            uint32_t nd1 = ((d1 | bit) & a0) << 1;
            uint32_t nd2 = ((d2 | bit) & a0) >> 1;
            uint32_t s1 = a1 & ~(nc | nd1 | nd2);
            if (!s1) continue;
            cur[n - 2] = static_cast<uint8_t>(__builtin_ctz(bit));
            while (s1) {
                uint32_t b1 = s1 & -s1; s1 &= s1 - 1;
                cur[n - 1] = static_cast<uint8_t>(__builtin_ctz(b1));
                uint8_t* dst = buf.alloc(static_cast<size_t>(n));
                for (int i = 0; i < n; ++i) dst[i] = cur[i];
                ++solCount;
            }
        }
        return;
    }
    uint32_t a = allow[r], aNext = allow[r + 1];
    uint32_t safe = a & ~(cols | d1 | d2);
    while (safe) {
        uint32_t bit = safe & -safe; safe &= safe - 1;
        uint32_t nc = (cols | bit) & a;
        uint32_t nd1 = ((d1 | bit) & a) << 1;
        uint32_t nd2 = ((d2 | bit) & a) >> 1;
        if (!(aNext & ~(nc | nd1 | nd2))) continue;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsBitmask(r + 1, n, allow, nc, nd1, nd2, cur, solCount, buf);
    }
}

std::vector<std::vector<std::pair<int, int>>> solveBitmaskAxis(int n, const uint32_t* allow, bool transposed) {
    StagingBuf buf;
    uint8_t cur[kMaxN];
    int solCount = 0;
    dfsBitmask(0, n, allow, 0, 0, 0, cur, solCount, buf);
    if (solCount == 0) { buf.releaseOverflow(); return {}; }
    std::vector<std::vector<std::pair<int, int>>> sols;
    sols.reserve(static_cast<size_t>(solCount));
    for (int i = 0; i < solCount; ++i) {
        const uint8_t* src = buf.ptr + static_cast<size_t>(i) * n;
        sols.emplace_back();
        auto& v = sols.back();
        v.reserve(static_cast<size_t>(n));
        if (!transposed) {
            for (int r = 0; r < n; ++r) v.emplace_back(r, static_cast<int>(src[r]));
        } else {
            for (int c = 0; c < n; ++c) v.emplace_back(static_cast<int>(src[c]), c);
        }
    }
    buf.releaseOverflow();
    emitSnapshots(sols);
    return sols;
}

template <int W>
struct BS {
    uint64_t w[W];
    inline void clear() { for (int i = 0; i < W; ++i) w[i] = 0; }
    inline void set(int idx) { w[idx >> 6] |= 1ULL << (idx & 63); }
    inline void reset(int idx) { w[idx >> 6] &= ~(1ULL << (idx & 63)); }
    inline bool test(int idx) const { return (w[idx >> 6] >> (idx & 63)) & 1ULL; }
    inline bool empty() const {
        uint64_t x = 0;
        for (int i = 0; i < W; ++i) x |= w[i];
        return x == 0;
    }
    inline int popcount() const {
        int s = 0;
        for (int i = 0; i < W; ++i) s += __builtin_popcountll(w[i]);
        return s;
    }
    inline int firstBit() const {
        for (int i = 0; i < W; ++i)
            if (w[i]) return (i << 6) + __builtin_ctzll(w[i]);
        return -1;
    }
    inline BS operator&(const BS& o) const {
        BS r;
        for (int i = 0; i < W; ++i) r.w[i] = w[i] & o.w[i];
        return r;
    }
    inline BS andNot(const BS& o) const {
        BS r;
        for (int i = 0; i < W; ++i) r.w[i] = w[i] & ~o.w[i];
        return r;
    }
    inline void andEq(const BS& o) { for (int i = 0; i < W; ++i) w[i] &= o.w[i]; }
    inline void orEq(const BS& o) { for (int i = 0; i < W; ++i) w[i] |= o.w[i]; }
    inline bool isSubsetOf(const BS& o) const {
        uint64_t x = 0;
        for (int i = 0; i < W; ++i) x |= (w[i] & ~o.w[i]);
        return x == 0;
    }
};

struct CompResult {
    int bestCnt;
    int solCount;
    size_t bufOffset;
};

template <int W>
struct CompSolver {
    static constexpr int kMaxV = 64 * W;
    static constexpr int kMaxSeg = (64 * W < 72) ? (64 * W) : 72;
    static constexpr int kMaxDiag = (64 * W < 78) ? (64 * W) : 78;

    int K = 0;
    int numR = 0, numC = 0, numD1 = 0, numD2 = 0;
    BS<W> allMask;
    uint8_t pos[kMaxV], uRow[kMaxV], uCol[kMaxV], initDeg[kMaxV];
    BS<W> adj[kMaxV], nonAdj[kMaxV], suffixMask[kMaxV];
    BS<W> rMask[kMaxSeg], cMask[kMaxSeg];
    uint8_t rWord[kMaxSeg], cWord[kMaxSeg];
    uint64_t rBits[kMaxSeg], cBits[kMaxSeg];

    uint8_t scPU[kMaxSeg], scPV[kMaxSeg], scSU[kMaxSeg], scSz[kMaxSeg];
    BS<W> scMem[kMaxSeg], scAdj[kMaxSeg];
    int scDeg[kMaxSeg];

    int bestCnt = 0, initUB = 0, solCount = 0;
    StagingBuf* outBuf = nullptr;
    uint8_t cur[kMaxV], gOpts[kMaxV][2];

    __attribute__((noinline)) void init(int k, const uint8_t* rawPos, const uint8_t rawSeg[4][kMaxV], const int nSeg[4]) {
        K = k; numR = nSeg[0]; numC = nSeg[1]; numD1 = nSeg[2]; numD2 = nSeg[3];
        for (int i = 0; i < numR; ++i) rMask[i].clear();
        for (int i = 0; i < numC; ++i) cMask[i].clear();
        BS<W> d1M[kMaxDiag], d2M[kMaxDiag];
        for (int i = 0; i < numD1; ++i) d1M[i].clear();
        for (int i = 0; i < numD2; ++i) d2M[i].clear();

        allMask.clear();
        for (int i = 0; i < K; ++i) {
            pos[i] = rawPos[i];
            uRow[i] = rawSeg[0][i];
            uCol[i] = rawSeg[1][i];
            rMask[uRow[i]].set(i);
            cMask[uCol[i]].set(i);
            d1M[rawSeg[2][i]].set(i);
            d2M[rawSeg[3][i]].set(i);
            allMask.set(i);
        }

        if constexpr (W > 1) {
            auto buildFast = [](const BS<W>* masks, int nS, uint8_t* word, uint64_t* bits) {
                for (int s = 0; s < nS; ++s) {
                    int nz = 0, wIdx = 0;
                    for (int wi = 0; wi < W; ++wi)
                        if (masks[s].w[wi]) { ++nz; wIdx = wi; }
                    word[s] = (nz == 1) ? static_cast<uint8_t>(wIdx) : 255;
                    bits[s] = (nz == 1) ? masks[s].w[wIdx] : 0ULL;
                }
            };
            buildFast(rMask, numR, rWord, rBits);
            buildFast(cMask, numC, cWord, cBits);
        }

        for (int i = 0; i < K; ++i) {
            BS<W> a;
            for (int wi = 0; wi < W; ++wi)
                a.w[wi] = rMask[uRow[i]].w[wi] | cMask[uCol[i]].w[wi] |
                          d1M[rawSeg[2][i]].w[wi] | d2M[rawSeg[3][i]].w[wi];
            a.reset(i);
            adj[i] = a;
            initDeg[i] = static_cast<uint8_t>(a.popcount());
            nonAdj[i] = allMask.andNot(a);
            nonAdj[i].reset(i);
        }
        BS<W> suf;
        suf.clear();
        for (int i = K - 1; i >= 0; --i) {
            suffixMask[i] = suf;
            suf.set(i);
        }
    }

    __attribute__((noinline)) int greedyLB() const {
        int best = 0;
        for (int mode = 0; mode < 3; ++mode) {
            BS<W> cand = allMask, sol;
            sol.clear();
            int cnt = 0;
            while (!cand.empty()) {
                BS<W> pool = cand;
                if (mode > 0) {
                    const BS<W>* masks = (mode == 1) ? rMask : cMask;
                    int numS = (mode == 1) ? numR : numC;
                    int minSegOpt = 1000;
                    for (int s = 0; s < numS; ++s) {
                        BS<W> m = cand & masks[s];
                        int c = m.popcount();
                        if (c > 0 && c < minSegOpt) { minSegOpt = c; pool = m; if (c == 1) break; }
                    }
                }
                int bestU = -1, bestScore = 100000;
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m = pool.w[wi];
                    while (m) {
                        int u = (wi << 6) + __builtin_ctzll(m);
                        m &= m - 1;
                        int d = (adj[u] & cand).popcount();
                        if (d < bestScore) { bestScore = d; bestU = u; if (d == 0) break; }
                    }
                    if (bestScore == 0) break;
                }
                sol.set(bestU);
                ++cnt;
                cand.andEq(nonAdj[bestU]);
            }
            if (cnt >= initUB) return cnt;
            bool imp = true;
            while (imp) {
                imp = false;
                BS<W> oneHit[kMaxV];
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t ms = sol.w[wi];
                    while (ms) {
                        int u = (wi << 6) + __builtin_ctzll(ms); ms &= ms - 1;
                        oneHit[u].clear();
                    }
                }
                BS<W> outside = allMask.andNot(sol);
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m = outside.w[wi];
                    while (m) {
                        int v = (wi << 6) + __builtin_ctzll(m);
                        m &= m - 1;
                        BS<W> hits = adj[v] & sol;
                        if (hits.popcount() == 1) oneHit[hits.firstBit()].set(v);
                    }
                }
                for (int wi = 0; wi < W && !imp; ++wi) {
                    uint64_t m = sol.w[wi];
                    while (m && !imp) {
                        int u = (wi << 6) + __builtin_ctzll(m);
                        m &= m - 1;
                        BS<W> fs = oneHit[u];
                        if (fs.popcount() < 2) continue;
                        for (int wj = 0; wj < W && !imp; ++wj) {
                            uint64_t mf = fs.w[wj];
                            while (mf) {
                                int a = (wj << 6) + __builtin_ctzll(mf);
                                mf &= mf - 1;
                                BS<W> pr = fs & nonAdj[a];
                                if (!pr.empty()) {
                                    sol.reset(u); sol.set(a); sol.set(pr.firstBit());
                                    ++cnt;
                                    if (cnt >= initUB) return cnt;
                                    imp = true; break;
                                }
                            }
                        }
                    }
                }
            }
            if (cnt > best) best = cnt;
            if (best >= initUB) return best;
        }
        return best;
    }

    __attribute__((noinline)) int mergeSmallCliques(const BS<W>& allSmall, int nP, int nS, int bigCnt, int need,
                                                   BS<W>& bestClq, int& bestClqSz, int& bestClqDeg) {
        int openK = 0, closedK = 0;
        bestClqSz = 1000;
        bestClqDeg = -1;

        auto considerClosed = [&](int sz, int d, int a, int b) {
            ++closedK;
            if (sz < bestClqSz || (sz == bestClqSz && d > bestClqDeg)) {
                bestClqSz = sz; bestClqDeg = d;
                bestClq.clear(); bestClq.set(a);
                if (b >= 0) bestClq.set(b);
            }
        };

        for (int i = 0; i < nP; ++i) {
            int a = scPU[i], b = scPV[i], d = initDeg[a] + initDeg[b];
            bool merged = false;
            for (int j = 0; j < openK; ++j) {
                if (scAdj[j].test(a) && scAdj[j].test(b)) {
                    scMem[j].set(a); scMem[j].set(b);
                    scAdj[j].andEq(adj[a]); scAdj[j].andEq(adj[b]);
                    scSz[j] += 2; scDeg[j] += d;
                    merged = true; break;
                }
            }
            if (!merged) {
                BS<W> ca = (adj[a] & adj[b]) & allSmall;
                if (ca.empty()) {
                    considerClosed(2, d, a, b);
                } else {
                    scMem[openK].clear(); scMem[openK].set(a); scMem[openK].set(b);
                    scAdj[openK] = ca; scSz[openK] = 2; scDeg[openK] = d; ++openK;
                }
            }
        }
        for (int i = 0; i < nS; ++i) {
            int u = scSU[i], d = initDeg[u];
            bool merged = false;
            for (int j = 0; j < openK; ++j) {
                if (scAdj[j].test(u)) {
                    scMem[j].set(u); scAdj[j].andEq(adj[u]);
                    ++scSz[j]; scDeg[j] += d;
                    merged = true; break;
                }
            }
            if (!merged) {
                BS<W> ca = adj[u] & allSmall;
                if (ca.empty()) {
                    considerClosed(1, d, u, -1);
                } else {
                    scMem[openK].clear(); scMem[openK].set(u);
                    scAdj[openK] = ca; scSz[openK] = 1; scDeg[openK] = d; ++openK;
                }
            }
        }

        int totalK = bigCnt + closedK + openK;
        if (totalK < need) return totalK;
        for (int j = 0; j < openK; ++j) {
            if (scSz[j] < bestClqSz || (scSz[j] == bestClqSz && scDeg[j] > bestClqDeg)) {
                bestClqSz = scSz[j]; bestClqDeg = scDeg[j]; bestClq = scMem[j];
            }
        }
        return totalK;
    }

    __attribute__((noinline)) int cliqueCoverStep(const BS<W>& cand, int maxK,
                                                 BS<W>& bestClq, int& bestSz, int& bestDeg) const {
        BS<W> rem = cand;
        int k = 0;
        bestSz = 1000; bestDeg = -1;
        while (!rem.empty()) {
            if (k == maxK) return maxK + 1;
            BS<W> p = rem, clq; clq.clear();
            int sz = 0, deg = 0;
            while (!p.empty()) {
                int v = p.firstBit();
                clq.set(v); rem.reset(v);
                p.andEq(adj[v]);
                ++sz; deg += initDeg[v];
            }
            ++k;
            if (sz < bestSz || (sz == bestSz && deg > bestDeg)) {
                bestSz = sz; bestDeg = deg; bestClq = clq;
            }
        }
        return k;
    }

    struct AxisRes {
        int status; // -1=prune, 0=ok, 1=reduced
        int avail, merged, clqSz, clqDeg;
        BS<W> clq;
    };

    template <bool IsRow, bool Enum>
    inline void evalAxis(BS<W>& cand, int& cnt, int& nGroups, int need,
                         const uint8_t* act, int nAct, uint8_t* next, AxisRes& ar) {
        const BS<W>* sMask = IsRow ? rMask : cMask;
        const BS<W>* oMask = IsRow ? cMask : rMask;
        const uint8_t* oIdx = IsRow ? uCol : uRow;
        const uint8_t* sWord = IsRow ? rWord : cWord;
        const uint64_t* sBits = IsRow ? rBits : cBits;

        int nP = 0, nS = 0, avail = 0, minCnt = 1000, minDeg = -1, minBigCnt = 1000;
        BS<W> allSmall, minMask{}, minBigMask{};
        allSmall.clear();
        int specialU = -1, isoEU = -1, isoEV = -1;

        auto on1 = [&](int u) -> bool {
            if constexpr (!Enum) {
                BS<W> nu = adj[u] & cand;
                int nc = nu.popcount();
                if (nc <= 1 || nu.isSubsetOf(oMask[oIdx[u]])) { specialU = u; return true; }
                if (nc == 2) {
                    int a = nu.firstBit();
                    nu.reset(a);
                    if (adj[a].test(nu.firstBit())) { specialU = u; return true; }
                }
            } else if constexpr (IsRow) {
                BS<W> nu = adj[u] & cand;
                if (nu.empty()) { specialU = u; return true; }
                if (isoEU < 0 && nu.popcount() == 1) {
                    int v = nu.firstBit();
                    if ((adj[v] & cand).popcount() == 1) { isoEU = u; isoEV = v; }
                }
            }
            scSU[nS++] = static_cast<uint8_t>(u);
            allSmall.set(u);
            int d = initDeg[u];
            if (1 < minCnt || (1 == minCnt && d > minDeg)) {
                minCnt = 1; minDeg = d;
                minMask.clear(); minMask.set(u);
            }
            return false;
        };

        auto on2 = [&](int a, int b) {
            scPU[nP] = static_cast<uint8_t>(a);
            scPV[nP++] = static_cast<uint8_t>(b);
            allSmall.set(a); allSmall.set(b);
            int d = initDeg[a] + initDeg[b];
            if (2 < minCnt || (2 == minCnt && d > minDeg)) {
                minCnt = 2; minDeg = d;
                minMask.clear(); minMask.set(a); minMask.set(b);
            }
        };

        auto on1Word = [&](int wi, uint64_t bits) -> bool {
            int c = __builtin_popcountll(bits);
            if (c == 1) return on1((wi << 6) + __builtin_ctzll(bits));
            if (c == 2) {
                int a = (wi << 6) + __builtin_ctzll(bits);
                int b = (wi << 6) + __builtin_ctzll(bits & (bits - 1));
                on2(a, b);
            } else if (c < minBigCnt) {
                minBigCnt = c;
                if constexpr (W > 1) minBigMask.clear();
                minBigMask.w[wi] = bits;
                if (c < minCnt) { minCnt = c; minDeg = 0; minMask = minBigMask; }
            }
            return false;
        };

        int i = 0;
        for (; i < nAct; ++i) {
            uint8_t s = act[i];
            if constexpr (W == 1) {
                uint64_t bits = cand.w[0] & sMask[s].w[0];
                if (!bits) continue;
                next[avail++] = s;
                if (on1Word(0, bits)) break;
            } else if (sWord[s] != 255) {
                int wi = sWord[s];
                uint64_t bits = cand.w[wi] & sBits[s];
                if (!bits) continue;
                next[avail++] = s;
                if (on1Word(wi, bits)) break;
            } else {
                BS<W> m = cand & sMask[s];
                int c = m.popcount();
                if (!c) continue;
                next[avail++] = s;
                if (c == 1) { if (on1(m.firstBit())) break; }
                else if (c == 2) {
                    int a = m.firstBit();
                    BS<W> m2 = m; m2.reset(a);
                    on2(a, m2.firstBit());
                } else if (c < minBigCnt) {
                    minBigCnt = c; minBigMask = m;
                    if (c < minCnt) { minCnt = c; minDeg = 0; minMask = m; }
                }
            }
        }

        if (specialU >= 0) {
            for (int j = i + 1; j < nAct; ++j) next[avail++] = act[j];
            ar.avail = avail;
            if constexpr (Enum) { cur[cnt++] = pos[specialU]; cand.reset(specialU); }
            else { ++cnt; cand.andEq(nonAdj[specialU]); }
            ar.status = 1; return;
        }
        if constexpr (Enum && IsRow) {
            if (isoEU >= 0 && nGroups < 20) {
                ar.avail = avail;
                gOpts[nGroups][0] = pos[isoEU]; gOpts[nGroups][1] = pos[isoEV];
                ++nGroups; cand.reset(isoEU); cand.reset(isoEV);
                ar.status = 1; return;
            }
        }
        if (avail < need) { ar.status = -1; return; }

        if (avail == need) {
            bool changed = false;
            for (int k = 0; k < nS; ++k) {
                int u = scSU[k];
                if (!cand.test(u)) { ar.status = -1; return; }
                if constexpr (Enum) cur[cnt++] = pos[u]; else ++cnt;
                cand.andEq(nonAdj[u]);
                changed = true;
            }
            if (changed) { ar.avail = avail; ar.status = 1; return; }
            for (int k = 0; k < nP; ++k) {
                int a = scPU[k], b = scPV[k];
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t kill = cand.w[wi] & adj[a].w[wi] & adj[b].w[wi];
                    if (kill) { cand.w[wi] &= ~kill; changed = true; }
                }
            }
            if (changed) { ar.avail = avail; ar.status = 1; return; }
        }

        ar.avail = avail; ar.merged = avail; ar.clq = minMask; ar.clqSz = minCnt; ar.clqDeg = minDeg;
        int nSmall = nP + nS;
        if (nSmall >= 2 && avail - nSmall < need) {
            BS<W> mc{}; int mcs = 1000, mcd = -1;
            int mk = mergeSmallCliques(allSmall, nP, nS, avail - nSmall, need, mc, mcs, mcd);
            if (mk < need) { ar.status = -1; return; }
            if (mk < ar.merged) {
                ar.merged = mk;
                if (mcs <= minBigCnt) { ar.clq = mc; ar.clqSz = mcs; ar.clqDeg = mcd; }
                else { ar.clq = minBigMask; ar.clqSz = minBigCnt; ar.clqDeg = 0; }
            }
        }
        if (ar.merged == need && ar.clqSz == 1) {
            int u = ar.clq.firstBit();
            if constexpr (Enum) cur[cnt++] = pos[u]; else ++cnt;
            cand.andEq(nonAdj[u]);
            ar.status = 1; return;
        }
        ar.status = 0;
    }

    struct BranchPick {
        int status; // -1=prune, 0=branch, 1=forced
        int forcedU, nodeUB, branchUB;
        bool allowSkip;
        BS<W> mask;
    };

    inline BranchPick selectBranch(const BS<W>& cand, int need, const AxisRes& ar, const AxisRes& ac) const {
        bool skipR = (ar.merged > need), skipC = (ac.merged > need);
        int bfR = ar.clqSz + (skipR ? 1 : 0), bfC = ac.clqSz + (skipC ? 1 : 0);
        bool useRow = (bfR < bfC) || (bfR == bfC && (ar.merged < ac.merged || (ar.merged == ac.merged && ar.clqDeg >= ac.clqDeg)));

        BranchPick bp;
        bp.status = 0;
        bp.forcedU = -1;
        bp.mask = useRow ? ar.clq : ac.clq;
        bp.allowSkip = useRow ? skipR : skipC;
        bp.branchUB = useRow ? ar.merged : ac.merged;
        bp.nodeUB = (ar.merged < ac.merged) ? ar.merged : ac.merged;

        if (bp.nodeUB > need && cand.popcount() <= 4 * need) {
            BS<W> ccClq; int ccSz = 1000, ccDeg = -1;
            int ck = cliqueCoverStep(cand, bp.nodeUB, ccClq, ccSz, ccDeg);
            if (ck < need) { bp.status = -1; return bp; }
            if (ck <= bp.nodeUB) {
                bp.nodeUB = ck;
                if (ck == need && ccSz == 1) {
                    bp.status = 1;
                    bp.forcedU = ccClq.firstBit();
                    return bp;
                }
                bool skipCC = (ck > need);
                int bfCC = ccSz + (skipCC ? 1 : 0);
                int curBf = useRow ? bfR : bfC;
                int curDeg = useRow ? ar.clqDeg : ac.clqDeg;
                if (bfCC < curBf || (bfCC == curBf && (ck < bp.branchUB || (ck == bp.branchUB && ccDeg > curDeg)))) {
                    bp.mask = ccClq;
                    bp.allowSkip = skipCC;
                    bp.branchUB = ck;
                }
            }
        }
        return bp;
    }

    void findOpt(int curCnt, BS<W> cand, const uint8_t* actR, int nActR, const uint8_t* actC, int nActC) {
        uint8_t nextR[kMaxSeg], nextC[kMaxSeg];
        AxisRes ar, ac;
        int dummyG = 0;
        while (true) {
            if (bestCnt >= initUB) return;
            if (cand.empty()) { if (curCnt > bestCnt) bestCnt = curCnt; return; }
            const int need = bestCnt - curCnt + 1;
            if (nActR < need || nActC < need) return;

            evalAxis<true, false>(cand, curCnt, dummyG, need, actR, nActR, nextR, ar);
            if (ar.status < 0) return;
            actR = nextR; nActR = ar.avail;
            if (ar.status > 0) continue;

            evalAxis<false, false>(cand, curCnt, dummyG, need, actC, nActC, nextC, ac);
            if (ac.status < 0) return;
            actC = nextC; nActC = ac.avail;
            if (ac.status > 0) continue;

            BranchPick bp = selectBranch(cand, need, ar, ac);
            if (bp.status < 0) return;
            if (bp.status > 0) { ++curCnt; cand.andEq(nonAdj[bp.forcedU]); continue; }

            for (int wi = 0; wi < W; ++wi) {
                uint64_t m = bp.mask.w[wi];
                while (m) {
                    int u = (wi << 6) + __builtin_ctzll(m); m &= m - 1;
                    findOpt(curCnt + 1, cand & nonAdj[u], nextR, nActR, nextC, nActC);
                    if (bestCnt >= initUB || curCnt + bp.nodeUB <= bestCnt) return;
                }
            }
            if (bp.allowSkip && (curCnt + bp.branchUB - 1 > bestCnt)) {
                findOpt(curCnt, cand.andNot(bp.mask), nextR, nActR, nextC, nActC);
            }
            return;
        }
    }

    inline void emitWithGroups(int fixedCnt, int nGroups) {
        if (nGroups == 0) {
            uint8_t* dst = outBuf->alloc(static_cast<size_t>(fixedCnt));
            for (int i = 0; i < fixedCnt; ++i) dst[i] = cur[i];
            ++solCount;
            return;
        }
        int totalQ = fixedCnt + nGroups;
        size_t prod = static_cast<size_t>(1) << nGroups;
        uint8_t* dst = outBuf->alloc(prod * static_cast<size_t>(totalQ));
        for (size_t s = 0; s < prod; ++s, dst += totalQ) {
            for (int i = 0; i < fixedCnt; ++i) dst[i] = cur[i];
            for (int g = 0; g < nGroups; ++g) dst[fixedCnt + g] = gOpts[g][(s >> g) & 1u];
        }
        solCount += static_cast<int>(prod);
    }

    void enumOpt(int fixedCnt, int nGroups, BS<W> cand,
                 const uint8_t* actR, int nActR, const uint8_t* actC, int nActC) {
        uint8_t nextR[kMaxSeg], nextC[kMaxSeg];
        AxisRes ar, ac;
        while (true) {
            const int need = bestCnt - fixedCnt - nGroups;
            if (need == 0) { emitWithGroups(fixedCnt, nGroups); return; }
            if (cand.empty()) return;

            if (need == 1) {
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m = cand.w[wi];
                    while (m) {
                        int u = (wi << 6) + __builtin_ctzll(m); m &= m - 1;
                        cur[fixedCnt] = pos[u];
                        emitWithGroups(fixedCnt + 1, nGroups);
                    }
                }
                return;
            }
            if (need == 2) {
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m = cand.w[wi];
                    while (m) {
                        int u = (wi << 6) + __builtin_ctzll(m); m &= m - 1;
                        BS<W> rem;
                        for (int k = 0; k < W; ++k) rem.w[k] = cand.w[k] & nonAdj[u].w[k] & suffixMask[u].w[k];
                        if (rem.empty()) continue;
                        cur[fixedCnt] = pos[u];
                        for (int wj = wi; wj < W; ++wj) {
                            uint64_t m2 = rem.w[wj];
                            while (m2) {
                                int v = (wj << 6) + __builtin_ctzll(m2); m2 &= m2 - 1;
                                cur[fixedCnt + 1] = pos[v];
                                emitWithGroups(fixedCnt + 2, nGroups);
                            }
                        }
                    }
                }
                return;
            }
            if (need == 3 && cand.popcount() <= 13) {
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m1 = cand.w[wi];
                    while (m1) {
                        int u = (wi << 6) + __builtin_ctzll(m1); m1 &= m1 - 1;
                        BS<W> r2;
                        for (int k = 0; k < W; ++k) r2.w[k] = cand.w[k] & nonAdj[u].w[k] & suffixMask[u].w[k];
                        if (r2.empty()) continue;
                        cur[fixedCnt] = pos[u];
                        for (int wj = wi; wj < W; ++wj) {
                            uint64_t m2 = r2.w[wj];
                            while (m2) {
                                int v = (wj << 6) + __builtin_ctzll(m2); m2 &= m2 - 1;
                                BS<W> r3;
                                for (int k = 0; k < W; ++k) r3.w[k] = r2.w[k] & nonAdj[v].w[k] & suffixMask[v].w[k];
                                if (r3.empty()) continue;
                                cur[fixedCnt + 1] = pos[v];
                                for (int wk = wj; wk < W; ++wk) {
                                    uint64_t m3 = r3.w[wk];
                                    while (m3) {
                                        int w = (wk << 6) + __builtin_ctzll(m3); m3 &= m3 - 1;
                                        cur[fixedCnt + 2] = pos[w];
                                        emitWithGroups(fixedCnt + 3, nGroups);
                                    }
                                }
                            }
                        }
                    }
                }
                return;
            }
            if (nActR < need || nActC < need) return;

            evalAxis<true, true>(cand, fixedCnt, nGroups, need, actR, nActR, nextR, ar);
            if (ar.status < 0) return;
            actR = nextR; nActR = ar.avail;
            if (ar.status > 0) continue;

            evalAxis<false, true>(cand, fixedCnt, nGroups, need, actC, nActC, nextC, ac);
            if (ac.status < 0) return;
            actC = nextC; nActC = ac.avail;
            if (ac.status > 0) continue;

            BranchPick bp = selectBranch(cand, need, ar, ac);
            if (bp.status < 0) return;
            if (bp.status > 0) {
                cur[fixedCnt++] = pos[bp.forcedU];
                cand.andEq(nonAdj[bp.forcedU]);
                continue;
            }

            for (int wi = 0; wi < W; ++wi) {
                uint64_t m = bp.mask.w[wi];
                while (m) {
                    int u = (wi << 6) + __builtin_ctzll(m); m &= m - 1;
                    cur[fixedCnt] = pos[u];
                    enumOpt(fixedCnt + 1, nGroups, cand & nonAdj[u], nextR, nActR, nextC, nActC);
                }
            }
            if (bp.allowSkip) {
                enumOpt(fixedCnt, nGroups, cand.andNot(bp.mask), nextR, nActR, nextC, nActC);
            }
            return;
        }
    }

    CompResult solve(StagingBuf& buf) {
        outBuf = &buf;
        int ub1 = numR < numC ? numR : numC;
        int ub2 = numD1 < numD2 ? numD1 : numD2;
        initUB = ub1 < ub2 ? ub1 : ub2;
        bestCnt = greedyLB();

        uint8_t actR[kMaxSeg], actC[kMaxSeg];
        for (int i = 0; i < numR; ++i) actR[i] = static_cast<uint8_t>(i);
        for (int i = 0; i < numC; ++i) actC[i] = static_cast<uint8_t>(i);

        if (bestCnt < initUB) findOpt(0, allMask, actR, numR, actC, numC);
        size_t offset = buf.used;
        solCount = 0;
        enumOpt(0, 0, allMask, actR, numR, actC, numC);
        return {bestCnt, solCount, offset};
    }
};

template <int W>
__attribute__((noinline)) CompResult dispatchComp(StagingBuf& buf, const uint8_t* verts, int K,
                                                  const uint8_t* allPos,
                                                  const uint8_t gSeg[4][kMaxCells], const int gNum[4]) {
    CompSolver<W> cs;
    uint8_t rawPos[64 * W], rawSeg[4][64 * W];
    int16_t map[4][kMaxCells];
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < gNum[k]; ++i) map[k][i] = -1;
    int nSeg[4] = {};
    for (int i = 0; i < K; ++i) {
        int v = verts[i];
        rawPos[i] = allPos[v];
        for (int k = 0; k < 4; ++k) {
            int s = gSeg[k][v];
            if (map[k][s] < 0) map[k][s] = static_cast<int16_t>(nSeg[k]++);
            rawSeg[k][i] = static_cast<uint8_t>(map[k][s]);
        }
    }
    cs.init(K, rawPos, rawSeg, nSeg);
    return cs.solve(buf);
}

CompResult dispatchAny(StagingBuf& buf, const uint8_t* verts, int K,
                       const uint8_t* allPos, const uint8_t gSeg[4][kMaxCells], const int gNum[4]) {
    if (K <= 64) return dispatchComp<1>(buf, verts, K, allPos, gSeg, gNum);
    if (K <= 128) return dispatchComp<2>(buf, verts, K, allPos, gSeg, gNum);
    return dispatchComp<3>(buf, verts, K, allPos, gSeg, gNum);
}

} // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
    if (n <= 0 || n > kMaxN || static_cast<int>(grid.size()) != n) return {};
    int totalWalls = 0;
    for (int r = 0; r < n; ++r) {
        if (static_cast<int>(grid[r].size()) != n) return {};
        for (int c = 0; c < n; ++c) {
            if (grid[r][c] == 'W') ++totalWalls;
            else if (grid[r][c] != '.') return {};
        }
    }
    if (totalWalls == n * n) {
        std::vector<std::vector<std::pair<int, int>>> sols(1);
        emitSnapshots(sols);
        return sols;
    }
    if (totalWalls == 0 && n >= 4) return solveD4<false>(n, nullptr);

    const int dr[4] = {0, -1, -1, -1};
    const int dc[4] = {-1, 0, -1, 1};
    uint8_t id[4][kMaxN][kMaxN];
    int num[4] = {};
    uint8_t allPos[kMaxCells], gSeg[4][kMaxCells], par[kMaxCells];
    int16_t first[4][kMaxCells];
    uint32_t rowAllow[kMaxN] = {}, colAllow[kMaxN] = {}, seenD1 = 0, seenD2 = 0;
    int V = 0;

    auto find = [&](int x) {
        while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; }
        return x;
    };
    auto unite = [&](int a, int b) {
        a = find(a); b = find(b);
        if (a != b) par[a] = static_cast<uint8_t>(b);
    };

    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (grid[r][c] == '.') {
                rowAllow[r] |= 1u << c;
                colAllow[c] |= 1u << r;
                seenD1 |= 1u << (r - c + n - 1);
                seenD2 |= 1u << (r + c);
                allPos[V] = static_cast<uint8_t>((r << 4) | c);
                par[V] = static_cast<uint8_t>(V);
                for (int k = 0; k < 4; ++k) {
                    int pr = r + dr[k], pc = c + dc[k];
                    uint8_t s;
                    if (pr >= 0 && pc >= 0 && pc < n && grid[pr][pc] == '.') {
                        s = id[k][pr][pc];
                        unite(V, first[k][s]);
                    } else {
                        s = static_cast<uint8_t>(num[k]++);
                        first[k][s] = static_cast<int16_t>(V);
                    }
                    id[k][r][c] = s;
                    gSeg[k][V] = s;
                }
                ++V;
            }

    if (n >= 4) {
        bool allR = true, allC = true;
        for (int i = 0; i < n; ++i) {
            if (!rowAllow[i]) allR = false;
            if (!colAllow[i]) allC = false;
        }
        if (allR && allC && num[0] == n && num[1] == n &&
            num[2] == __builtin_popcount(seenD1) && num[3] == __builtin_popcount(seenD2)) {
            auto fast = solveD4<true>(n, rowAllow);
            if (!fast.empty()) return fast;
        } else if ((allR && num[0] == n) || (allC && num[1] == n)) {
            bool useCol = !(allR && num[0] == n);
            auto fast = solveBitmaskAxis(n, useCol ? colAllow : rowAllow, useCol);
            if (!fast.empty()) return fast;
        }
    }

    int16_t head[kMaxCells], nextV[kMaxCells];
    uint16_t compSize[kMaxCells] = {};
    for (int i = 0; i < V; ++i) head[i] = -1;
    for (int i = V - 1; i >= 0; --i) {
        int r = find(i);
        nextV[i] = head[r];
        head[r] = static_cast<int16_t>(i);
        ++compSize[r];
    }

    StagingBuf buf;
    CompResult results[kMaxCells];
    uint8_t forced[kMaxCells], verts[kMaxCells];
    int nForced = 0, nonTrivCount = 0;
    int totalQueens = 0;
    size_t totalSols = 1;

    for (int r = 0; r < V; ++r) {
        if (compSize[r] == 0) continue;
        if (compSize[r] == 1) {
            forced[nForced++] = allPos[head[r]];
            continue;
        }
        int K = 0;
        for (int v = head[r]; v >= 0; v = nextV[v]) verts[K++] = static_cast<uint8_t>(v);
        results[nonTrivCount] = dispatchAny(buf, verts, K, allPos, gSeg, num);
        totalQueens += results[nonTrivCount].bestCnt;
        totalSols *= static_cast<size_t>(results[nonTrivCount].solCount);
        ++nonTrivCount;
    }
    totalQueens += nForced;

    std::vector<std::vector<std::pair<int, int>>> sols;
    sols.reserve(totalSols);
    int idx[kMaxCells] = {};
    for (size_t s = 0; s < totalSols; ++s) {
        sols.emplace_back();
        auto& v = sols.back();
        v.reserve(static_cast<size_t>(totalQueens));
        for (int j = 0; j < nForced; ++j) v.emplace_back(forced[j] >> 4, forced[j] & 15);
        for (int c = 0; c < nonTrivCount; ++c) {
            const auto& res = results[c];
            const uint8_t* src = buf.ptr + res.bufOffset + static_cast<size_t>(idx[c]) * static_cast<size_t>(res.bestCnt);
            for (int j = 0; j < res.bestCnt; ++j) v.emplace_back(src[j] >> 4, src[j] & 15);
        }
        for (int c = nonTrivCount - 1; c >= 0 && ++idx[c] == results[c].solCount; --c) idx[c] = 0;
    }
    buf.releaseOverflow();
    emitSnapshots(sols);
    return sols;
}
