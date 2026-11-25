# N-Queens Backtracking Solver

Solver N-Queens dengan algoritma **Backtracking + Bitwise Pruning** untuk 4 kasus berbeda. Setiap kasus memiliki beberapa versi (`v1`, `v2`, dst.) untuk membandingkan performa versi baseline dengan optimasi lanjutan. Semua solver dikompilasi ke WebAssembly dan dijalankan di dalam tester.

Versi default di UI (`Tester/Configuration/budget.ts`): `normal/normal-v3`, `preplaced/preplaced-v2`, `holes/holes-v3`, `walled/walled-v5`.

---

## Glosarium Teknik Optimasi

Penjelasan singkat semua teknik yang dipakai di seluruh versi solver:

| Teknik | Dipakai di | Cara Kerja & Manfaat |
|--------|-----------|----------------------|
| **Bitwise Pruning (Bitmask)** | Semua kasus | Status ancaman kolom (`cols`) dan dua diagonal (`d1`, `d2`) disimpan di bit integer (`uint32_t` / `uint64_t`). Sel aman dihitung dalam $O(1)$ lewat operasi bit (`~(cols \| d1 \| d2)`) tanpa array boolean atau loop pengecekan. |
| **Simetri Papan ($D_4$)** | `normal-v2/v3`, `holes-v3`, `walled-v5` | Papan persegi punya 8 simetri (4 rotasi × 2 flip). Solver cukup mencari ~1/8 ruang pencarian (cabang pojok & tepi atas kanonik), lalu menggandakan solusi valid ke seluruh orbitnya. Di `holes-v3`, papan lubang simetris horizontal/vertikal otomatis memangkas 2× ruang cari (`hSym`/`vSym`). |
| **MRV (Minimum Remaining Values / Fail-First)** | `preplaced-v2`, `holes-v2/v3`, `walled-v4/v5` | Alih-alih urut baris 0..N-1, tiap langkah memilih baris/segmen dengan pilihan sel aman **paling sedikit**. Semakin sempit pilihannya, semakin cepat dead end terdeteksi sehingga pohon pencarian menyusut drastis. `walled-v5` menjalankan MRV dua arah (baris & kolom) dan `holes-v3` otomatis me-transpose papan bila kolom lebih sempit dari baris. |
| **Forward Checking** | `preplaced-v2`, `holes-v2/v3` | Setelah menaruh ratu, langsung cek apakah ada baris/kolom tersisa yang kehabisan sel aman (nilai `0`) atau tidak bisa menutupi seluruh kolom tersisa. Jika buntu, langsung backtrack tanpa rekursi lebih dalam. |
| **Unit Propagation & Hidden Singles** | `holes-v3` | Jika sebuah baris hanya punya 1 sel aman (**forced row**) atau sebuah kolom hanya muncul di 1 baris (**hidden single**, `seen1 & ~seen2`), ratu langsung dipaksa ditaruh di sana dalam loop iteratif tanpa membuat cabang rekursi. Jika tidak ada yang bernilai 1, cabang memilih kolom beropsi 2 (`seen2 & ~seen3`). |
| **Leaf Unrolling** | `holes-v3`, `walled-v5` | Saat sisa kedalaman kecil (4–5 baris terakhir di `holes-v3`, atau `need == 1` & `need == 2` di `walled-v5`), rekursi diganti loop langsung berbasis bitmask untuk menghilangkan overhead pemanggilan fungsi & cek MRV di daun pohon yang jumlahnya jutaan. |
| **Segmentasi Garis ($O(1)$ Conflict)** | `walled-v2..v5` | Tembok memutus serangan, sehingga papan dipecah di awal menjadi ID segmen independen untuk baris, kolom, dan 2 diagonal (`rowId`, `colId`, `d1Id`, `d2Id`). Tiap segmen maksimal berisi 1 ratu, jadi cek serangan turun dari raycast $O(N)$ menjadi $O(1)$. |
| **Dekomposisi Komponen Terhubung (Union-Find)** | `walled-v5` | Sel bebas yang dipisahkan tembok dan tidak saling terhubung jalur serangan dipecah menjadi komponen independen memakai Union-Find. Komponen berukuran 1 langsung dipaksa terisi; komponen lain diselesaikan terpisah lalu digabungkan lewat produk Kartesius sehingga kompleksitas turun dari perkalian ke penjumlahan. |
| **Bitset MIS 2-Pass + Warm-Start Greedy** | `walled-v5` | Masalah Walled dimodelkan sebagai *Maximum Independent Set* (MIS) di graf konflik memakai bitset `BS<W>` (`W = 1..4`). Pertama, **warm-start greedy** (3 strategi + local search *(1,2)-swap*) mencari batas bawah `bestCnt` yang hampir selalu optimal. **Pass 1 (`findOpt`)** memastikan nilai optimum `bestCnt` dengan pruning ketat & *simplicial forcing* (paksa vertex yang tetangganya membentuk clique). **Pass 2 (`enumOpt`)** mengenumerasi seluruh solusi dengan `bestCnt` pasti sambil memfaktorkan vertex terisolasi dan pasangan sisi terisolasi (`gOpts` choice groups). |
| **Clique-Merge Upper Bound (`mergeSmallCliques`)** | `walled-v5` | Batas atas standar hanya menghitung jumlah segmen baris/kolom aktif. Teknik ini menggabungkan segmen kecil (ukuran 1 & 2) yang seluruh selnya saling serang menjadi satu clique bersama. Hasilnya: jumlah clique turun → upper bound lebih ketat (pruning lebih dini) dan branching factor ikut mengecil. |
| **Stack-Only & Static Staging Buffer** | `normal-v3`, `preplaced-v2`, `holes-v2/v3`, `walled-v3..v5` | Menghilangkan alokasi heap (`std::vector`) di dalam hot loop DFS dengan fixed stack array dan buffer statis `.bss` (`uint8_t` packed). Setelah seluruh solusi terkumpul, output akhir dialokasikan tepat sekali (`sols.reserve(total)`), memangkas overhead alokator, fragmentasi, dan peak heap WebAssembly secara signifikan. |

