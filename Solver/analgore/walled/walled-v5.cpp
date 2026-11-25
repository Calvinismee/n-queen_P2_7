#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kMaxN = 16;
constexpr int kMaxCells = 256;
constexpr size_t kStaticBufBytes = 524288;

uint8_t g_staticBuf[kStaticBufBytes];
std::vector<uint8_t> g_overflowBuf;
uint8_t* g_bufPtr = g_staticBuf;
size_t g_bufCap = kStaticBufBytes;
size_t g_bufUsed = 0;

inline void resetBuf() {
    g_overflowBuf.clear();
    g_bufPtr = g_staticBuf;
    g_bufCap = kStaticBufBytes;
    g_bufUsed = 0;
}

inline void releaseOverflow() {
    if (!g_overflowBuf.empty()) {
        std::vector<uint8_t>().swap(g_overflowBuf);
    }
    g_bufPtr = g_staticBuf;
    g_bufCap = kStaticBufBytes;
    g_bufUsed = 0;
}

inline uint8_t* allocBuf(size_t bytes) {
    if (g_bufUsed + bytes > g_bufCap) {
        size_t newCap = g_bufCap * 2;
        while (newCap < g_bufUsed + bytes) newCap *= 2;
        if (g_bufPtr == g_staticBuf) {
            g_overflowBuf.resize(newCap);
            for (size_t i = 0; i < g_bufUsed; ++i) g_overflowBuf[i] = g_staticBuf[i];
        } else {
            g_overflowBuf.resize(newCap);
        }
        g_bufPtr = g_overflowBuf.data();
        g_bufCap = newCap;
    }
    uint8_t* p = g_bufPtr + g_bufUsed;
    g_bufUsed += bytes;
    return p;
}

inline void emitOrbitD4(int n, const uint8_t* cur, bool check, int& solCount) {
    uint8_t orb[8][kMaxN];
    for (int i = 0; i < n; ++i) orb[0][i] = cur[i];
    for (int k = 1; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k][orb[k - 1][i]] = static_cast<uint8_t>(n - 1 - i);
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i < n; ++i) orb[k + 4][i] = static_cast<uint8_t>(n - 1 - orb[k][i]);

    if (!check) {
        uint8_t* dst = allocBuf(static_cast<size_t>(8 * n));
        for (int k = 0; k < 8; ++k) {
            for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
            dst += n;
        }
        solCount += 8;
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
            uint8_t* dst = allocBuf(static_cast<size_t>(n));
            for (int i = 0; i < n; ++i) dst[i] = orb[k][i];
            ++solCount;
        }
    }
}

void dfsCornerD4(int r, int n, int c1, uint32_t mask, uint32_t cols, uint32_t d1, uint32_t d2,
                 uint8_t* cur, int& solCount) {
    if (r == n) { emitOrbitD4(n, cur, false, solCount); return; }
    uint32_t safe = (~(cols | d1 | d2)) & mask;
    if (r < c1) safe &= ~2u;
    while (safe) {
        uint32_t bit = safe & -safe;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsCornerD4(r + 1, n, c1, mask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, solCount);
        safe &= safe - 1;
    }
}

void dfsSideD4(int r, int n, int c0, uint32_t mask, uint32_t sideMask, uint32_t botMask,
               uint32_t cols, uint32_t d1, uint32_t d2, uint8_t* cur, int& solCount) {
    if (r == n) { emitOrbitD4(n, cur, true, solCount); return; }
    uint32_t rowMask = (r == n - 1) ? botMask : ((r < c0 || r > n - 1 - c0) ? sideMask : mask);
    uint32_t safe = (~(cols | d1 | d2)) & rowMask;
    while (safe) {
        uint32_t bit = safe & -safe;
        cur[r] = static_cast<uint8_t>(__builtin_ctz(bit));
        dfsSideD4(r + 1, n, c0, mask, sideMask, botMask, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cur, solCount);
        safe &= safe - 1;
    }
}

