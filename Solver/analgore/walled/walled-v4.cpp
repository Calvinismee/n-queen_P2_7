// Solver/analgore/walled/walled-v4.cpp
#include "nqueens.h"
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Cell {
    uint8_t r, c;
    uint8_t colId, d1Id, d2Id;
};

struct WalledSolver {
    int numSegs = 0;
    int segStart[256], segEnd[256];
    Cell cells[256];
    uint8_t usedCol[256] = {}, usedD1[256] = {}, usedD2[256] = {};
    uint8_t segDone[256] = {};

    int bestCnt = 0;
    std::pair<int, int> cur[256];
    std::vector<std::vector<std::pair<int, int>>> sols;

    void initGreedy() {
        uint8_t uC[256] = {}, u1[256] = {}, u2[256] = {}, done[256] = {};
        int cnt = 0;
        while (true) {
            int bestS = -1, bestK = -1, minOpt = 1000;
            for (int s = 0; s < numSegs; ++s) {
                if (done[s]) continue;
                int opt = 0, firstK = -1;
                for (int k = segStart[s]; k < segEnd[s]; ++k) {
                    const Cell& cell = cells[k];
                    if (!uC[cell.colId] && !u1[cell.d1Id] && !u2[cell.d2Id]) {
                        if (firstK == -1) firstK = k;
                        ++opt;
                    }
                }
                if (opt > 0 && opt < minOpt) {
                    minOpt = opt; bestS = s; bestK = firstK;
                    if (opt == 1) break;
                }
            }
            if (bestS == -1) break;
            done[bestS] = 1;
            const Cell& cell = cells[bestK];
            uC[cell.colId] = u1[cell.d1Id] = u2[cell.d2Id] = 1;
            ++cnt;
        }
        bestCnt = cnt;
    }

    void dfs(int curCnt) {
        int avail = 0, bestS = -1, minOpt = 1000;
        for (int s = 0; s < numSegs; ++s) {
            if (segDone[s]) continue;
            int opt = 0;
            for (int k = segStart[s]; k < segEnd[s]; ++k) {
                const Cell& cell = cells[k];
                if (!usedCol[cell.colId] && !usedD1[cell.d1Id] && !usedD2[cell.d2Id]) ++opt;
            }
            if (opt > 0) {
                ++avail;
                if (opt < minOpt) {
                    minOpt = opt;
                    bestS = s;
                }
            }
        }

        if (curCnt + avail < bestCnt) return;

        if (avail == 0) {
            if (curCnt > bestCnt) {
                bestCnt = curCnt;
                sols.clear();
                sols.emplace_back(cur, cur + curCnt);
            } else if (curCnt == bestCnt) {
                sols.emplace_back(cur, cur + curCnt);
            }
            return;
        }

        segDone[bestS] = 1;

        for (int k = segStart[bestS]; k < segEnd[bestS]; ++k) {
            const Cell& cell = cells[k];
            if (!usedCol[cell.colId] && !usedD1[cell.d1Id] && !usedD2[cell.d2Id]) {
                usedCol[cell.colId] = usedD1[cell.d1Id] = usedD2[cell.d2Id] = 1;
                cur[curCnt] = {cell.r, cell.c};
                dfs(curCnt + 1);
                usedCol[cell.colId] = usedD1[cell.d1Id] = usedD2[cell.d2Id] = 0;
            }
        }

        if (curCnt + avail - 1 >= bestCnt) {
            dfs(curCnt);
        }

        segDone[bestS] = 0;
    }
};

} // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
    if (n <= 0 || n > 16 || static_cast<int>(grid.size()) != n) return {};
    for (int r = 0; r < n; ++r)
        if (static_cast<int>(grid[r].size()) != n || grid[r].find_first_not_of(".W") != std::string::npos)
            return {};

    uint8_t colId[16][16], d1Id[16][16], d2Id[16][16];
    int numCol = 0, numD1 = 0, numD2 = 0;

    for (int c = 0; c < n; ++c) {
        for (int r = 0; r < n; ++r) {
            if (grid[r][c] == '.') {
                if (r == 0 || grid[r - 1][c] != '.') ++numCol;
                colId[r][c] = static_cast<uint8_t>(numCol - 1);
            }
        }
    }
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (grid[r][c] == '.') {
                d1Id[r][c] = (r == 0 || c == 0 || grid[r - 1][c - 1] != '.')
                    ? static_cast<uint8_t>(numD1++) : d1Id[r - 1][c - 1];
                d2Id[r][c] = (r == 0 || c == n - 1 || grid[r - 1][c + 1] != '.')
                    ? static_cast<uint8_t>(numD2++) : d2Id[r - 1][c + 1];
            }
        }
    }

    WalledSolver st;
    int cellCount = 0;
    for (int r = 0; r < n; ++r) {
        int c = 0;
        while (c < n) {
            if (grid[r][c] != '.') { ++c; continue; }
            int s = st.numSegs++;
            st.segStart[s] = cellCount;
            while (c < n && grid[r][c] == '.') {
                st.cells[cellCount++] = {
                    static_cast<uint8_t>(r), static_cast<uint8_t>(c),
                    colId[r][c], d1Id[r][c], d2Id[r][c]
                };
                ++c;
            }
            st.segEnd[s] = cellCount;
        }
    }

    st.initGreedy();
    st.dfs(0);

    for (size_t i = 0; i < st.sols.size(); ++i)
        NQ_SNAPSHOT(st.sols[i], "solusi " + std::to_string(i + 1));
    return st.sols;
}