---

## Ringkasan Versioning

| Kasus | v1 (Baseline) | v2 | v3 | v4 | v5 |
|-------|---------------|----|----|----|----|
| **Normal** | `normal/normal-v1.cpp`<br>Bitwise backtracking + debug snapshots | `normal/normal-v2.cpp`<br>Simetri $D_4$ + `uint64_t` | `normal/normal-v3.cpp` **(default)**<br>`uint32_t` + stack-only + skip corner dedup | — | — |
| **Pre-placed** | `preplaced/preplaced-v1.cpp`<br>Row-by-row + `pCols` + debug snapshots | `preplaced/preplaced-v2.cpp` **(default)**<br>MRV + forward checking + stack-only | — | — | — |
| **Holes** | `holes/holes-v1.cpp`<br>Row-by-row + `fMask` + debug snapshots | `holes/holes-v2.cpp`<br>MRV + forward checking + stack-only | `holes/holes-v3.cpp` **(default)**<br>Hybrid $D_4$ filter / 32-bit MRV + unit prop + static staging buffer | — | — |
| **Walled** | `walled/walled-v1.cpp`<br>Row subset + raycast `hits()` + `rowMax` | `walled/walled-v2.cpp`<br>Segment ID $O(1)$ + shortest-first + `availRest` | `walled/walled-v3.cpp`<br>Fixed stack array `uint8_t` (minim heap) | `walled/walled-v4.cpp`<br>Dynamic MRV + `initGreedy()` + validasi `.W` | `walled/walled-v5.cpp` **(default)**<br>Bitset MIS 2-pass + component decomp + clique-merge MRV + $D_4$ empty fast path + static staging buffer |

---

## Konsep Dasar: Backtracking

Backtracking adalah teknik pencarian solusi yang menjelajahi semua kemungkinan secara rekursif, lalu **memangkas cabang (pruning)** begitu ditemukan pelanggaran constraint — tanpa perlu meneruskan pencarian ke bawah cabang tersebut.

Pada N-Queens versi baseline (`v1`), pencarian dilakukan **baris per baris** (baris 0 sampai N-1). Setiap baris ditempatkan tepat satu ratu pada kolom yang aman. Jika di baris tertentu tidak ada kolom yang aman, algoritma mundur (*backtrack*) ke baris sebelumnya dan mencoba kolom lain.

### Representasi Bitmask

