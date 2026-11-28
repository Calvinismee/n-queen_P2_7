# N-Queens Backtracking Solver

Solver N-Queens dengan algoritma **Backtracking + Bitwise Pruning** untuk 4 kasus berbeda. Setiap kasus memiliki beberapa versi (`v1`, `v2`, dst.) untuk membandingkan performa versi baseline dengan optimasi lanjutan. Semua solver dikompilasi ke WebAssembly dan dijalankan di dalam tester.

Versi default di UI (`Tester/Configuration/budget.ts`): `normal/normal-v3`, `preplaced/preplaced-v3`, `holes/holes-v3`, `walled/walled-v5`.
Versi final teringkas dan tercepat ($N \le 12$): `preplaced/preplaced-final.cpp`, `holes/holes-final.cpp`, `walled/walled-final.cpp`.

---

## Glosarium Teknik Optimasi

Penjelasan singkat semua teknik yang dipakai di seluruh versi solver:

| Teknik | Dipakai di | Cara Kerja & Manfaat |
|--------|-----------|----------------------|
| **Bitwise Pruning (Bitmask)** | Semua kasus | Status ancaman kolom (`cols`) dan dua diagonal (`d1`, `d2`) disimpan di bit integer (`uint32_t` / `uint64_t`). Sel aman dihitung dalam $O(1)$ lewat operasi bit (`~(cols \| d1 \| d2)`) tanpa array boolean atau loop pengecekan. |
| **Simetri Papan ($D_4$)** | `normal-v2/v3`, `preplaced-v3`, `holes-v3`, `walled-v5` | Papan persegi punya 8 simetri (4 rotasi × 2 flip). Solver cukup mencari ~1/8 ruang pencarian (cabang pojok & tepi atas kanonik), lalu menggandakan solusi valid ke seluruh orbitnya. Di `preplaced-v3` dan `holes-v3`, simetri parsial (refleksi/rotasi 180°/diagonal) pada papan kendala juga dideteksi otomatis untuk memangkas 2×–8× ruang cari. |
| **MRV (Minimum Remaining Values / Fail-First)** | `preplaced-v2/v3`, `holes-v2/v3`, `walled-v4/v5` | Alih-alih urut baris 0..N-1, tiap langkah memilih baris/segmen dengan pilihan sel aman **paling sedikit**. Semakin sempit pilihannya, semakin cepat dead end terdeteksi sehingga pohon pencarian menyusut drastis. `walled-v5` menjalankan MRV dua arah (baris & kolom), sementara `preplaced-v3` dan `holes-v3` otomatis me-transpose papan bila kolom lebih sempit dari baris. |
| **Forward Checking** | `preplaced-v2/v3`, `holes-v2/v3` | Setelah menaruh ratu, langsung cek apakah ada baris/kolom tersisa yang kehabisan sel aman (nilai `0`) atau tidak bisa menutupi seluruh kolom tersisa. Jika buntu, langsung backtrack tanpa rekursi lebih dalam. |
| **Unit Propagation & Hidden Singles** | `preplaced-v3` (awal `P >= 2`), `holes-v3` | Jika sebuah baris hanya punya 1 sel aman (**forced row**) atau sebuah kolom hanya muncul di 1 baris (**hidden single**, `seen1 & ~seen2`), ratu langsung dipaksa ditaruh di sana dalam loop iteratif tanpa membuat cabang rekursi. Di `holes-v3`, teknik ini juga aktif di dalam DFS bersama cabang kolom beropsi 2 (`seen2 & ~seen3`). |
| **Leaf Unrolling** | `preplaced-v3`, `holes-v3`, `walled-v5` | Saat sisa kedalaman kecil (4–5 baris terakhir di `preplaced-v3` & `holes-v3`, atau `need == 1` & `need == 2` di `walled-v5`), rekursi diganti loop langsung berbasis bitmask untuk menghilangkan overhead pemanggilan fungsi & cek MRV di daun pohon yang jumlahnya jutaan. |
| **Segmentasi Garis ($O(1)$ Conflict)** | `walled-v2..v5` | Tembok memutus serangan, sehingga papan dipecah di awal menjadi ID segmen independen untuk baris, kolom, dan 2 diagonal (`rowId`, `colId`, `d1Id`, `d2Id`). Tiap segmen maksimal berisi 1 ratu, jadi cek serangan turun dari raycast $O(N)$ menjadi $O(1)$. |
| **Dekomposisi Komponen Terhubung (Union-Find)** | `walled-v5` | Sel bebas yang dipisahkan tembok dan tidak saling terhubung jalur serangan dipecah menjadi komponen independen memakai Union-Find. Komponen berukuran 1 langsung dipaksa terisi; komponen lain diselesaikan terpisah lalu digabungkan lewat produk Kartesius sehingga kompleksitas turun dari perkalian ke penjumlahan. |
| **Bitset MIS 2-Pass + Warm-Start Greedy** | `walled-v5` | Masalah Walled dimodelkan sebagai *Maximum Independent Set* (MIS) di graf konflik memakai bitset `BS<W>` (`W = 1..4`). Pertama, **warm-start greedy** (3 strategi + local search *(1,2)-swap*) mencari batas bawah `bestCnt` yang hampir selalu optimal. **Pass 1 (`findOpt`)** memastikan nilai optimum `bestCnt` dengan pruning ketat & *simplicial forcing* (paksa vertex yang tetangganya membentuk clique). **Pass 2 (`enumOpt`)** mengenumerasi seluruh solusi dengan `bestCnt` pasti sambil memfaktorkan vertex terisolasi dan pasangan sisi terisolasi (`gOpts` choice groups). |
| **Clique-Merge Upper Bound (`mergeSmallCliques`)** | `walled-v5` | Batas atas standar hanya menghitung jumlah segmen baris/kolom aktif. Teknik ini menggabungkan segmen kecil (ukuran 1 & 2) yang seluruh selnya saling serang menjadi satu clique bersama. Hasilnya: jumlah clique turun → upper bound lebih ketat (pruning lebih dini) dan branching factor ikut mengecil. |
| **Stack-Only & Local Staging Buffer (No Globals)** | `normal-v3`, `preplaced-v2/v3/final`, `holes-v2/v3/final`, `walled-v3..v5/final` | Menghilangkan variabel global/`static` lokal dengan state lokal pada stack (`HolesSolver`, `PreplacedSolver`, `StagingBuf`). Di `holes-final` & `preplaced-final`, buffer flat lokal `14.200 × 12` byte (~170 KB) menampung hasil sebelum `sols.reserve(...)`; di `walled-final`, `StagingBuf` (`256 KB` inline + `overflowBuf`) dipakai bersama `CompSolver<W>`. |
| **Bitmask 32-bit Unsplit-Axis (`solveBitmaskAxis`)** | `walled-final` | Mendeteksi papan berdinding pinggir/pojok di mana minimal satu sumbu tidak terpecah tembok (`num[0] == n` atau `num[1] == n`), lalu menyelesaikan dalam 32-bit bitmask (`cols`, `d1`, `d2`) dengan reset ray di sel tembok (`& a`) serta `solveD4<true>` saat diagonal juga tak terpecah. |
| **Fast Bitset Clique-Cover & Tight-Cover Pair-Kill** | `walled-final` | `cliqueCoverStep` bitset cepat (aktif saat `nodeUB > need && cand.popcount() <= 4 * need`) memperketat batas atas di luar sumbu baris/kolom, ditambah forcing multi-singleton & eliminasi tetangga bersama pasangan (`adj[a] & adj[b]`) saat `avail == need`. |
| **Shared 5-Row Unroll 4-Sisi (`dfsFast5`)** | `preplaced-final` | Menyatukan 5-row leaf unroll untuk $P = 0$ ($D_4$) dan papan longgar ($n \ge 8$, `remCnt >= n - 2`) pada 4 sisi tepi (baris atas/bawah dan kolom kiri/kanan lewat `vflip` & `transposed`) dalam satu fungsi non-template. |

