# Algoritma Final 

1. **Walled** — [walled-final.cpp](walled/walled-final.cpp)
2. **Holes** — [holes-final.cpp](holes/holes-final.cpp)
3. **Pre-placed** — [preplaced-final.cpp](preplaced/preplaced-final.cpp) 

---

## Daftar Isi

- [Glosarium Algoritma dan Istilah](#glosarium-algoritma-dan-istilah)
  - [Algoritma dan Teknik Optimasi](#algoritma-dan-teknik-optimasi)
  - [Istilah dan Notasi](#istilah-dan-notasi)
- [Bagian 1 — Kasus Walled (`walled-final.cpp`)](#bagian-1--kasus-walled-walled-finalcpp)
  - [1.1 Abstraksi Algoritma](#11-abstraksi-algoritma)
  - [1.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi](#12-algoritma-yang-digunakan-konsep-cara-kerja-dan-referensi)
  - [1.3 Flowchart Algoritma (`walled-final.cpp`)](#13-flowchart-algoritma-walled-finalcpp)
  - [1.4 Analisis Kompleksitas Waktu](#14-analisis-kompleksitas-waktu)
  - [1.5 Analisis Kompleksitas Ruang](#15-analisis-kompleksitas-ruang)
- [Bagian 2 — Kasus Holes (`holes-final.cpp`)](#bagian-2--kasus-holes-holes-finalcpp)
  - [2.1 Abstraksi Algoritma](#21-abstraksi-algoritma)
  - [2.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi](#22-algoritma-yang-digunakan-konsep-cara-kerja-dan-referensi)
  - [2.3 Flowchart Algoritma (`holes-final.cpp`)](#23-flowchart-algoritma-holes-finalcpp)
  - [2.4 Analisis Kompleksitas Waktu](#24-analisis-kompleksitas-waktu)
  - [2.5 Analisis Kompleksitas Ruang](#25-analisis-kompleksitas-ruang)
- [Bagian 3 — Kasus Pre-placed (`preplaced-final.cpp`)](#bagian-3--kasus-pre-placed-preplaced-finalcpp)
  - [3.1 Abstraksi Algoritma](#31-abstraksi-algoritma)
  - [3.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi](#32-algoritma-yang-digunakan-konsep-cara-kerja-dan-referensi)
  - [3.3 Flowchart Algoritma (`preplaced-final.cpp`)](#33-flowchart-algoritma-preplaced-finalcpp)
  - [3.4 Analisis Kompleksitas Waktu](#34-analisis-kompleksitas-waktu)
  - [3.5 Analisis Kompleksitas Ruang](#35-analisis-kompleksitas-ruang)
- [Daftar Referensi](#daftar-referensi)

---

## Ringkasan Versioning

| Kasus | v1 (Baseline) | v2 | v3 | v4 |
|-------|---------------|----|----|----|
| **Normal** | `normal/normal-v1.cpp`<br>Bitwise backtracking + debug snapshots | `normal/normal-v2.cpp`<br>Simetri $D_4$ + `uint64_t` | `normal/normal-v3.cpp` **(default)**<br>`uint32_t` + stack-only + skip corner dedup | — |
| **Pre-placed** | `preplaced/preplaced-v1.cpp`<br>Row-by-row + `pCols` + debug snapshots | `preplaced/preplaced-v2.cpp` **(default)**<br>MRV + forward checking + stack-only | — | — |
| **Holes** | `holes/holes-v1.cpp`<br>Row-by-row + `fMask` + debug snapshots | `holes/holes-v2.cpp` **(default)**<br>MRV + forward checking + stack-only | — | — |
| **Walled** | `walled/walled-v1.cpp`<br>Row subset + raycast `hits()` + `rowMax` | `walled/walled-v2.cpp`<br>Segment ID $O(1)$ + shortest-first + `availRest` | `walled/walled-v3.cpp`<br>Fixed stack array `uint8_t` (minim heap) | `walled/walled-v4.cpp` **(default)**<br>Dynamic MRV + `initGreedy()` + validasi `.W` |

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

## Kasus 3 — Holes (`holes-v1` .. `holes-v2`)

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
- **`holes-v2.cpp` (Default)**
  - Upgrade ke **MRV (Minimum Remaining Values / Fail-First)** + **forward checking** dengan `rowAllowed[32]` (`uint32_t`) dan diagonal `uint64_t`.
  - Early exit saat preprocessing jika ada baris yang seluruhnya lubang (`!allow`).
  - Memangkas dead end lebih awal karena baris paling sempit (paling banyak lubang / ancaman) dieksplorasi dulu; stack-only (`int cur[32]`).

---

## Kasus 4 — Walled (`walled-v1` .. `walled-v4`)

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

### Optimasi Utama (`walled-v2` .. `walled-v4`)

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
- **`walled-v4.cpp` (Default)**
  - Ganti pengurutan segmen statis menjadi **dynamic MRV**: di tiap node DFS, pilih segmen belum diproses (`!segDone[s]`) dengan jumlah sel aman paling sedikit.
  - Tambah **greedy MRV warm-start (`initGreedy`)** untuk mendapatkan lower bound `bestCnt` awal sebelum DFS berjalan sehingga pruning langsung agresif sejak awal.
  - Kembalikan validasi ketat karakter grid `.W` (`find_first_not_of(".W")`).

---

## Perbandingan Singkat (Versi Terbaru)

| Kasus | File Default | Teknik Utama | Return Type |
|-------|-------------|--------------|-------------|
| Normal | `normal/normal-v3.cpp` | Simetri $D_4$ + `uint32_t` bitmask + stack-only | `vector<vector<int>>` |
| Pre-placed | `preplaced/preplaced-v2.cpp` | Bitmask + MRV + forward checking + stack-only | `vector<vector<int>>` |
| Holes | `holes/holes-v2.cpp` | `rowAllowed` bitmask + MRV + forward checking | `vector<vector<int>>` |
| Walled | `walled/walled-v4.cpp` | Segment ID $O(1)$ + dynamic MRV + greedy bound | `vector<vector<pair<int,int>>>` |

Kasus 1–3 mengembalikan **satu kolom per baris** (`solution[r]` = kolom ratu di baris `r`). Kasus 4 mengembalikan **daftar posisi `(row, col)`** karena satu baris bisa kosong atau berisi lebih dari satu ratu.