std::vector<std::vector<std::pair<int, int>>> solveEmptyD4(int n) {
    resetBuf();
    int solCount = 0;
    const uint32_t mask = (1u << n) - 1u;
    const uint32_t sideMask = mask & ~(1u | (1u << (n - 1)));
    uint8_t cur[kMaxN];

    cur[0] = 0;
    for (int c1 = 2; c1 < n; ++c1) {
        cur[1] = static_cast<uint8_t>(c1);
        uint32_t b1 = 1u << c1;
        dfsCornerD4(2, n, c1, mask, 1u | b1, (2u | b1) << 1, b1 >> 1, cur, solCount);
    }

    for (int c0 = 1; c0 <= (n - 2) / 2; ++c0) {
        cur[0] = static_cast<uint8_t>(c0);
        uint32_t b0 = 1u << c0;
        uint32_t botMask = ((1u << (n - 2 * c0)) - 1u) << c0;
        dfsSideD4(1, n, c0, mask, sideMask, botMask, b0, b0 << 1, b0 >> 1, cur, solCount);
    }

    std::vector<std::vector<std::pair<int, int>>> sols;
    sols.reserve(static_cast<size_t>(solCount));
    for (int i = 0; i < solCount; ++i) {
        const uint8_t* src = g_bufPtr + static_cast<size_t>(i) * n;
        sols.emplace_back();
        auto& v = sols.back();
        v.reserve(static_cast<size_t>(n));
        for (int r = 0; r < n; ++r) v.emplace_back(r, static_cast<int>(src[r]));
    }
    releaseOverflow();

    for (size_t i = 0; i < sols.size(); ++i)
        NQ_SNAPSHOT(sols[i], "solusi " + std::to_string(i + 1));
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
    int K = 0;
    int numR = 0, numC = 0, numD1 = 0, numD2 = 0;
    uint8_t pos[kMaxV];
    uint8_t uRow[kMaxV], uCol[kMaxV], uD1[kMaxV], uD2[kMaxV];
    uint8_t initDeg[kMaxV];
    BS<W> adj[kMaxV];
    BS<W> nonAdj[kMaxV];
    BS<W> rMask[kMaxV];
    BS<W> cMask[kMaxV];
    BS<W> suffixMask[kMaxV];

    uint8_t rWord[kMaxV];
    uint64_t rBits[kMaxV];

    uint8_t scPU[kMaxV], scPV[kMaxV], scSU[kMaxV];
    BS<W> scMem[kMaxV], scAdj[kMaxV];
    uint8_t scSz[kMaxV];
    int scDeg[kMaxV];

    int bestCnt = 0;
    int initUB = 0;
    int solCount = 0;
    uint8_t cur[kMaxV];
    uint8_t gOpts[kMaxV][2];

    void init(int k, const uint8_t* rawPos,
              const uint8_t* rawR, const uint8_t* rawC,
              const uint8_t* rawD1, const uint8_t* rawD2,
              int nR, int nC, int nD1, int nD2) {
        K = k; numR = nR; numC = nC; numD1 = nD1; numD2 = nD2;
        for (int i = 0; i < numR; ++i) rMask[i].clear();
        for (int i = 0; i < numC; ++i) cMask[i].clear();
        BS<W> d1M[kMaxV], d2M[kMaxV];
        for (int i = 0; i < numD1; ++i) d1M[i].clear();
        for (int i = 0; i < numD2; ++i) d2M[i].clear();

        BS<W> all;
        all.clear();
        for (int i = 0; i < K; ++i) {
            pos[i] = rawPos[i];
            uRow[i] = rawR[i];
            uCol[i] = rawC[i];
            uD1[i] = rawD1[i];
            uD2[i] = rawD2[i];
            rMask[uRow[i]].set(i);
            cMask[uCol[i]].set(i);
            d1M[uD1[i]].set(i);
            d2M[uD2[i]].set(i);
            all.set(i);
        }
        for (int s = 0; s < numR; ++s) {
            int nz = 0, wIdx = 0;
            for (int wi = 0; wi < W; ++wi)
                if (rMask[s].w[wi]) { ++nz; wIdx = wi; }
            if (nz == 1) {
                rWord[s] = static_cast<uint8_t>(wIdx);
                rBits[s] = rMask[s].w[wIdx];
            } else {
                rWord[s] = 255;
                rBits[s] = 0;
            }
        }
        for (int i = 0; i < K; ++i) {
            BS<W> a;
            for (int wi = 0; wi < W; ++wi)
                a.w[wi] = rMask[uRow[i]].w[wi] | cMask[uCol[i]].w[wi] |
                          d1M[uD1[i]].w[wi] | d2M[uD2[i]].w[wi];
            a.reset(i);
            adj[i] = a;
            initDeg[i] = static_cast<uint8_t>(a.popcount());
            nonAdj[i] = all.andNot(a);
            nonAdj[i].reset(i);
        }
        BS<W> suf;
        suf.clear();
        for (int i = K - 1; i >= 0; --i) {
            suffixMask[i] = suf;
            suf.set(i);
        }
    }

    int greedyLB() const {
        BS<W> all;
        all.clear();
        for (int i = 0; i < K; ++i) all.set(i);
        int best = 0;
        for (int mode = 0; mode < 3; ++mode) {
            BS<W> cand = all, sol;
            sol.clear();
            int cnt = 0;
            while (!cand.empty()) {
                int bestU = -1, bestScore = 100000;
                if (mode == 0) {
                    for (int wi = 0; wi < W; ++wi) {
                        uint64_t m = cand.w[wi];
                        while (m) {
                            int u = (wi << 6) + __builtin_ctzll(m);
                            m &= m - 1;
                            int d = (adj[u] & cand).popcount();
                            if (d < bestScore) { bestScore = d; bestU = u; if (d == 0) break; }
                        }
                        if (bestScore == 0) break;
                    }
                } else {
                    const BS<W>* masks = (mode == 1) ? rMask : cMask;
                    int numS = (mode == 1) ? numR : numC;
                    int minSegOpt = 1000;
                    BS<W> bestSeg{};
                    for (int s = 0; s < numS; ++s) {
                        BS<W> m = cand & masks[s];
                        int c = m.popcount();
                        if (c > 0 && c < minSegOpt) { minSegOpt = c; bestSeg = m; if (c == 1) break; }
                    }
                    for (int wi = 0; wi < W; ++wi) {
                        uint64_t m = bestSeg.w[wi];
                        while (m) {
                            int u = (wi << 6) + __builtin_ctzll(m);
                            m &= m - 1;
                            int d = (adj[u] & cand).popcount();
                            if (d < bestScore) { bestScore = d; bestU = u; }
                        }
                    }
                }
                sol.set(bestU);
                ++cnt;
                cand.andEq(nonAdj[bestU]);
            }
            bool imp = true;
            while (imp) {
                imp = false;
                BS<W> oneHit[kMaxV];
                for (int i = 0; i < K; ++i) oneHit[i].clear();
                BS<W> outside = all.andNot(sol);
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
                                    sol.reset(u);
                                    sol.set(a);
                                    sol.set(pr.firstBit());
                                    ++cnt;
                                    imp = true;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (cnt > best) best = cnt;
        }
        return best;
    }

    inline int mergeSmallCliques(const BS<W>& allSmall, int nP, int nS,
                                 int bigCnt, int need,
                                 BS<W>& bestClq, int& bestClqSz, int& bestClqDeg) {
        int openK = 0;
        int closedK = 0;
        bestClqSz = 1000;
        bestClqDeg = -1;

        for (int i = 0; i < nP; ++i) {
            int a = scPU[i], b = scPV[i];
            int d = initDeg[a] + initDeg[b];
            bool merged = false;
            for (int j = 0; j < openK; ++j) {
                if (scAdj[j].test(a) && scAdj[j].test(b)) {
                    scMem[j].set(a);
                    scMem[j].set(b);
                    scAdj[j].andEq(adj[a]);
                    scAdj[j].andEq(adj[b]);
                    scSz[j] += 2;
                    scDeg[j] += d;
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                BS<W> ca = (adj[a] & adj[b]) & allSmall;
                if (ca.empty()) {
                    ++closedK;
                    if (2 < bestClqSz || (2 == bestClqSz && d > bestClqDeg)) {
                        bestClqSz = 2;
                        bestClqDeg = d;
                        bestClq.clear();
                        bestClq.set(a);
                        bestClq.set(b);
                    }
                } else {
                    scMem[openK].clear();
                    scMem[openK].set(a);
                    scMem[openK].set(b);
                    scAdj[openK] = ca;
                    scSz[openK] = 2;
                    scDeg[openK] = d;
                    ++openK;
                }
            }
        }

        for (int i = 0; i < nS; ++i) {
            int u = scSU[i];
            int d = initDeg[u];
            bool merged = false;
            for (int j = 0; j < openK; ++j) {
                if (scAdj[j].test(u)) {
                    scMem[j].set(u);
                    scAdj[j].andEq(adj[u]);
                    ++scSz[j];
                    scDeg[j] += d;
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                BS<W> ca = adj[u] & allSmall;
                if (ca.empty()) {
                    ++closedK;
                    if (1 < bestClqSz || (1 == bestClqSz && d > bestClqDeg)) {
                        bestClqSz = 1;
                        bestClqDeg = d;
                        bestClq.clear();
                        bestClq.set(u);
                    }
                } else {
                    scMem[openK].clear();
                    scMem[openK].set(u);
                    scAdj[openK] = ca;
                    scSz[openK] = 1;
                    scDeg[openK] = d;
                    ++openK;
                }
            }
        }

        int totalK = bigCnt + closedK + openK;
        if (totalK < need) return totalK;

        for (int j = 0; j < openK; ++j) {
            if (scSz[j] < bestClqSz || (scSz[j] == bestClqSz && scDeg[j] > bestClqDeg)) {
                bestClqSz = scSz[j];
                bestClqDeg = scDeg[j];
                bestClq = scMem[j];
            }
        }
        return totalK;
    }

    void findOpt(int curCnt, BS<W> cand, const uint8_t* actR, int nActR, const uint8_t* actC, int nActC) {
        uint8_t nextR[kMaxV];
        uint8_t nextC[kMaxV];
        while (true) {
            if (bestCnt >= initUB) return;
            if (cand.empty()) {
                if (curCnt > bestCnt) bestCnt = curCnt;
                return;
            }
            const int need = bestCnt - curCnt + 1;
            if (nActR < need || nActC < need) return;

            int nPR = 0, nSR = 0;
            BS<W> allSmallR;
            allSmallR.clear();
            int availR = 0, minRCnt = 1000, minRDeg = -1, minBigRCnt = 1000;
            BS<W> minRMask{}, minBigRMask{};
            int forcedU = -1;

            for (int i = 0; i < nActR; ++i) {
                uint8_t s = actR[i];
                if (rWord[s] != 255) {
                    uint64_t bits = cand.w[rWord[s]] & rBits[s];
                    if (!bits) continue;
                    int c = __builtin_popcountll(bits);
                    nextR[availR++] = s;
                    if (c == 1) {
                        int u = (rWord[s] << 6) + __builtin_ctzll(bits);
                        BS<W> nu = adj[u] & cand;
                        if (nu.popcount() <= 1 || nu.isSubsetOf(cMask[uCol[u]])) { forcedU = u; break; }
                        scSU[nSR++] = static_cast<uint8_t>(u);
                        allSmallR.w[rWord[s]] |= bits;
                        int d = initDeg[u];
                        if (1 < minRCnt || (1 == minRCnt && d > minRDeg)) {
                            minRCnt = 1; minRDeg = d; minRMask.clear(); minRMask.w[rWord[s]] = bits;
                        }
                    } else if (c == 2) {
                        int a = (rWord[s] << 6) + __builtin_ctzll(bits);
                        int b = (rWord[s] << 6) + __builtin_ctzll(bits & (bits - 1));
                        scPU[nPR] = static_cast<uint8_t>(a);
                        scPV[nPR++] = static_cast<uint8_t>(b);
                        allSmallR.w[rWord[s]] |= bits;
                        int d = initDeg[a] + initDeg[b];
                        if (2 < minRCnt || (2 == minRCnt && d > minRDeg)) {
                            minRCnt = 2; minRDeg = d; minRMask.clear(); minRMask.w[rWord[s]] = bits;
                        }
                    } else if (c < minBigRCnt) {
                        minBigRCnt = c;
                        minBigRMask.clear();
                        minBigRMask.w[rWord[s]] = bits;
                        if (c < minRCnt) { minRCnt = c; minRDeg = 0; minRMask = minBigRMask; }
                    }
                } else {
                    BS<W> m = cand & rMask[s];
                    int c = m.popcount();
                    if (!c) continue;
                    nextR[availR++] = s;
                    if (c == 1) {
                        int u = m.firstBit();
                        BS<W> nu = adj[u] & cand;
                        if (nu.popcount() <= 1 || nu.isSubsetOf(cMask[uCol[u]])) { forcedU = u; break; }
                        scSU[nSR++] = static_cast<uint8_t>(u);
                        allSmallR.set(u);
                        int d = initDeg[u];
                        if (1 < minRCnt || (1 == minRCnt && d > minRDeg)) { minRCnt = 1; minRDeg = d; minRMask = m; }
                    } else if (c == 2) {
                        int a = m.firstBit();
                        BS<W> m2 = m;
                        m2.reset(a);
                        int b = m2.firstBit();
                        scPU[nPR] = static_cast<uint8_t>(a);
                        scPV[nPR++] = static_cast<uint8_t>(b);
                        allSmallR.orEq(m);
                        int d = initDeg[a] + initDeg[b];
                        if (2 < minRCnt || (2 == minRCnt && d > minRDeg)) { minRCnt = 2; minRDeg = d; minRMask = m; }
                    } else if (c < minBigRCnt) {
                        minBigRCnt = c;
                        minBigRMask = m;
                        if (c < minRCnt) { minRCnt = c; minRDeg = 0; minRMask = m; }
                    }
                }
            }
            if (forcedU >= 0) {
                ++curCnt;
                cand.andEq(nonAdj[forcedU]);
                continue;
            }
            if (availR < need) return;

            int mergedR = availR;
            BS<W> bestRClq = minRMask;
            int bestRClqSz = minRCnt;
            int bestRClqDeg = minRDeg;
            int nSmallR = nPR + nSR;
            if (nSmallR >= 2 && availR - nSmallR < need) {
                BS<W> mc{};
                int mcs = 1000, mcd = -1;
                int mk = mergeSmallCliques(allSmallR, nPR, nSR, availR - nSmallR, need, mc, mcs, mcd);
                if (mk < need) return;
                if (mk < mergedR) {
                    mergedR = mk;
                    if (mcs <= minBigRCnt) { bestRClq = mc; bestRClqSz = mcs; bestRClqDeg = mcd; }
                    else { bestRClq = minBigRMask; bestRClqSz = minBigRCnt; bestRClqDeg = 0; }
                }
            }
            if (mergedR == need && bestRClqSz == 1) {
                int u = bestRClq.firstBit();
                ++curCnt;
                cand.andEq(nonAdj[u]);
                continue;
            }

            int nPC = 0, nSC = 0;
            BS<W> allSmallC;
            allSmallC.clear();
            int availC = 0, minCCnt = 1000, minCDeg = -1, minBigCCnt = 1000;
            BS<W> minCMask{}, minBigCMask{};

            for (int i = 0; i < nActC; ++i) {
                uint8_t s = actC[i];
                BS<W> m = cand & cMask[s];
                int c = m.popcount();
                if (!c) continue;
                nextC[availC++] = s;
                if (c == 1) {
                    int u = m.firstBit();
                    BS<W> nu = adj[u] & cand;
                    if (nu.popcount() <= 1 || nu.isSubsetOf(rMask[uRow[u]])) { forcedU = u; break; }
                    scSU[nSC++] = static_cast<uint8_t>(u);
                    allSmallC.set(u);
                    int d = initDeg[u];
                    if (1 < minCCnt || (1 == minCCnt && d > minCDeg)) { minCCnt = 1; minCDeg = d; minCMask = m; }
                } else if (c == 2) {
                    int a = m.firstBit();
                    BS<W> m2 = m;
                    m2.reset(a);
                    int b = m2.firstBit();
                    scPU[nPC] = static_cast<uint8_t>(a);
                    scPV[nPC++] = static_cast<uint8_t>(b);
                    allSmallC.orEq(m);
                    int d = initDeg[a] + initDeg[b];
                    if (2 < minCCnt || (2 == minCCnt && d > minCDeg)) { minCCnt = 2; minCDeg = d; minCMask = m; }
                } else if (c < minBigCCnt) {
                    minBigCCnt = c;
                    minBigCMask = m;
                    if (c < minCCnt) { minCCnt = c; minCDeg = 0; minCMask = m; }
                }
            }
            if (forcedU >= 0) {
                ++curCnt;
                cand.andEq(nonAdj[forcedU]);
                continue;
            }
            if (availC < need) return;

            int mergedC = availC;
            BS<W> bestCClq = minCMask;
            int bestCClqSz = minCCnt;
            int bestCClqDeg = minCDeg;
            int nSmallC = nPC + nSC;
            if (nSmallC >= 2 && availC - nSmallC < need) {
                BS<W> mc{};
                int mcs = 1000, mcd = -1;
                int mk = mergeSmallCliques(allSmallC, nPC, nSC, availC - nSmallC, need, mc, mcs, mcd);
                if (mk < need) return;
                if (mk < mergedC) {
                    mergedC = mk;
                    if (mcs <= minBigCCnt) { bestCClq = mc; bestCClqSz = mcs; bestCClqDeg = mcd; }
                    else { bestCClq = minBigCMask; bestCClqSz = minBigCCnt; bestCClqDeg = 0; }
                }
            }
            if (mergedC == need && bestCClqSz == 1) {
                int u = bestCClq.firstBit();
                ++curCnt;
                cand.andEq(nonAdj[u]);
                continue;
            }

            bool skipR = (mergedR > need);
            bool skipC = (mergedC > need);
            int bfR = bestRClqSz + (skipR ? 1 : 0);
            int bfC = bestCClqSz + (skipC ? 1 : 0);
            bool useRow = (bfR < bfC) || (bfR == bfC && (mergedR < mergedC || (mergedR == mergedC && bestRClqDeg >= bestCClqDeg)));
            BS<W> branchMask = useRow ? bestRClq : bestCClq;
            bool allowSkip = useRow ? skipR : skipC;
            int branchUB = useRow ? mergedR : mergedC;

            for (int wi = 0; wi < W; ++wi) {
                uint64_t m = branchMask.w[wi];
                while (m) {
                    int u = (wi << 6) + __builtin_ctzll(m);
                    m &= m - 1;
                    findOpt(curCnt + 1, cand & nonAdj[u], nextR, availR, nextC, availC);
                    if (bestCnt >= initUB) return;
                }
            }
            if (allowSkip && (curCnt + branchUB - 1 > bestCnt)) {
                findOpt(curCnt, cand.andNot(branchMask), nextR, availR, nextC, availC);
            }
            return;
        }
    }

    inline void emitWithGroups(int fixedCnt, int nGroups) {
        if (nGroups == 0) {
            uint8_t* dst = allocBuf(static_cast<size_t>(fixedCnt));
            for (int i = 0; i < fixedCnt; ++i) dst[i] = cur[i];
            ++solCount;
            return;
        }
        int totalQ = fixedCnt + nGroups;
        size_t prod = static_cast<size_t>(1) << nGroups;
        uint8_t* dst = allocBuf(prod * static_cast<size_t>(totalQ));
        for (size_t s = 0; s < prod; ++s) {
            for (int i = 0; i < fixedCnt; ++i) dst[i] = cur[i];
            for (int g = 0; g < nGroups; ++g) dst[fixedCnt + g] = gOpts[g][(s >> g) & 1u];
            dst += totalQ;
        }
        solCount += static_cast<int>(prod);
    }

    void enumOpt(int fixedCnt, int nGroups, BS<W> cand,
                 const uint8_t* actR, int nActR, const uint8_t* actC, int nActC) {
        uint8_t nextR[kMaxV];
        uint8_t nextC[kMaxV];
        while (true) {
            const int need = bestCnt - fixedCnt - nGroups;
            if (need == 0) {
                emitWithGroups(fixedCnt, nGroups);
                return;
            }
            if (cand.empty()) return;

            if (need == 1) {
                for (int wi = 0; wi < W; ++wi) {
                    uint64_t m = cand.w[wi];
                    while (m) {
                        int u = (wi << 6) + __builtin_ctzll(m);
                        m &= m - 1;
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
                        int u = (wi << 6) + __builtin_ctzll(m);
                        m &= m - 1;
                        BS<W> rem;
                        for (int k = 0; k < W; ++k) rem.w[k] = cand.w[k] & nonAdj[u].w[k] & suffixMask[u].w[k];
                        if (rem.empty()) continue;
                        cur[fixedCnt] = pos[u];
                        for (int wj = wi; wj < W; ++wj) {
                            uint64_t m2 = rem.w[wj];
                            while (m2) {
                                int v = (wj << 6) + __builtin_ctzll(m2);
                                m2 &= m2 - 1;
                                cur[fixedCnt + 1] = pos[v];
                                emitWithGroups(fixedCnt + 2, nGroups);
                            }
                        }
                    }
                }
                return;
            }
            if (nActR < need || nActC < need) return;

            int nPR = 0, nSR = 0;
            BS<W> allSmallR;
            allSmallR.clear();
            int availR = 0, minRCnt = 1000, minRDeg = -1, minBigRCnt = 1000;
            BS<W> minRMask{}, minBigRMask{};
            int isoU = -1, isoEU = -1, isoEV = -1;

            for (int i = 0; i < nActR; ++i) {
                uint8_t s = actR[i];
                if (rWord[s] != 255) {
                    uint64_t bits = cand.w[rWord[s]] & rBits[s];
                    if (!bits) continue;
                    int c = __builtin_popcountll(bits);
                    nextR[availR++] = s;
                    if (c == 1) {
                        int u = (rWord[s] << 6) + __builtin_ctzll(bits);
                        BS<W> nu = adj[u] & cand;
                        if (nu.empty()) { isoU = u; break; }
                        if (isoEU < 0 && nu.popcount() == 1) {
                            int v = nu.firstBit();
                            if ((adj[v] & cand).popcount() == 1) { isoEU = u; isoEV = v; }
                        }
                        scSU[nSR++] = static_cast<uint8_t>(u);
                        allSmallR.w[rWord[s]] |= bits;
                        int d = initDeg[u];
                        if (1 < minRCnt || (1 == minRCnt && d > minRDeg)) {
                            minRCnt = 1; minRDeg = d; minRMask.clear(); minRMask.w[rWord[s]] = bits;
                        }
                    } else if (c == 2) {
                        int a = (rWord[s] << 6) + __builtin_ctzll(bits);
                        int b = (rWord[s] << 6) + __builtin_ctzll(bits & (bits - 1));
                        scPU[nPR] = static_cast<uint8_t>(a);
                        scPV[nPR++] = static_cast<uint8_t>(b);
                        allSmallR.w[rWord[s]] |= bits;
                        int d = initDeg[a] + initDeg[b];
                        if (2 < minRCnt || (2 == minRCnt && d > minRDeg)) {
                            minRCnt = 2; minRDeg = d; minRMask.clear(); minRMask.w[rWord[s]] = bits;
                        }
                    } else if (c < minBigRCnt) {
                        minBigRCnt = c;
                        minBigRMask.clear();
                        minBigRMask.w[rWord[s]] = bits;
                        if (c < minRCnt) { minRCnt = c; minRDeg = 0; minRMask = minBigRMask; }
                    }
                } else {
                    BS<W> m = cand & rMask[s];
                    int c = m.popcount();
                    if (!c) continue;
                    nextR[availR++] = s;
                    if (c == 1) {
                        int u = m.firstBit();
                        BS<W> nu = adj[u] & cand;
                        if (nu.empty()) { isoU = u; break; }
                        if (isoEU < 0 && nu.popcount() == 1) {
                            int v = nu.firstBit();
                            if ((adj[v] & cand).popcount() == 1) { isoEU = u; isoEV = v; }
                        }
                        scSU[nSR++] = static_cast<uint8_t>(u);
                        allSmallR.set(u);
                        int d = initDeg[u];
                        if (1 < minRCnt || (1 == minRCnt && d > minRDeg)) { minRCnt = 1; minRDeg = d; minRMask = m; }
                    } else if (c == 2) {
                        int a = m.firstBit();
                        BS<W> m2 = m;
                        m2.reset(a);
                        int b = m2.firstBit();
                        scPU[nPR] = static_cast<uint8_t>(a);
                        scPV[nPR++] = static_cast<uint8_t>(b);
                        allSmallR.orEq(m);
                        int d = initDeg[a] + initDeg[b];
                        if (2 < minRCnt || (2 == minRCnt && d > minRDeg)) { minRCnt = 2; minRDeg = d; minRMask = m; }
                    } else if (c < minBigRCnt) {
                        minBigRCnt = c;
                        minBigRMask = m;
                        if (c < minRCnt) { minRCnt = c; minRDeg = 0; minRMask = m; }
                    }
                }
            }
            if (isoU >= 0) {
                cur[fixedCnt++] = pos[isoU];
                cand.reset(isoU);
                continue;
            }
            if (isoEU >= 0 && nGroups < 20) {
                gOpts[nGroups][0] = pos[isoEU];
                gOpts[nGroups][1] = pos[isoEV];
                ++nGroups;
                cand.reset(isoEU);
                cand.reset(isoEV);
                continue;
            }
            if (availR < need) return;

            int mergedR = availR;
            BS<W> bestRClq = minRMask;
            int bestRClqSz = minRCnt;
            int bestRClqDeg = minRDeg;
            int nSmallR = nPR + nSR;
            if (nSmallR >= 2 && availR - nSmallR < need) {
                BS<W> mc{};
                int mcs = 1000, mcd = -1;
                int mk = mergeSmallCliques(allSmallR, nPR, nSR, availR - nSmallR, need, mc, mcs, mcd);
                if (mk < need) return;
                if (mk < mergedR) {
                    mergedR = mk;
                    if (mcs <= minBigRCnt) { bestRClq = mc; bestRClqSz = mcs; bestRClqDeg = mcd; }
                    else { bestRClq = minBigRMask; bestRClqSz = minBigRCnt; bestRClqDeg = 0; }
                }
            }
            if (mergedR == need && bestRClqSz == 1) {
                int u = bestRClq.firstBit();
                cur[fixedCnt++] = pos[u];
                cand.andEq(nonAdj[u]);
                continue;
            }

            int nPC = 0, nSC = 0;
            BS<W> allSmallC;
            allSmallC.clear();
            int availC = 0, minCCnt = 1000, minCDeg = -1, minBigCCnt = 1000;
            BS<W> minCMask{}, minBigCMask{};

            for (int i = 0; i < nActC; ++i) {
                uint8_t s = actC[i];
                BS<W> m = cand & cMask[s];
                int c = m.popcount();
                if (!c) continue;
                nextC[availC++] = s;
                if (c == 1) {
                    int u = m.firstBit();
                    scSU[nSC++] = static_cast<uint8_t>(u);
                    allSmallC.set(u);
                    int d = initDeg[u];
                    if (1 < minCCnt || (1 == minCCnt && d > minCDeg)) { minCCnt = 1; minCDeg = d; minCMask = m; }
                } else if (c == 2) {
                    int a = m.firstBit();
                    BS<W> m2 = m;
                    m2.reset(a);
                    int b = m2.firstBit();
                    scPU[nPC] = static_cast<uint8_t>(a);
                    scPV[nPC++] = static_cast<uint8_t>(b);
                    allSmallC.orEq(m);
                    int d = initDeg[a] + initDeg[b];
                    if (2 < minCCnt || (2 == minCCnt && d > minCDeg)) { minCCnt = 2; minCDeg = d; minCMask = m; }
                } else if (c < minBigCCnt) {
                    minBigCCnt = c;
                    minBigCMask = m;
                    if (c < minCCnt) { minCCnt = c; minCDeg = 0; minCMask = m; }
                }
            }
            if (availC < need) return;

            int mergedC = availC;
            BS<W> bestCClq = minCMask;
            int bestCClqSz = minCCnt;
            int bestCClqDeg = minCDeg;
            int nSmallC = nPC + nSC;
            if (nSmallC >= 2 && availC - nSmallC < need) {
                BS<W> mc{};
                int mcs = 1000, mcd = -1;
                int mk = mergeSmallCliques(allSmallC, nPC, nSC, availC - nSmallC, need, mc, mcs, mcd);
                if (mk < need) return;
                if (mk < mergedC) {
                    mergedC = mk;
                    if (mcs <= minBigCCnt) { bestCClq = mc; bestCClqSz = mcs; bestCClqDeg = mcd; }
                    else { bestCClq = minBigCMask; bestCClqSz = minBigCCnt; bestCClqDeg = 0; }
                }
            }
            if (mergedC == need && bestCClqSz == 1) {
                int u = bestCClq.firstBit();
                cur[fixedCnt++] = pos[u];
                cand.andEq(nonAdj[u]);
                continue;
            }

            bool skipR = (mergedR > need);
            bool skipC = (mergedC > need);
            int bfR = bestRClqSz + (skipR ? 1 : 0);
            int bfC = bestCClqSz + (skipC ? 1 : 0);
            bool useRow = (bfR < bfC) || (bfR == bfC && (mergedR < mergedC || (mergedR == mergedC && bestRClqDeg >= bestCClqDeg)));
            BS<W> branchMask = useRow ? bestRClq : bestCClq;
            bool allowSkip = useRow ? skipR : skipC;

            for (int wi = 0; wi < W; ++wi) {
                uint64_t m = branchMask.w[wi];
                while (m) {
                    int u = (wi << 6) + __builtin_ctzll(m);
                    m &= m - 1;
                    cur[fixedCnt] = pos[u];
                    enumOpt(fixedCnt + 1, nGroups, cand & nonAdj[u], nextR, availR, nextC, availC);
                }
            }
            if (allowSkip) {
                enumOpt(fixedCnt, nGroups, cand.andNot(branchMask), nextR, availR, nextC, availC);
            }
            return;
        }
    }

    CompResult solve() {
        int ub1 = numR < numC ? numR : numC;
        int ub2 = numD1 < numD2 ? numD1 : numD2;
        initUB = ub1 < ub2 ? ub1 : ub2;

        bestCnt = greedyLB();

        BS<W> all;
        all.clear();
        for (int i = 0; i < K; ++i) all.set(i);

        uint8_t actR[kMaxV], actC[kMaxV];
        for (int i = 0; i < numR; ++i) actR[i] = static_cast<uint8_t>(i);
        for (int i = 0; i < numC; ++i) actC[i] = static_cast<uint8_t>(i);

        if (bestCnt < initUB) {
            findOpt(0, all, actR, numR, actC, numC);
        }
        size_t offset = g_bufUsed;
        solCount = 0;
        enumOpt(0, 0, all, actR, numR, actC, numC);
        return {bestCnt, solCount, offset};
    }
};

template <int W>
CompResult dispatchComp(const uint8_t* verts, int K,
                        const uint8_t* allPos,
                        const uint8_t* gRow, const uint8_t* gCol,
                        const uint8_t* gD1, const uint8_t* gD2) {
    static CompSolver<W> cs;
    uint8_t rawPos[64 * W], rawR[64 * W], rawC[64 * W], rawD1[64 * W], rawD2[64 * W];
    int16_t mapR[kMaxCells], mapC[kMaxCells], mapD1[kMaxCells], mapD2[kMaxCells];
    for (int i = 0; i < kMaxCells; ++i) mapR[i] = mapC[i] = mapD1[i] = mapD2[i] = -1;
    int nR = 0, nC = 0, nD1 = 0, nD2 = 0;
    for (int i = 0; i < K; ++i) {
        int v = verts[i];
        rawPos[i] = allPos[v];
        int r = gRow[v], c = gCol[v], d1 = gD1[v], d2 = gD2[v];
        if (mapR[r] < 0) mapR[r] = static_cast<int16_t>(nR++);
        if (mapC[c] < 0) mapC[c] = static_cast<int16_t>(nC++);
        if (mapD1[d1] < 0) mapD1[d1] = static_cast<int16_t>(nD1++);
        if (mapD2[d2] < 0) mapD2[d2] = static_cast<int16_t>(nD2++);
        rawR[i] = static_cast<uint8_t>(mapR[r]);
        rawC[i] = static_cast<uint8_t>(mapC[c]);
        rawD1[i] = static_cast<uint8_t>(mapD1[d1]);
        rawD2[i] = static_cast<uint8_t>(mapD2[d2]);
    }
    cs.init(K, rawPos, rawR, rawC, rawD1, rawD2, nR, nC, nD1, nD2);
    return cs.solve();
}

}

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
        NQ_SNAPSHOT(sols[0], "solusi 1");
        return sols;
    }
    if (totalWalls == 0 && n >= 4) {
        return solveEmptyD4(n);
    }

    uint8_t rowId[kMaxN][kMaxN], colId[kMaxN][kMaxN], d1Id[kMaxN][kMaxN], d2Id[kMaxN][kMaxN];
    int numR = 0, numC = 0, numD1 = 0, numD2 = 0;

    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (grid[r][c] == '.')
                rowId[r][c] = (c == 0 || grid[r][c - 1] != '.')
                    ? static_cast<uint8_t>(numR++) : rowId[r][c - 1];

    for (int c = 0; c < n; ++c)
        for (int r = 0; r < n; ++r)
            if (grid[r][c] == '.')
                colId[r][c] = (r == 0 || grid[r - 1][c] != '.')
                    ? static_cast<uint8_t>(numC++) : colId[r - 1][c];

    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (grid[r][c] == '.') {
                d1Id[r][c] = (r == 0 || c == 0 || grid[r - 1][c - 1] != '.')
                    ? static_cast<uint8_t>(numD1++) : d1Id[r - 1][c - 1];
                d2Id[r][c] = (r == 0 || c == n - 1 || grid[r - 1][c + 1] != '.')
                    ? static_cast<uint8_t>(numD2++) : d2Id[r - 1][c + 1];
            }

    uint8_t allPos[kMaxCells], gRow[kMaxCells], gCol[kMaxCells], gD1[kMaxCells], gD2[kMaxCells];
    int V = 0;
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c)
            if (grid[r][c] == '.') {
                allPos[V] = static_cast<uint8_t>((r << 4) | c);
                gRow[V] = rowId[r][c];
                gCol[V] = colId[r][c];
                gD1[V] = d1Id[r][c];
                gD2[V] = d2Id[r][c];
                ++V;
            }

    uint8_t par[kMaxCells];
    for (int i = 0; i < V; ++i) par[i] = static_cast<uint8_t>(i);
    auto find = [&](int x) {
        while (par[x] != x) {
            par[x] = par[par[x]];
            x = par[x];
        }
        return x;
    };
    auto unite = [&](int a, int b) {
        a = find(a);
        b = find(b);
        if (a != b) par[a] = static_cast<uint8_t>(b);
    };

    int16_t firstR[kMaxCells], firstC[kMaxCells], firstD1[kMaxCells], firstD2[kMaxCells];
    for (int i = 0; i < numR; ++i) firstR[i] = -1;
    for (int i = 0; i < numC; ++i) firstC[i] = -1;
    for (int i = 0; i < numD1; ++i) firstD1[i] = -1;
    for (int i = 0; i < numD2; ++i) firstD2[i] = -1;
    for (int i = 0; i < V; ++i) {
        if (firstR[gRow[i]] >= 0) unite(i, firstR[gRow[i]]); else firstR[gRow[i]] = static_cast<int16_t>(i);
        if (firstC[gCol[i]] >= 0) unite(i, firstC[gCol[i]]); else firstC[gCol[i]] = static_cast<int16_t>(i);
        if (firstD1[gD1[i]] >= 0) unite(i, firstD1[gD1[i]]); else firstD1[gD1[i]] = static_cast<int16_t>(i);
        if (firstD2[gD2[i]] >= 0) unite(i, firstD2[gD2[i]]); else firstD2[gD2[i]] = static_cast<int16_t>(i);
    }

    int16_t compId[kMaxCells];
    for (int i = 0; i < V; ++i) compId[i] = -1;
    int numComps = 0;
    uint16_t compSize[kMaxCells] = {};
    for (int i = 0; i < V; ++i) {
        int r = find(i);
        if (compId[r] < 0) compId[r] = static_cast<int16_t>(numComps++);
        ++compSize[compId[r]];
    }

    uint8_t forced[kMaxCells];
    int nForced = 0;
    int16_t compMap[kMaxCells];
    uint16_t nonTrivSize[kMaxCells];
    int nonTrivCount = 0;
    for (int c = 0; c < numComps; ++c) {
        if (compSize[c] == 1) {
            compMap[c] = -1;
        } else {
            compMap[c] = static_cast<int16_t>(nonTrivCount);
            nonTrivSize[nonTrivCount++] = compSize[c];
        }
    }

    uint16_t compStart[kMaxCells + 1];
    uint16_t compWrite[kMaxCells];
    compStart[0] = 0;
    for (int c = 0; c < nonTrivCount; ++c) {
        compWrite[c] = compStart[c];
        compStart[c + 1] = static_cast<uint16_t>(compStart[c] + nonTrivSize[c]);
    }

    uint8_t compVerts[kMaxCells];
    for (int i = 0; i < V; ++i) {
        int c = compId[find(i)];
        if (compMap[c] < 0) {
            forced[nForced++] = allPos[i];
        } else {
            int mc = compMap[c];
            compVerts[compWrite[mc]++] = static_cast<uint8_t>(i);
        }
    }

    resetBuf();
    CompResult results[kMaxCells];
    int totalQueens = nForced;
    size_t totalSols = 1;
    for (int c = 0; c < nonTrivCount; ++c) {
        int K = static_cast<int>(nonTrivSize[c]);
        const uint8_t* verts = compVerts + compStart[c];
        if (K <= 64) results[c] = dispatchComp<1>(verts, K, allPos, gRow, gCol, gD1, gD2);
        else if (K <= 128) results[c] = dispatchComp<2>(verts, K, allPos, gRow, gCol, gD1, gD2);
        else if (K <= 192) results[c] = dispatchComp<3>(verts, K, allPos, gRow, gCol, gD1, gD2);
        else results[c] = dispatchComp<4>(verts, K, allPos, gRow, gCol, gD1, gD2);
        totalQueens += results[c].bestCnt;
        totalSols *= static_cast<size_t>(results[c].solCount);
    }

    std::vector<std::vector<std::pair<int, int>>> sols;
    sols.reserve(totalSols);
    if (nonTrivCount == 0) {
        sols.emplace_back();
        auto& v = sols.back();
        v.reserve(static_cast<size_t>(nForced));
        for (int i = 0; i < nForced; ++i) v.emplace_back(forced[i] >> 4, forced[i] & 15);
    } else if (nonTrivCount == 1) {
        const auto& res = results[0];
        for (int i = 0; i < res.solCount; ++i) {
            const uint8_t* src = g_bufPtr + res.bufOffset + static_cast<size_t>(i) * static_cast<size_t>(res.bestCnt);
            sols.emplace_back();
            auto& v = sols.back();
            v.reserve(static_cast<size_t>(totalQueens));
            for (int j = 0; j < nForced; ++j) v.emplace_back(forced[j] >> 4, forced[j] & 15);
            for (int j = 0; j < res.bestCnt; ++j) v.emplace_back(src[j] >> 4, src[j] & 15);
        }
    } else {
        int idx[kMaxCells] = {};
        for (size_t s = 0; s < totalSols; ++s) {
            sols.emplace_back();
            auto& v = sols.back();
            v.reserve(static_cast<size_t>(totalQueens));
            for (int j = 0; j < nForced; ++j) v.emplace_back(forced[j] >> 4, forced[j] & 15);
            for (int c = 0; c < nonTrivCount; ++c) {
                const auto& res = results[c];
                const uint8_t* src = g_bufPtr + res.bufOffset + static_cast<size_t>(idx[c]) * static_cast<size_t>(res.bestCnt);
                for (int j = 0; j < res.bestCnt; ++j) v.emplace_back(src[j] >> 4, src[j] & 15);
            }
            for (int c = nonTrivCount - 1; c >= 0; --c) {
                if (++idx[c] < results[c].solCount) break;
                idx[c] = 0;
            }
        }
    }
    releaseOverflow();

    for (size_t i = 0; i < sols.size(); ++i)
        NQ_SNAPSHOT(sols[i], "solusi " + std::to_string(i + 1));
    return sols;
}