---

## Ringkasan Versioning

| Kasus | v1 (Baseline) | v2 | v3 | v4 | v5 / Final |
|-------|---------------|----|----|----|------------|
| **Normal** | `normal/normal-v1.cpp`<br>Bitwise backtracking + debug snapshots | `normal/normal-v2.cpp`<br>Simetri $D_4$ + `uint64_t` | `normal/normal-v3.cpp` **(default)**<br>`uint32_t` + stack-only + skip corner dedup | — | — |
| **Pre-placed** | `preplaced/preplaced-v1.cpp`<br>Row-by-row + `pCols` + debug snapshots | `preplaced/preplaced-v2.cpp`<br>MRV + forward checking + stack-only | `preplaced/preplaced-v3.cpp`<br>Hybrid FastShift/MRV + $D_4$/2-fold symmetry + 5-row leaf unroll + direct emit | — | `preplaced/preplaced-final.cpp` **(final)**<br>Nol template ($N \le 12$), `dfsMRV` 4-argumen + `dfsFast5` 4-sisi + `buf` flat |
| **Holes** | `holes/holes-v1.cpp`<br>Row-by-row + `fMask` + debug snapshots | `holes/holes-v2.cpp`<br>MRV + forward checking + stack-only | `holes/holes-v3.cpp`<br>Hybrid $D_4$ filter / 32-bit MRV + unit prop + local staging buffer | — | `holes/holes-final.cpp` **(final)**<br>De-template MRV + `dfsD4<Filter>` 2-instansiasi + early pruning `alive` |
| **Walled** | `walled/walled-v1.cpp`<br>Row subset + raycast `hits()` + `rowMax` | `walled/walled-v2.cpp`<br>Segment ID $O(1)$ + shortest-first + `availRest` | `walled/walled-v3.cpp`<br>Fixed stack array `uint8_t` (minim heap) | `walled/walled-v4.cpp`<br>Dynamic MRV + `initGreedy()` + validasi `.W` | `walled/walled-v5.cpp` / `walled/walled-final.cpp` **(final)**<br>Bitset MIS 2-pass (`evalAxis`) + `cliqueCoverStep` + pair-kill + `solveD4<true>`/`solveBitmaskAxis` |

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