Ketiga constraint (kolom, diagonal kiri, diagonal kanan) direpresentasikan sebagai **bitmask integer**:

| Mask | Arti |
|------|------|
| `cols` | Bit ke-c aktif → kolom c sudah terisi ratu |
| `d1` | Diagonal serong kiri (`r - c`) yang terancam |
| `d2` | Diagonal serong kanan (`r + c`) yang terancam |

Kolom yang **aman** di baris saat ini dihitung dalam satu operasi bitwise:

```cpp
int safe = (~(cols | d1 | d2)) & ((1 << n) - 1);
```

Setiap bit yang menyala di `safe` adalah kolom valid. Bit paling kanan diambil dengan `bit & -bit`, dan indeks kolomnya didapat via `__builtin_ctz(bit)`.

---

## Kasus 1 — Normal (`normal-v1` .. `normal-v3`)

**Tujuan:** Tempatkan N ratu di papan N×N kosong. Kembalikan semua susunan valid.

**Aturan:** Tidak ada dua ratu yang boleh berbagi baris, kolom, atau diagonal.

### Algoritma Baseline (`normal-v1.cpp`)

```
dfs(baris r):
    jika r == n → simpan solusi
    hitung kolom aman di baris r (bitmask)
    untuk setiap kolom aman c:
        tempatkan ratu di (r, c)
        perbarui cols, d1, d2
        rekursi ke baris r+1
        (otomatis backtrack saat rekursi selesai)
```

```cpp
void dfs(int r, int n, int cols, int d1, int d2, ...) {
    if (r == n) { sols.push_back(cur); return; }

    int safe = (~(cols | d1 | d2)) & ((1 << n) - 1);
    while (safe) {
        int bit = safe & -safe;          // ambil bit paling kanan
        cur[r] = __builtin_ctz(bit);     // indeks kolom
        dfs(r + 1, n,
            cols | bit,                  // kolom c terancam
            (d1 | bit) << 1,             // diagonal kiri geser kiri tiap baris
            (d2 | bit) >> 1,             // diagonal kanan geser kanan tiap baris
            cur, sols);
        safe &= safe - 1;                // hapus bit yang sudah dicoba
    }
}
```

Pembaruan `d1 << 1` dan `d2 >> 1` adalah kunci — ancaman diagonal "bergeser" satu posisi setiap turun satu baris, sehingga proyeksi diagonal tetap akurat tanpa perlu iterasi sel.

### Changelog Versi Normal

- **`normal-v1.cpp`**
  - Baseline DFS baris-per-baris dengan bitmask `cols`, `d1`, `d2`.
  - Validasi batas `n` (`1..12`), reset `cur[r] = -1` saat backtrack, dan snapshot tiap langkah (`place`, `backtrack`, `dead end`).
- **`normal-v2.cpp`**
  - **Simetri papan ($D_4$):** setiap solusi valid menghasilkan hingga 8 solusi lewat 4 rotasi (0°, 90°, 180°, 270°) × 2 flip horizontal (`emitOrbit`).
  - Ruang pencarian dipecah jadi 2 cabang: pojok (`dfsCorner`, ratu di `(0, 0)`) dan tepi atas (`dfsSide`, `c0` dari `1` sampai `(n-2)/2` dengan `sideMask` & `botMask` + filter kanonik `orb[i] < orb[0]`).
  - Ganti tipe bitmask dari signed `int` → unsigned `uint64_t` agar aman dari perilaku bit-shift bertanda.
  - Snapshot hanya dipanggil saat solusi ditemukan.
- **`normal-v3.cpp` (Default)**
  - Optimasi memori dan kecepatan dari `v2`: ganti `uint64_t` → `uint32_t` (`n <= 31`).
  - Hilangkan alokasi heap `std::vector` sementara di `emitOrbit` → ganti fixed stack array `int cur[32]` dan `int orb[8][32]`.
  - Lewati pengecekan duplikat orbit pada cabang corner (untuk $n \ge 2$, solusi dengan ratu di pojok selalu punya 8 orientasi berbeda).

---

## Kasus 2 — Pre-placed (`preplaced-v1` .. `preplaced-v2`)

**Tujuan:** N ratu ditempatkan, sebagian sudah terkunci di posisi tertentu. Temukan semua susunan valid yang mempertahankan ratu terkunci tersebut.

