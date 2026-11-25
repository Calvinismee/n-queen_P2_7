// Solver/analgore/walled/walled-v2.cpp
#include "nqueens.h"
#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

struct Cell {
    int r, c;
    int colId, d1Id, d2Id;
};

struct WalledSolver {
    int numSegs = 0;
    std::vector<int> segStart, segEnd;
    std::vector<Cell> cells;
    std::vector<uint8_t> usedCol, usedD1, usedD2;

    int bestCnt = 0;
    std::vector<std::pair<int, int>> cur;
    std::vector<std::vector<std::pair<int, int>>> sols;

    void dfs(int idx) {
        const int curCnt = static_cast<int>(cur.size());
        if (idx == numSegs) {
            if (curCnt > bestCnt) {
                bestCnt = curCnt;
                sols.clear();
                sols.push_back(cur);
            } else if (curCnt == bestCnt) {
                sols.push_back(cur);
            }
            return;
        }

        if (curCnt + (numSegs - idx) < bestCnt) return;

        int availRest = 0;
        for (int s = idx + 1; s < numSegs; ++s) {
            for (int k = segStart[s]; k < segEnd[s]; ++k) {
                const Cell& cell = cells[k];
                if (!usedCol[cell.colId] && !usedD1[cell.d1Id] && !usedD2[cell.d2Id]) {
                    ++availRest;
                    break;
                }
            }
        }
        if (curCnt + 1 + availRest < bestCnt) return;

        for (int k = segStart[idx]; k < segEnd[idx]; ++k) {
            const Cell& cell = cells[k];
            if (!usedCol[cell.colId] && !usedD1[cell.d1Id] && !usedD2[cell.d2Id]) {
                usedCol[cell.colId] = usedD1[cell.d1Id] = usedD2[cell.d2Id] = 1;
                cur.emplace_back(cell.r, cell.c);
                dfs(idx + 1);
                cur.pop_back();
                usedCol[cell.colId] = usedD1[cell.d1Id] = usedD2[cell.d2Id] = 0;
            }
        }

        if (curCnt + availRest >= bestCnt) {
            dfs(idx + 1);
        }
    }
};

} // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
    if (n <= 0 || static_cast<int>(grid.size()) != n) return {};
    for (int r = 0; r < n; ++r)
        if (static_cast<int>(grid[r].size()) != n) return {};

    std::vector<std::vector<int>> colId(n, std::vector<int>(n, -1));
    std::vector<std::vector<int>> d1Id(n, std::vector<int>(n, -1));
    std::vector<std::vector<int>> d2Id(n, std::vector<int>(n, -1));

    int numCol = 0, numD1 = 0, numD2 = 0;
    for (int c = 0; c < n; ++c) {
        for (int r = 0; r < n; ++r) {
            if (grid[r][c] == '.') {
                if (r == 0 || grid[r - 1][c] != '.') ++numCol;
                colId[r][c] = numCol - 1;
            }
        }
    }
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (grid[r][c] == '.') {
                d1Id[r][c] = (r == 0 || c == 0 || grid[r - 1][c - 1] != '.') ? numD1++ : d1Id[r - 1][c - 1];
                d2Id[r][c] = (r == 0 || c == n - 1 || grid[r - 1][c + 1] != '.') ? numD2++ : d2Id[r - 1][c + 1];
            }
        }
    }

    std::vector<std::vector<Cell>> rawSegs;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (grid[r][c] == '.') {
                if (c == 0 || grid[r][c - 1] != '.') rawSegs.emplace_back();
                rawSegs.back().push_back({r, c, colId[r][c], d1Id[r][c], d2Id[r][c]});
            }
        }
    }
    std::sort(rawSegs.begin(), rawSegs.end(), [](const auto& a, const auto& b) {
        return a.size() < b.size();
    });

    WalledSolver st;
    st.numSegs = static_cast<int>(rawSegs.size());
    st.segStart.resize(st.numSegs);
    st.segEnd.resize(st.numSegs);
    for (int i = 0; i < st.numSegs; ++i) {
        st.segStart[i] = static_cast<int>(st.cells.size());
        for (const auto& cell : rawSegs[i]) st.cells.push_back(cell);
        st.segEnd[i] = static_cast<int>(st.cells.size());
    }
    st.usedCol.assign(numCol, 0);
    st.usedD1.assign(numD1, 0);
    st.usedD2.assign(numD2, 0);
    st.cur.reserve(st.numSegs);

    st.dfs(0);

    for (size_t i = 0; i < st.sols.size(); ++i)
        NQ_SNAPSHOT(st.sols[i], "solusi " + std::to_string(i + 1));
    return st.sols;
}