## Kasus 2 — Pre-placed (`preplaced-v1` .. `preplaced-v3`)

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
- **`preplaced-v2.cpp`**
  - Ganti urutan baris tetap dengan **MRV (Minimum Remaining Values / Fail-First)** + **forward checking** (`dfsMRV`).
  - Baris tersisa dilacak lewat bitmask `remRows` (`uint32_t`), diagonal lewat `uint64_t` (`d1` index `n-1-r+c`, `d2` index `r+c`).
  - Tiap langkah menghitung jumlah kolom aman (`__builtin_popcount`) semua baris tersisa: langsung prune jika ada baris bernilai `0`, pilih baris dengan pilihan paling sedikit, dan langsung break jika ketemu `1`.
  - State disimpan di stack (`int cur[32]`), tanpa alokasi heap di dalam rekursi.
- **`preplaced-v3.cpp` (Default)**
  - **Isolasi jalur berat (`noinline`) & fast-path ultra-ringan (`dfsLeanTinyMRV`):**
    - Jalur berat (`solveHeavyP0` untuk `P == 0 && n >= 7`, `solveHeavyPreplaced` untuk `n > 16` atau `n >= 10 && P <= 1`) diisolasi di fungsi `noinline` terpisah agar frame stack `solvePreplaced` tetap kecil (`36–92 B`) pada kasus kecil/terkunci (`P >= 2` atau `n <= 9 && P >= 1`), yang langsung berjalan di `dfsLeanTinyMRV` (bitwise MRV + *tail-call elimination* pada forced row dan cabang akhir) tanpa `rowAllow` maupun `propagateConstraints`.
    - Papan lebar dengan baris bebas berurutan dan tanpa baris sempit (`remCnt >= 10`, `hi - lo + 1 == remCnt`, `minRow >= 8`, `n <= 16`) memakai `dfsFastShiftContig` + unroll 5 baris terakhir (dengan flip vertikal otomatis bila paruh bawah lebih sempit).
    - Papan lebar bercelah/berkendala (`n >= 10, P == 1`, atau `n > 16`) memakai `dfsLeanMRV` (MRV 32/64-bit, *tail-call elimination*, dan unroll 1–5 baris sisa `dispatchSmallRows`) + *auto-transpose* bila kolom lebih sempit dari baris.
  - **Propagasi awal selektif & direct emit:** di `solveHeavyPreplaced`, `propagateConstraints` berjalan pada `n > 16 && P >= 2`; solusi di-emit langsung via `EmitCtx` tanpa staging buffer, dan `sols.reserve(...)` hanya dipasang pada kasus banyak solusi (`P == 0` atau `P == 1 && n >= 11`).
  - **Deteksi simetri otomatis ($D_4$ 8× & 2×):** untuk `P == 0` (`n >= 7`) dan `P = 1` tepat di pusat papan ganjil (`invR90 && invH`), solver memakai `solveD4` (8× pruning, langsung emit orbit 8-arah ke `sols`). Untuk `P <= 4` (`remCnt >= 8`) pada jalur berat yang invarian terhadap refleksi diagonal (`invD1`/`invD2`), flip horizontal/vertikal (`invH`/`invV`), atau rotasi 180° (`invR180`), ruang pencarian dipangkas 2× beserta *lex tie-break* pada `EmitCtx::emit`.
  - **Kepatuhan tanpa variabel global:** seluruh state berada pada variabel lokal dan `EmitCtx` di stack `solvePreplaced` tanpa variabel global atau `static` lokal.