**Aturan:** Sama seperti Normal, ditambah ratu terkunci wajib ada di posisi aslinya.

### Algoritma Baseline (`preplaced-v1.cpp`)

Sebelum DFS, dilakukan **validasi awal**:
- Semua koordinat berada dalam batas `[0, n-1]`.
- Tidak boleh ada dua ratu terkunci di baris, kolom, atau diagonal yang sama.

Saat DFS, tiap baris punya dua cabang:

```cpp
if (fixed[r] >= 0) {
    int bit = 1 << fixed[r];
    if ((cols | d1 | d2) & bit) return;   // ratu terkunci terancam → pruning
    cur[r] = fixed[r];
    dfs(r + 1, ...);
} else {
    // pCols: bitmask semua kolom yang dimiliki ratu terkunci
    int safe = (~(cols | d1 | d2 | pCols)) & ((1 << n) - 1);
    while (safe) { /* coba tiap kolom aman */ }
}
```

`pCols` memastikan baris bebas tidak "mencuri" kolom yang sudah dipesan ratu terkunci di baris lain.

### Changelog Versi Pre-placed

- **`preplaced-v1.cpp`**
  - Baseline DFS baris-per-baris dengan validasi awal, `pCols` mask, inisialisasi `cur = fixed` agar ratu terkunci tetap terlihat saat backtrack, dan debug snapshots (`locked row`, `locked queen conflict`, `place`, `backtrack`, `dead end`).
- **`preplaced-v2.cpp` (Default)**
  - Ganti urutan baris tetap dengan **MRV (Minimum Remaining Values / Fail-First)** + **forward checking** (`dfsMRV`).
  - Baris tersisa dilacak lewat bitmask `remRows` (`uint32_t`), diagonal lewat `uint64_t` (`d1` index `n-1-r+c`, `d2` index `r+c`).
  - Tiap langkah menghitung jumlah kolom aman (`__builtin_popcount`) semua baris tersisa: langsung prune jika ada baris bernilai `0`, pilih baris dengan pilihan paling sedikit, dan langsung break jika ketemu `1`.
  - State disimpan di stack (`int cur[32]`), tanpa alokasi heap di dalam rekursi.

---

## Kasus 3 — Holes (`holes-v1` .. `holes-v3`)

**Tujuan:** Papan memiliki lubang (`H`). Ratu tidak boleh berdiri di atas lubang. Serangan tetap **menembus** lubang. Temukan semua susunan valid.

**Aturan:** Sama seperti Normal, ditambah larangan penempatan di sel berlubang.

### Algoritma Baseline (`holes-v1.cpp`)

Perbedaan dari Normal hanya pada **set kolom yang boleh dipilih** di tiap baris. Dibuat `fMask[r]` — bitmask kolom bebas (non-lubang) untuk tiap baris — saat preprocessing.

```cpp
// Preprocessing: bangun fMask
for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
        if (grid[r][c] != 'H') fMask[r] |= (1 << c);

// DFS: satu baris tambah AND dengan fMask
int safe = (~(cols | d1 | d2)) & fMask[r] & ((1 << n) - 1);
```

Karena serangan menembus lubang, `d1` dan `d2` tetap diperbarui persis seperti kasus Normal — tidak ada perbedaan logika diagonal.

### Changelog Versi Holes

- **`holes-v1.cpp`**
  - Baseline DFS baris-per-baris dengan `fMask[r]`, validasi batas `n` (`1..12`), ukuran grid, serta karakter hanya `.` atau `H`, ditambah debug snapshots (`place`, `backtrack`, `dead end`).
- **`holes-v2.cpp`**
  - Upgrade ke **MRV (Minimum Remaining Values / Fail-First)** + **forward checking** dengan `rowAllowed[32]` (`uint32_t`) dan diagonal `uint64_t`.
  - Early exit saat preprocessing jika ada baris yang seluruhnya lubang (`!allow`).
  - Memangkas dead end lebih awal karena baris paling sempit (paling banyak lubang / ancaman) dieksplorasi dulu; stack-only (`int cur[32]`).