- **`preplaced-final.cpp` (Final)**
  - **Pengetatan batas $N \le 12$ & flat stack buffer:** `kMaxN = 12`, `kMaxSols = 14200`, mengganti `staticBuf`/`overflowBuf` menjadi buffer flat `uint8_t buf[14200 * 12]` dan `pushRaw`, memangkas kompleksitas kode dan mempercepat kompilasi dari `0.98s` → `0.60s` (`672` → `592` baris).
  - **Penghapusan seluruh template (`DiagT`, `Transposed`, `IsSide`):** `dfsMRV` dipangkas menjadi satu fungsi non-template 4-argumen register (`remRows, cols, d1, d2`) berbasis `uint32_t`, `safeOf` inline, dan `emitD4Tied`/`solveD4Empty` bertanda `noinline`.
  - **Propagasi awal terfokus:** lambda `placeFixed` menyatukan naked single dan hidden single, melewati loop propagasi bila tidak ada single awal, melewati cek `colAllow` saat `remCnt < 5`, serta menunda alokasi `PreplacedSolver` hingga propagasi gagal menyelesaikan papan sepenuhnya.
  - **Jalur cepat 5-row unroll 4-sisi (`dfsFast5`) & direct transform:** menyatukan 5-row unroll $D_4$ (`P = 0`) dan papan longgar (`n >= 8`, `remCnt >= n - 2`) pada 4 sisi papan (baris atas/bawah, kolom kiri/kanan via `vflip` & `transposed`), dengan transformasi langsung saat `pushRaw` dan helper `unpackSols`.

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
    - Papan kosong (`H == 0`) atau lubang jarang (`totalHoles * 8 < n * n` tanpa baris/kolom sangat sempit, `n >= 7`) → gunakan pencarian simetri **$D_4$ dengan 5-row leaf unroll + column-cover forward checking** (`(safe4 | a3 | a2 | a1 | a0) != rem`), tabel 8-bit `ok[r][c]` untuk filter lubang sekaligus 8 orientasi di leaf (`emitD4Leaf` untied fast path + `emitAll8` simultan).
    - Lubang sedang/padat, baris/kolom sempit, atau papan lubang simetris → gunakan **32-bit MRV** (`uint32_t` penuh untuk diagonal tanpa shift 64-bit) + **unit propagation iteratif** (forced row `cnt == 1` & hidden-single column `seen1 & ~seen2`) + **count-2 column branching** (`seen2 & ~seen3` saat `bestCnt > 2`) + **4-row leaf unroll** + **deteksi simetri horizontal/vertikal otomatis** (`hSym`/`vSym` → 2× pruning) + auto-transpose jika kolom lebih sempit dari baris.
  - **Optimasi memori heap & tanpa variabel global (`HolesSolver`):** hasil ditampung dulu di flat staging buffer lokal pada struct `HolesSolver` (`uint8_t buf[14200 * 12]`) di stack `solveHoles` tanpa variabel global atau `static` lokal, lalu `sols.reserve(hs.solCount)` tepat sesuai jumlah solusi — menghilangkan alokasi di dalam hot loop DFS, reallocation doubling, dan fragmentasi heap.
  - Validasi ketat `n` (`1..12`), karakter `.H`, serta cek cepat kolom penuh lubang (`colUnion != mask`).
- **`holes-final.cpp` (Final)**
  - **De-template MRV & pengurangan instansiasi $D_4$:** `dfsMRV` dan `runMRVSym` diubah menjadi fungsi non-template (`6` instansiasi → `2` fungsi); `dfsMRV` selalu menulis lewat `pushRaw` dan transformasi `transposed`/`mirror` diterapkan satu kali saat unpacking via `int tmp[kMaxN]`. `dfsD4` dipangkas dari `4` instansiasi menjadi `2` (`template <bool Filter>` dengan argumen runtime `isSide`), ditambah `noinline` pada `emitD4Tied`, `emitOneOrient`, dan `solveD4` (`657` → `592` baris, compile `0.96s` → `0.74s`, serta menghilangkan 4 warning `-Wmaybe-uninitialized`).
  - **Early pruning `alive` di `dfsD4<true>`:** melacak bitmask orientasi hidup `alive &= ok[r][c]` di baris atas ($r < n - 5$) maupun di dalam 5-row unroll agar cabang mati terpotong sebelum menyentuh leaf, sekaligus menurunkan ambang `useMRV` (`totalHoles * 6 >= n * n` non-simetris, `* 10` simetris).
  - **Pembersihan kode:** helper `safeOf` menggantikan 11 ekspresi mask berulang, penghitungan tunggal `preferCol`, dan perapihan indentasi `struct HolesSolver`.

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
  - **Optimasi memori heap & tanpa variabel global (`StagingBuf`):** hasil dikemas `uint8_t` (`(r << 4) | c`) di flat staging buffer lokal pada stack `solveWalled` (`StagingBuf`, `256 KB` inline dengan fallback dinamis `overflowBuf`), `CompSolver<W>` dialokasikan lokal di `dispatchComp`, grouping komponen via counting-sort stack-only, dan `sols.reserve(totalSols)` tepat sebelum materialisasi sehingga bebas dari variabel global/`static` lokal serta tanpa alokasi heap selama DFS.