- **`holes-v3.cpp` (Default)**
  - **Hybrid adaptif:**
    - Papan kosong (`H == 0`) atau lubang jarang (`totalHoles * 8 < n * n` tanpa baris/kolom sangat sempit, `n >= 7`) → gunakan pencarian simetri **$D_4$ dengan 5-row leaf unroll + column-cover forward checking** (`(safe4 | a3 | a2 | a1 | a0) != rem`), tabel 8-bit `g_ok[r][c]` untuk filter lubang sekaligus 8 orientasi di leaf (`emitD4Leaf` untied fast path + `emitAll8` simultan).
    - Lubang sedang/padat, baris/kolom sempit, atau papan lubang simetris → gunakan **32-bit MRV** (`uint32_t` penuh untuk diagonal tanpa shift 64-bit) + **unit propagation iteratif** (forced row `cnt == 1` & hidden-single column `seen1 & ~seen2`) + **count-2 column branching** (`seen2 & ~seen3` saat `bestCnt > 2`) + **4-row leaf unroll** + **deteksi simetri horizontal/vertikal otomatis** (`hSym`/`vSym` → 2× pruning) + auto-transpose jika kolom lebih sempit dari baris.
  - **Optimasi memori heap:** hasil ditampung dulu di flat static staging buffer (`uint8_t g_buf[14200 * 12]`), lalu `sols.reserve(g_solCount)` tepat sesuai jumlah solusi — menghilangkan alokasi di dalam hot loop DFS, reallocation doubling, dan fragmentasi heap.
  - Validasi ketat `n` (`1..12`), karakter `.H`, serta cek cepat kolom penuh lubang (`colUnion != mask`).

---

## Kasus 4 — Walled (`walled-v1` .. `walled-v5`)

**Tujuan:** Papan memiliki tembok (`W`). Tembok **memblokir serangan**. Tujuan bukan N ratu, melainkan **sebanyak mungkin ratu**. Kembalikan semua susunan dengan jumlah ratu terbanyak.

**Aturan:**
- Ratu tidak boleh di atas tembok.
- Serangan berhenti di tembok (tidak menembus).
- Satu baris bisa punya lebih dari satu ratu jika dipisahkan tembok.

### Algoritma Baseline (`walled-v1.cpp`)

Karena satu baris bisa menampung beberapa ratu (tiap segmen bebas antara dua tembok), representasi `cols[r]` tidak lagi cukup. Solusi disimpan sebagai daftar `(row, col)`.

Pada `v1`, `Search` bekerja baris per baris:
1. Hitung `rowMax[r]` (jumlah segmen bebas per baris) sebagai upper bound.
2. Bangkitkan semua kombinasi penempatan di baris `r` (`gen()`), urutkan dari jumlah ratu terbanyak dulu.
3. Cek konflik dengan menelusuri garis pandang sel demi sel (`hits()`), berhenti jika menemui `'W'`.

### Optimasi Utama (`walled-v2` .. `walled-v5`)

Mulai `v2`, papan dipecah di awal menjadi **segmen-segmen independen** yang dipisahkan tembok untuk 4 arah sekaligus: segmen baris, segmen kolom (`colId`), dan dua segmen diagonal (`d1Id`, `d2Id`).

```cpp
// Setiap sel bebas hanya menyimpan ID segmen kolom & 2 diagonalnya
if (!usedCol[cell.colId] && !usedD1[cell.d1Id] && !usedD2[cell.d2Id]) {
    // Cek konflik kini O(1), tanpa raycast loop
}
```

### Changelog Versi Walled

- **`walled-v1.cpp`**
  - Baseline baris-per-baris: generate subset horizontal (`gen`), cek serangan via raycast (`hits`), pruning upper bound statis `rowMax`, validasi `.W`, handle edge case papan penuh tembok (1 solusi papan kosong), dan debug snapshots.
- **`walled-v2.cpp`**
  - Precompute ID segmen kolom (`colId`) dan diagonal (`d1Id`, `d2Id`) yang terputus tembok → cek konflik turun menjadi $O(1)$ lewat tabel `usedCol`, `usedD1`, `usedD2`.
  - Pencarian berpindah dari per-baris menjadi **per-segmen horizontal**, diurutkan dari segmen terpendek dulu (static fail-first).
  - Upper bound branch-and-bound diperketat dengan menghitung `availRest` (jumlah segmen sisa yang masih punya minimal 1 sel aman).
- **`walled-v3.cpp`**
  - Hilangkan alokasi heap `std::vector` internal di `WalledSolver`: ubah struct `Cell` ke `uint8_t` dan gunakan fixed stack array berukuran `256` (`n <= 16`) plus array indeks `segOrd[256]` agar jauh lebih cache-friendly.
- **`walled-v4.cpp`**
  - Ganti pengurutan segmen statis menjadi **dynamic MRV**: di tiap node DFS, pilih segmen belum diproses (`!segDone[s]`) dengan jumlah sel aman paling sedikit.
  - Tambah **greedy MRV warm-start (`initGreedy`)** untuk mendapatkan lower bound `bestCnt` awal sebelum DFS berjalan sehingga pruning langsung agresif sejak awal.
  - Kembalikan validasi ketat karakter grid `.W` (`find_first_not_of(".W")`).
- **`walled-v5.cpp` (Default)**
  - **Dekomposisi komponen terhubung (Union-Find):** papan bersekat tembok dipecah menjadi komponen graf serangan independen; sel terisolasi (`size == 1`) langsung dipaksa terisi, komponen lainnya diselesaikan terpisah dengan bitset `BS<W>` (`W = 1..4` mengikuti ukuran komponen `K <= 64*W`), lalu hasilnya digabungkan via produk Kartesius.
  - **Fast path papan kosong ($D_4$):** untuk papan tanpa tembok (`totalWalls == 0`, $n \ge 4$), langsung gunakan pencarian simetri $D_4$ 32-bit.
  - **Pencarian 2-pass bitset MIS:**
    - **Warm-start multi-strategi + (1,2)-swap (`greedyLB`):** menjalankan 3 konstruksi greedy (min-degree, row-MRV, col-MRV) diikuti local search (1,2)-swap agar lower bound `bestCnt` hampir selalu langsung optimal sebelum DFS.
    - **Pass 1 (`findOpt`):** pruning ketat (`curCnt + avail <= bestCnt`), simplicial forcing (derajat $\le 1$ atau tetangga subset segmen tegak lurus), dan early stop saat `bestCnt == initUB`.
    - **Pass 2 (`enumOpt`):** enumerasi solusi dengan `bestCnt` pasti, unroll leaf `need == 1` & `need == 2`, serta reduksi vertex terisolasi dan pasangan sisi terisolasi (`gOpts` choice groups).
    - **Bidirectional row/col MRV + clique-merge bound (`mergeSmallCliques`):** menggabungkan segmen kecil (ukuran 1 & 2) menjadi clique bersama untuk memperketat upper bound dan menurunkan branching factor, lengkap dengan tie-break derajat awal & fast-path single-word untuk segmen baris.
  - **Optimasi memori heap:** hasil dikemas `uint8_t` (`(r << 4) | c`) di flat static `.bss` staging buffer (`512 KB`, dengan fallback dinamis otomatis), grouping komponen via counting-sort stack-only, dan `sols.reserve(totalSols)` tepat sebelum materialisasi sehingga tidak ada alokasi/reallocation heap selama DFS.

---

## Perbandingan Singkat (Versi Terbaru)

| Kasus | File Default | Teknik Utama | Return Type |
|-------|-------------|--------------|-------------|
| Normal | `normal/normal-v3.cpp` | Simetri $D_4$ + `uint32_t` bitmask + stack-only | `vector<vector<int>>` |
| Pre-placed | `preplaced/preplaced-v2.cpp` | Bitmask + MRV + forward checking + stack-only | `vector<vector<int>>` |
| Holes | `holes/holes-v3.cpp` | Hybrid $D_4$ filter / 32-bit MRV + unit prop + static staging buffer | `vector<vector<int>>` |
| Walled | `walled/walled-v5.cpp` | Bitset MIS 2-pass + component decomp + clique-merge MRV + $D_4$ empty fast path + static staging buffer | `vector<vector<pair<int,int>>>` |

Kasus 1–3 mengembalikan **satu kolom per baris** (`solution[r]` = kolom ratu di baris `r`). Kasus 4 mengembalikan **daftar posisi `(row, col)`** karena satu baris bisa kosong atau berisi lebih dari satu ratu.