- **`walled-final.cpp` (Final)**
  - **Penyederhanaan & batas resmi $N \le 12$:** menyatukan 4 blok scan baris/kolom ke `evalAxis<IsRow, Enum>` (dengan fast-path 1-word pada baris & kolom `rWord`/`cWord`), menyatukan `dfsD4<Corner, Filter>`, menggabungkan pelabelan 4 segmen (`dr`/`dc`) + DSU dalam 1 pass grid, memakai linked-list stack (`head`, `nextV`, `compSize`), 1 loop produk Kartesius umum, `emitSnapshots`, menghapus `uD1`/`uD2`, memakai `allMask`, serta memangkas batas ke `kMaxN = 12`, `kMaxCells = 144`, `kMaxSeg = min(64*W, 72)`, `kMaxDiag = min(64*W, 78)`, dan `W = 1..3` (menghapus `dispatchComp<4>`).
  - **Pruning & optimasi `CompSolver`:** menambahkan `noinline` pada `init`/`greedyLB`/`mergeSmallCliques`/`cliqueCoverStep`, early-exit `greedyLB` + clear `oneHit` selektif, in-place compaction `actR`/`actC`, sibling pruning `nodeUB` & simplicial derajat-2 di `findOpt`, tight-cover (`avail == need`) multi-singleton forcing & pair-kill (`adj[a] & adj[b]`), fast bitset `cliqueCoverStep` (gated `bp.nodeUB > need && cand.popcount() <= 4 * need`), dan unroll `need == 3` untuk semua $W$.
  - **Fast path bitmask 32-bit untuk papan pinggir/sumbu tak terpecah:** jika seluruh baris/kolom/diagonal tak terpecah (`num[0..3]` cocok dengan garis aktif), pakai `solveD4<true>`; jika minimal satu sumbu tak terpecah (`allR && num[0] == n` atau `allC && num[1] == n`), pakai `solveBitmaskAxis` (DFS 32-bit dengan reset ray di sel tembok `& a`), memangkas kasus 1 tembok di pinggir `N=12` `(0,0)` dari `~44.94 ms` menjadi `~5.82 ms` (dan kasus `W=2` 150 ribu solusi dari `~123.32 ms` menjadi `~18.42 ms`).

---

## Perbandingan Singkat (Versi Terbaru)

| Kasus | File Default / Final | Teknik Utama | Return Type |
|-------|----------------------|--------------|-------------|
| Normal | `normal/normal-v3.cpp` | Simetri $D_4$ + `uint32_t` bitmask + stack-only | `vector<vector<int>>` |
| Pre-placed | `preplaced/preplaced-final.cpp` | Nol template ($N \le 12$), `dfsMRV` 4-argumen, `dfsFast5` 4-sisi, `placeFixed`, flat buffer | `vector<vector<int>>` |
| Holes | `holes/holes-final.cpp` | De-template MRV + unit prop, `dfsD4<Filter>` + early pruning `alive`, flat staging buffer | `vector<vector<int>>` |
| Walled | `walled/walled-final.cpp` | Bitset MIS 2-pass (`evalAxis`) + `cliqueCoverStep` + pair-kill + `solveD4<true>`/`solveBitmaskAxis` + `StagingBuf` | `vector<vector<pair<int,int>>>` |

Kasus 1–3 mengembalikan **satu kolom per baris** (`solution[r]` = kolom ratu di baris `r`). Kasus 4 mengembalikan **daftar posisi `(row, col)`** karena satu baris bisa kosong atau berisi lebih dari satu ratu.
