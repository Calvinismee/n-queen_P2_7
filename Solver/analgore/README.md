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

## Glosarium Algoritma dan Istilah

### Algoritma dan Teknik Optimasi

| Algoritma / Teknik | Dipakai di | Penjelasan Singkat |
|--------------------|-----------|--------------------|
| **Bitwise Pruning (Bitmask)** (`uint32_t`, `BS<W>`) | Semua kasus | Pencarian rekursif yang menyimpan ancaman kolom dan diagonal pada bitmask sehingga sel aman dihitung dalam $O(1)$ lewat operasi bitwise (`~(cols \| d1 \| d2)`) dan langsung memangkas cabang buntu. |
| **Simetri $D_4$ & Early Pruning `alive`** | `walled-final`, `holes-final`, `preplaced-final` | Memanfaatkan 8 simetri papan persegi (4 rotasi × 2 flip) untuk mencari sekitar $1/8$ ruang pencarian kanonik. Pada `holes-final` dan `walled-final`, masker 8-bit `alive` memangkas cabang segera saat seluruh orientasi terhalang `H`/`W`. |
| **Simetri Cermin Parsial & Auto-Transpose** | `holes-final`, `preplaced-final` | Mendeteksi simetri refleksi horizontal/vertikal pada papan berkendala untuk memotong setengah ruang cabang awal, serta memutar papan ($r \leftrightarrow c$) jika sumbu kolom lebih sempit untuk bercabang. |
| **MRV (*Minimum Remaining Values* / *Fail-First*) & *Count-2 Column Branching*** | Semua kasus | Memilih variabel (baris, kolom, atau segmen) dengan jumlah sel aman paling sedikit agar kegagalan terdeteksi sedini mungkin. Di `holes-final` & `preplaced-final`, jika semua baris memiliki $> 2$ opsi tetapi ada kolom beropsi tepat $2$, pencabangan berpindah ke kolom tersebut. |
| ***Forward Checking* & *Column-Cover Pruning*** | `holes-final`, `preplaced-final` | Memeriksa domain baris/kolom tersisa tepat setelah penempatan ratu; jika ada baris kosong atau kolom tak ter-cover `(seen1 \| cols != mask)` (termasuk pengecekan 5 baris terakhir), cabang langsung dihentikan. |
| ***Unit Propagation* (*Naked Singles* & *Hidden Singles*)** | `holes-final`, `preplaced-final` | Menempatkan ratu secara iteratif tanpa rekursi ketika sebuah baris hanya memiliki $1$ sel aman (*naked single*) atau sebuah kolom hanya tersedia pada $1$ baris (*hidden single*, `seen1 & ~seen2`). |
| ***Leaf Unrolling*** | Semua kasus | Mengganti rekursi pada kedalaman akhir kecil ($1$–$5$ baris tersisa di `holes-final`/`preplaced-final` termasuk `dfsFast5` 4-sisi, serta `need == 1..3` di `walled-final`) dengan loop bitmask langsung untuk menghilangkan overhead panggilan fungsi dan scan MRV. |
| **Segmentasi Garis 4-Arah & DSU (*Union-Find*)** | `walled-final` | Memecah sel bebas `.` menjadi segmen baris, kolom, dan dua diagonal yang terputus oleh tembok `W` dalam satu lintasan, lalu memisahkannya menjadi komponen konflik independen via DSU (*path halving*); komponen berukuran $1$ langsung dipaksa masuk solusi. |
| **Bitset MIS 2-Pass (`findOpt`/`enumOpt`) & Warm-Start *(1,2)-swap*** | `walled-final` | Memodelkan komponen berdinding sebagai *Maximum Independent Set* (MIS) pada graf bitset `BS<W>`: 3 heuristik greedy + local search *(1,2)-swap* mencari batas bawah awal, `findOpt` membuktikan ukuran maksimum $k^*$, dan `enumOpt` mencacah semua solusi berukuran $k^*$. |
| **Kernelisasi Graf (*Simplicial Forcing*, *Isolated Folding*, *Tight-Cover Pair-Kill*)** | `walled-final` | Mereduksi simpul *simplicial* (derajat $\le 1$, segitiga derajat $2$, atau tetangga satu segmen), memfaktorkan simpul/sisi terisolasi menjadi grup biner `gOpts`, serta memaksa segmen ukuran $1$ dan mencoret `adj[a] & adj[b]` pada segmen ukuran $2$ saat `avail == need`. |
| ***Clique-Merge* & *Greedy Clique-Cover Upper Bound*** | `walled-final` | Menggabungkan segmen kecil menjadi clique bersama (`mergeSmallCliques`) dan menyusun partisi clique serakah bitset (`cliqueCoverStep`) untuk memperoleh batas atas jumlah ratu yang jauh lebih ketat daripada sekadar jumlah segmen aktif. |
| ***Bitmask Unsplit-Axis* (`solveBitmaskAxis`)** | `walled-final` | Jalur cepat 32-bit untuk papan berdinding di mana minimal satu sumbu tidak terpecah tembok, dengan mereset masker serangan pada posisi tembok (`& a`) per langkah baris/kolom. |
| ***Local Staging Buffer* & *Late Allocation*** | Semua kasus | Menulis solusi mentah ke buffer stack lokal (`buf[14200 * 12]` atau `StagingBuf` $256\text{ KB}$) tanpa alokasi heap di tengah DFS dan baru mengalokasikan `vector` hasil satu kali via `reserve(...)` (serta menunda alokasi struct besar bila kasus tuntas di propagasi/validasi awal), tanpa variabel global mutable. |

### Istilah dan Notasi

| Istilah / Notasi | Arti |
|------------------|------|
| **$N$** | Ukuran dimensi papan catur ($N \times N$, rentang kompetisi $1 \le N \le 12$). |
| **$P$** | Jumlah ratu awal (*pre-placed queens*) yang posisinya sudah dikunci sebelum pencarian dimulai (kasus Pre-placed). |
| **`.` / `W` / `H`** | Karakter sel papan: `.` adalah sel bebas, `W` adalah tembok yang memblokir ratu dan serangan (Walled), dan `H` adalah lubang yang melarang penempatan ratu tetapi tetap ditembus serangan (Holes). |
| **$K$ / $\|V\|$** | Jumlah sel bebas `.` pada seluruh papan ($\|V\|$) atau dalam satu komponen terhubung graf konflik ($K$) pada kasus Walled. |
| **$W$ (`BS<W>`)** | Jumlah word 64-bit per bitset pada `CompSolver<W>` ($W \in \{1, 2, 3\}$ untuk komponen dengan $K \le 64W \le 192$, dengan batas papan $K \le 144$). |
| **$k^*$** | Jumlah maksimum ratu yang dapat ditempatkan pada suatu papan atau komponen (pada Holes & Pre-placed yang valid selalu $k^* = N$; pada Walled bisa $< N$, $= N$, atau $> N$). |
| **$S$ / $S_{\text{comp}}$ / $S_{\max}$** | Jumlah total solusi optimal yang dikembalikan ($S$), jumlah solusi optimal pada satu komponen Walled ($S_{\text{comp}}$), dan batas maksimum solusi ($S_{\max} = 14.200$ untuk papan $N = 12$ standar). |
| **$T_{\text{nodes}}$** | Banyaknya simpul (*node*) yang dikunjungi pada pohon pencarian Branch-and-Bound / Backtracking (lebih kecil jauh dibanding ukuran ruang naif karena pemangkasan). |
| **`cols`, `d1`, `d2`** | Bitmask 32-bit yang masing-masing melacak kolom terisi, diagonal utama ($r - c$), dan diagonal sekunder ($r + c$) yang sedang terancam. |
| **Orbit Simetri & Kanonik** | Kumpulan penempatan setara hasil rotasi/refleksi $D_4$ dari satu solusi dasar; perwakilan tunggal yang dipilih berdasar urutan leksikografis terkecil disebut *kanonik*. |
| **Produk Kartesius** | Penggabungan setiap kombinasi solusi optimal antar komponen graf yang saling independen pada kasus Walled untuk membentuk seluruh himpunan solusi global. |
| ***Sibling Pruning*** | Pemangkasan sisa cabang saudara ketika batas bawah `bestCnt` naik (mis. mencapai `curCnt + nodeUB`) atau sudah menyentuh `initUB` pada `findOpt`. |
| ***Reallocation Doubling*** | Realokasi otomatis berlipat dua pada `std::vector` ketika kapasitas penuh; dihindari lewat `reserve(...)` dan `StagingBuf` agar penggunaan heap terprediksi. |

---

## Bagian 1 — Kasus Walled (`walled-final.cpp`)

### 1.1 Abstraksi Algoritma

Diberikan papan berukuran $N \times N$ ($1 \le N \le 12$) berupa matriks karakter `.` (sel bebas) dan `W` (tembok). Dua sel bebas $(r_1, c_1)$ dan $(r_2, c_2)$ saling menyerang jika dan hanya jika keduanya berada pada **segmen maksimal yang sama** (baris, kolom, diagonal utama $r - c$, atau diagonal sekunder $r + c$) tanpa terhalang sel `W`.

- **Tujuan:** Menemukan nilai maksimum $k^*$ jumlah ratu yang dapat ditempatkan sekaligus pada sel `.` tanpa ada dua ratu yang saling menyerang, lalu mengembalikan **seluruh** himpunan penempatan valid berukuran tepat $k^*$ sebagai `vector<vector<pair<int, int>>>`.
- **Formulasi Graf:** Setiap sel bebas $v \in V$ ($|V| \le N^2$) dimodelkan sebagai simpul pada graf konflik $G = (V, E)$, dengan sisi $(u, v) \in E$ jika $u$ dan $v$ berbagi salah satu dari 4 jenis segmen garis. Masalah ini ekuivalen dengan mencari **semua Maximum Independent Set (MIS)** pada $G$.
- **Arsitektur Dispatch Bertingkat:**
  1. Kasus penuh tembok ($|V| = 0$) langsung mengembalikan 1 solusi kosong `{}`.
  2. Papan kosong ($|V| = N^2, N \ge 4$) memakai pencarian simetri $D_4$ 32-bit (`solveD4<false>`).
  3. Papan berdinding tanpa pemecahan sumbu maupun diagonal (`allR && allC && num[0..3]` tak terpecah) memakai $D_4$ terfilter (`solveD4<true>`).
  4. Papan berdinding dengan minimal satu sumbu tak terpecah (`allR && num[0] == n` atau `allC && num[1] == n`) memakai DFS bitmask 32-bit dengan reset ray di tembok (`solveBitmaskAxis`).
  5. Papan berdinding umum dipecah menjadi komponen terhubung graf $G$ via Union-Find, lalu tiap komponen diselesaikan oleh solver MIS bitset 2-pass `CompSolver<W>` ($W \in \{1, 2, 3\}$ untuk $K \le 64W$) dan digabung lewat produk Kartesius.

### 1.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi

1. **Segmentasi Garis 4-Arah & DSU Satu Lintasan (`solveWalled`)**
   - Dalam satu sapuan *row-major*, setiap sel `.` melihat tepat 4 tetangga pendahulu `(0,-1)`, `(-1,0)`, `(-1,-1)`, `(-1,+1)` untuk memberi ID segmen baris, kolom, diagonal utama, dan diagonal sekunder (`id[4]`), sekaligus menyatukan simpul yang berbagi segmen menggunakan *Disjoint Set Union* (*path halving*, `find`/`unite`).
   - Komponen berukuran $K = 1$ (sel terisolasi penuh) langsung masuk array `forced[]` karena pasti terpilih di setiap MIS; komponen dengan $K \ge 2$ dikelompokkan ke linked-list statis di stack (`head`, `nextV`, `compSize`).
   - **Referensi:** Cormen et al. (CLRS, 2022) Bab 19; Tarjan (1975) untuk kompleksitas DSU $O(\alpha(V))$ per operasi.

2. **Fast Path Bitmask 32-bit (`solveD4<Filter>`, `solveBitmaskAxis`)**
   - Saat tidak ada tembok atau tembok hanya memutus di ujung tanpa memecah sumbu/diagonal, $k^* = N$ (jika ada solusi berukuran $N$), sehingga pencacahan MIS menyusut menjadi pencarian permutasi N-Queens dengan filter posisi `ok[r][c]` ($D_4$) atau reset masker serangan pada sel tembok (`(cols | bit) & a`, `((d1 | bit) & a) << 1`, `((d2 | bit) & a) >> 1`).
   - Karena tembok menghentikan serangan baris/kolom dan diagonal secara lokal sebelum melangkah ke baris berikutnya, operasi `& a` pada proyeksi diagonal dan kolom memodelkan blokade tembok secara eksak dalam $O(1)$ per langkah.
   - **Referensi:** Richards (1997) TR-433 untuk proyeksi bitmask diagonal; Gent, Petrie & Puget (2006) untuk pemecahan simetri $D_4$.

3. **Bitset Graph MIS (`BS<W>`) & Warm-Start Multi-Strategi (`greedyLB`)**
   - Setiap komponen berukuran $K \le 143$ dipetakan ke bitset berlebar $W \in \{1, 2, 3\}$ word 64-bit (`adj[u]`, `nonAdj[u]`, `rMask[s]`, `cMask[s]`).
   - `greedyLB` membangun solusi awal melalui 3 heuristik (min-degree global, min-segment baris, min-segment kolom) lalu memperbaiki masing-masing dengan pencarian lokal **(1,2)-swap**: mencari simpul terpilih $u \in S$ yang dapat ditukar dengan dua simpul tak bertetangga $a, b \in \text{oneHit}[u]$ agar ukuran himpunan bebas bertambah $+1$. Pencarian berhenti segera jika `cnt >= initUB`.
   - **Referensi:** Andrade, Resende & Werneck (2012) untuk *(1,2)-swap* local search pada Maximum Independent Set; San Segundo et al. (2011) untuk operasi ketetanggaan bit-paralel BBMC.

4. **Branch-and-Bound 2-Pass (`findOpt` & `enumOpt`) + Reduksi & Clique-Cover Bound**
   - **Pass 1 (`findOpt`):** membuktikan apakah terdapat himpunan bebas berukuran $> \text{bestCnt}$ (`need = bestCnt - curCnt + 1`), berhenti awal begitu `bestCnt >= initUB` atau `curCnt + bp.nodeUB <= bestCnt` (*sibling pruning*).
   - **Pass 2 (`enumOpt`):** mengenumerasi seluruh himpunan bebas berukuran tepat `bestCnt`, dengan *leaf unrolling* untuk `need == 1`, `need == 2`, dan `need == 3` (`cand.popcount() <= 13`).
   - **Kernelisasi & Reduksi (`evalAxis<IsRow, Enum>`):**
     - *Simplicial forcing* pada `findOpt`: simpul pada segmen ukuran 1 yang berderajat $\le 1$, derajat 2 yang bertetangga (membentuk segitiga), atau seluruh tetangganya berada di satu segmen tegak lurus (`nu.isSubsetOf(oMask[oIdx[u]])`) pasti dapat dipilih secara optimal.
     - *Isolated vertex & isolated edge folding* pada `enumOpt`: simpul derajat 0 di baris beropsi 1 langsung dipilih; pasangan simpul derajat 1 saling bertetangga (`isoEU`, `isoEV`) difaktorkan menjadi grup pilihan biner `gOpts` (`2^nGroups` solusi dalam satu daun).
     - *Tight-cover pair-kill*: ketika `avail == need`, semua segmen ukuran 1 wajib dipilih (`scSU`) dan sel kandidat yang menyerang kedua ujung segmen ukuran 2 (`adj[a] & adj[b]`) dicoret langsung karena salah satu dari $\{a, b\}$ pasti terpilih.
     - *In-place segment compaction*: daftar segmen aktif `actR`/`actC` dipadatkan di tempat ke `nextR`/`nextC` di setiap iterasi.
   - **Clique-Merge & Greedy Clique-Cover Upper Bound (`mergeSmallCliques`, `cliqueCoverStep`):**
     - Segmen kecil (ukuran 1 dan 2) digabungkan menjadi clique yang lebih besar agar jumlah clique `ar.merged` / `ac.merged` menjadi batas atas yang lebih ketat daripada sekadar jumlah segmen aktif.
     - Saat `bp.nodeUB > need && cand.popcount() <= 4 * need`, `cliqueCoverStep` menyusun partisi clique serakah berbasis bitset pada subgraf kandidat; bila jumlah clique $< \text{need}$ cabang dipangkas, dan bila clique terkecilnya mengalahkan cabang baris/kolom, pencabangan berpindah ke clique tersebut.
   - **Referensi:** Tomita & Seki (2003) untuk batas atas pewarnaan/clique-cover serakah; Lamm et al. (2017) untuk reduksi simpul simplicial & isolasi pada MIS; Haralick & Elliott (1980) untuk fail-first/MRV.

### 1.3 Flowchart Algoritma (`walled-final.cpp`)

#### Level Abstraksi (Logika Algoritma)

<img src="walled/walled-abs.png" />

#### Level Implementasi
<img src="walled/walled-fc.png" />


### 1.4 Analisis Kompleksitas Waktu

![Screenshot Leaderboard Waktu - Walled](./assets/leaderboard-time-walled.png)


Misalkan $V \le N^2$ jumlah sel bebas, $K \le 143$ ukuran komponen non-trivial terbesar, $W = \lceil K / 64 \rceil \in \{1, 2, 3\}$, $k^*$ jumlah ratu optimal, $T_{\text{nodes}}$ total simpul pohon pencarian (`findOpt` + `enumOpt`), dan $S$ total solusi optimal.

1. **Best Case — $\Theta(N^2)$**
   - Terjadi saat papan penuh tembok (`totalWalls == N*N`), papan seluruhnya komponen terisolasi ukuran $1$ (mis. pola papan catur $50\%$ tembok sehingga $V$ simpul langsung masuk `forced[]`), atau saat batas bawah awal `greedyLB()` sudah menyamai batas atas awal `initUB` pada komponen kecil/terpecah dengan $S = 1$.
   - Preprocessing 1-pass grid + DSU memakan $O(N^2 \cdot \alpha(V)) = O(N^2)$, dan materialisasi 1 solusi memakan $O(k^*)$.

2. **Average Case — $O\!\left(N^2 + \sum_c \left(T_{\text{nodes},c} \cdot W_c \cdot \text{seg}_c + S_c \cdot k_c^*\right) + S \cdot k^*\right)$**
   - Pada papan berdinding acak ($10$–$45$ tembok, $N = 11..12$), rata-rata hanya ada 1 komponen besar ($W = 2$ atau $3$) dengan banyak segmen terputus yang langsung dikunci oleh *simplicial forcing*, *tight-cover pair-kill*, dan *clique-merge* MRV.
   - `greedyLB()` hampir selalu mencapai nilai optimal $k^*$ sebelum `findOpt` mulai, sehingga `findOpt` hanya bertugas membuktikan tidak adanya solusi $k^* + 1$ dengan cabang sempit.
   - Untuk kasus dinding pinggir/sumbu tak terpecah, `solveBitmaskAxis` dan `solveD4<true>` berjalan dalam $O(T_{\text{bitmask}} + S \cdot N)$ dengan biaya per node $O(1)$ bitops 32-bit, jauh lebih cepat daripada overhead scan segmen $O(W \cdot \text{seg})$ pada graf umum.

3. **Worst Case — $O\!\left(N^2 + b^{k^*} \cdot W \cdot N_{\text{seg}} + S \cdot k^*\right)$ (teoretis $O^*(2^V)$ / eksponensial pada graf MIS umum)**
   - Mencari MIS pada graf konflik N-Queens berdinding bersifat **NP-hard** (dan pencacahan seluruh solusi optimal **#P-hard**, sejajar dengan kompleksitas *N-Queens Completion* oleh Gent, Jefferson & Nightingale, 2017).
   - Secara longgar tanpa pruning, setiap sel bisa dipilih atau tidak ($2^V$), namun karena dibatasi oleh pencabangan per klik (`branchMask` dari segmen/klik terpendek di mana paling banyak 1 simpul dipilih plus 1 cabang *skip*), kedalaman rekursi dibatasi oleh jumlah klik aktif dan jumlah ratu $k^* \le \min(\text{numR}, \text{numC}, \text{numD1}, \text{numD2}) \le 2N$. Dengan faktor pencabangan efektif $b \approx \text{clqSz} + 1$, waktu kasus terburuk adalah $O(T_{\text{nodes}} \cdot W \cdot N_{\text{seg}} + S \cdot k^*)$ dengan operasi bitset per segmen hanya membutuhkan $O(W) \le 3$ instruksi 64-bit.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan | Kelebihan | Kekurangan |
   |------------|-----------|------------|
   | **Baseline `walled-v1` (row-subset + raycast `hits()`)** | Kode sederhana (~100 baris), tanpa struktur graf. | Cek konflik $O(N)$ per kandidat, enumerasi subset baris eksponensial $O(2^N)$, tanpa dekomposisi komponen maupun MRV; sangat lambat pada $N \ge 10$. |
   | **Per-segmen MRV + array `usedCol/D1/D2` (`walled-v4`)** | Cek konflik $O(1)$, stack-only, ada `initGreedy`. | Tidak memecah komponen terhubung, tidak punya 2-pass (`findOpt` terus membuang vektor kandidat saat `bestCnt` naik), tidak punya clique-merge/pair-kill/simplicial forcing. |
   | **ILP / MaxSAT Solver** | Batas atas relaksasi LP kuat pada graf padat. | Overhead konstruksi model & solver eksternal besar, tidak diizinkan oleh aturan library standar + `"nqueens.h"`, dan pencacahan *all-optimal solutions* lambat. |
   | **Final `walled-final.cpp` (Bitset MIS 2-pass + Bitmask Fast Path)** | Komponen terpisah (kompleksitas penjumlahan), operasi konflik $O(W \le 3)$ word, clique-merge + clique-cover + pair-kill pruning ketat, dan jalur cepat 32-bit untuk tembok tepi. | Ukuran kode lebih panjang (`1.105` baris) dan waktu kompilasi lebih tinggi (`2.88s`) dibanding `v1`–`v4`. |

5. **Hasil Run di Komputer Lokal** (`g++ -O2 -std=c++17`, CPU lokal, verifikasi 663 kasus uji acak `N=1..12` + ASan/UBSan lolos 100%):
   - Waktu kompilasi objek (`g++ -O2 -c`): **`2.88s`** (0 warning).
   - Suite 14 papan berat (`verify.cpp bench`, $N = 11..12$, $W = 0..44$): **`153.10 ms`** (turun dari `293.77 ms` sebelum refactor akhir; `N=12 W=2 s=3` dengan `150.416` solusi turun dari `123.32 ms` → **`18.42 ms`**).
   - Uji tembok pinggir $N = 12$:
     - 1 tembok di `(0,0)` (`13.700` solusi): **`5.82 ms`** (sebelum fast-path: `44.94 ms`).
     - 1 tembok di `(0,1)..(0,5)` (`27.308`–`78.789` solusi): **`8.94–16.63 ms`** (sebelumnya `45.94–107.78 ms`).
     - 2 tembok pojok `(0,0)+(0,11)` (`13.200` solusi): **`4.66 ms`** (sebelumnya `28.93 ms`).

6. **Hasil Run Submission di Web Leaderboard**
   - Uji kasus pinggir $N=12$ (`13.700` papan, 12 ratu) sebelum fast-path bitmask: **`30.6 ms`** best time (median `31.0 ms`), memori total **`1.645 MB`** (`1.69 KB` static, `183.80 KB` stack, `1.464 MB` heap).
   - Hasil submission `walled-final.cpp` pada 27 test case web leaderboard: `[Isi hasil submission final di web leaderboard]`.

### 1.5 Analisis Kompleksitas Ruang

![Screenshot Leaderboard Memori - Walled](./assets/leaderboard-memory-walled.png)
> *Catatan: Ganti path gambar di atas dengan tangkapan layar leaderboard memori aktual setelah submission.*

1. **Best Case — $\Theta(N)$ stack + $\Theta(S \cdot k^*)$ output** (atau $\Theta(1)$ untuk $K \le 1$)
   - *Pemicu:* Tidak ada dinding (`wallCount == 0`) atau seluruh komponen non-trivial berukuran $1$ sel.
   - **Static:** $O(1)$ — nol variabel global mutable (`nm` bersih); konstanta `kMaxN = 12`, `kMaxCells = 144`, `dr`, `dc` di segmen read-only ($< 2\text{ KB}$).
   - **Stack / Auxiliary:** `StagingBuf` ($256\text{ KB}$ `inlineBuf[262144]` pada stack `solveWalled`) + array grid kecil ($< 4\text{ KB}$). Jika `wallCount == 0`, langsung ditangani `solveD4` tanpa instansiasi `CompSolver<W>`; frame rekursi kedalaman $\le N \le 12$ ($< 1\text{ KB}$). `overflowBuf` di heap tetap $0$ byte.
   - **Output / Heap:** $\Theta(S \cdot k^*)$ dengan satu kali `sols.reserve(totalSols)` dan `reserve(totalQueens)` per solusi (untuk $K=0$ atau $k^*=0$: $0$ byte).

2. **Average Case — $\Theta(K^2 / 64 + \text{InlineBuf} + S \cdot k^*)$ dengan batas stack $O(1)$ untuk $N \le 12$**
   - *Pemicu:* Papan memiliki dinding yang menyisakan 1–2 komponen non-trivial dengan $W \in \{2, 3\}$ dan hasil komponen muat di `StagingBuf` ($\le 256\text{ KB}$).
   - **Static:** $O(1)$ ($< 2\text{ KB}$ read-only).
   - **Stack / Auxiliary:** `StagingBuf` ($256\text{ KB}$) + satu instance `CompSolver<W>` aktif (dialokasikan di `dispatchComp<W>` bertanda `noinline` sehingga frame komponen sebelumnya langsung dilepas sebelum komponen berikutnya berjalan). Untuk $W=2..3$: `adj`, `nonAdj`, `suffixMask` ($3 \times 64W \times 8W \approx 6{,}1$–$13{,}8\text{ KB}$), `rMask`/`cMask`/`scMem`/`scAdj` ($\le 6{,}9\text{ KB}$), dan frame rekursi `findOpt`/`enumOpt` kedalaman $k^* \le 24$ ($\approx 220$ byte/frame $\le 5{,}3\text{ KB}$). Total stack $\approx 280$–$295\text{ KB}$; `overflowBuf` heap $= 0$ byte selama DFS.
   - **Output / Heap:** $\Theta(S \cdot k^*)$ dialokasikan tepat setelah `totalSols` diketahui via `sols.reserve(totalSols)` tanpa *reallocation doubling*.

3. **Worst Case — $\Theta(K^2 / 64 + S_{\text{comp}} \cdot k^* + S \cdot k^*)$**
   - *Pemicu:* Papan dengan banyak segmen bebas (mis. beberapa dinding horizontal/vertikal atau $K \le 143$ dengan $W = 3$) yang menghasilkan jumlah solusi optimal komponen $S_{\text{comp}}$ sangat besar sehingga melampaui `inlineBuf` ($256\text{ KB}$).
   - **Static:** $O(1)$ ($< 2\text{ KB}$ read-only).
   - **Stack / Auxiliary:** $\approx 295\text{ KB}$ maksimum di stack (`StagingBuf` + `CompSolver<3>` + 24 level rekursi `nextR[72]`/`nextC[72]`/`AxisRes`). Ketika byte terkompresi $> 256\text{ KB}$, `StagingBuf` berpindah ke `overflowBuf` di heap dengan pertumbuhan geometris kelipatan $2$: $\Theta(S_{\text{comp}} \cdot k^*)$ byte (tetap $O(1)$ secara asimtotik jika $N$ konstan, namun dominan terhadap ukuran output $S_{\text{comp}}$).
   - **Output / Heap:** $\Theta(S \cdot k^*)$ setelah perkalian Cartesian antar komponen direalisasikan ke `sols` menggunakan `reserve`.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan Memori | Kelebihan | Kekurangan |
   |-------------------|-----------|------------|
   | **Direct `push_back` ke `vector<vector<pair<int,int>>>` saat DFS** | Tidak butuh buffer `256 KB` di stack. | Memicu puluhan hingga ratusan ribu alokasi heap kecil selama DFS & reallocation doubling (tinggi di metrik WASM heap). |
   | **`vector<vector<uint8_t>>` untuk grouping komponen** | Kode sangat singkat. | Banyak alokasi heap kecil di awal `solveWalled`. |
   | **Matriks ketetanggaan `bool adj[K][K]`** | Akses acak $O(1)$ per pasangan. | $144^2 \approx 20{,}7\text{ KB}$ per salinan, tidak bisa melakukan irisan himpunan $O(W)$ paralel. |
   | **Final `walled-final.cpp` (`StagingBuf` + `BS<W>` + linked-list stack)** | Nol alokasi heap selama pengelompokan komponen dan selama DFS (`overflowBuf` hanya fallback saat $> 256\text{ KB}$); setiap solusi dikemas $1$ byte/ratu `(r << 4) \| c` sebelum materialisasi akhir. | Membutuhkan frame stack awal $\sim 260\text{–}300\text{ KB}$ karena `inlineBuf` dan `CompSolver<W>`. |

---

## Bagian 2 — Kasus Holes (`holes-final.cpp`)

### 2.1 Abstraksi Algoritma

Diberikan papan $N \times N$ ($1 \le N \le 12$) berisi sel bebas `.` dan lubang `H`. Ratu **tidak boleh** ditempatkan di sel `H`, tetapi garis serangan ratu (kolom dan kedua diagonal) **tetap menembus** sel `H`.

- **Tujuan:** Menempatkan tepat $N$ ratu (1 ratu per baris dan 1 ratu per kolom) pada sel `.` tanpa saling menyerang, lalu mengembalikan **semua** solusi valid sebagai `vector<vector<int>>` (`sol[r] = c`).
- **Arsitektur Dispatch Adaptif (`solveHoles`):**
  1. Validasi cepat: jika ada baris seluruhnya lubang (`!allow`) atau kolom seluruhnya lubang (`colUnion != mask`), langsung return `{}`.
  2. $N = 1$: langsung kembalikan `{{0}}`; $N \in \{2, 3\}$: langsung return `{}`; $N \le 6$: langsung jalankan `dfsMRV`.
  3. Papan kosong (`totalHoles == 0`): jalankan `solveD4<false>` (pencarian simetri $D_4$ tanpa filter lubang).
  4. Papan berlubang ($N \ge 7$):
     - Hitung kepadatan lubang, jumlah baris/kolom sempit (`pr <= 3`), dan simetri cermin horizontal/vertikal (`hSym`, `vSym`).
     - Jika lubang jarang dan tidak ada baris/kolom sangat sempit (`!useMRV`): pakai **simetri $D_4$ terfilter (`solveD4<true>`)** dengan *early pruning* bitmask orientasi hidup `alive`.
     - Jika lubang sedang/padat, ada baris/kolom sempit, atau berbiaya MRV rendah (`useMRV`): pilih sumbu tersempit (`preferCol` untuk transpose otomatis) dan pakai **32-bit MRV (`dfsMRV`)**, dengan pemangkasan cermin $2\times$ (`runMRVSym`) apabila papan simetris.

### 2.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi

1. **Bitwise $D_4$ Symmetry Breaking + Early Pruning `alive` (`solveD4<Filter>`, `dfsD4<Filter>`)**
   - Untuk $D_4$, setiap solusi papan penuh merepresentasikan orbit hingga 8 orientasi (4 rotasi × 2 flip). Tabel 8-bit `ok[r][c]` menyimpan mask orientasi $k \in \{0..7\}$ mana saja yang bebas lubang saat solusi utama menaruh ratu di $(r, c)$.
   - Pada `dfsD4<true>`, bitmask `alive` diperbarui di setiap kedalaman (`na = alive & ok[r][c]`); begitu `na == 0` (seluruh 8 orientasi terhalang lubang), cabang dipangkas seketika tanpa menunggu daun.
   - Lima baris terakhir di-unroll penuh (`r == n - 5`) disertai *column-cover forward checking* `(safe4 | a3 | a2 | a1 | a0) != rem`. Pada leaf, jalur tak terikat (`!isSide` atau tidak menyentuh batas orbit simetris) langsung menyalin 8 orientasi sekaligus via `emitAll8` atau hanya orientasi hidup via `emitOneOrient`; kasus terikat ditangani `emitD4Tied` (`noinline`) dengan pemeriksaan kanonik leksikografis.
   - **Referensi:** Richards (1997) TR-433; Gent, Petrie & Puget (2006) untuk pemecahan simetri $D_4$; Bell & Stevens (2009) untuk survei $n$-Queens.

2. **32-bit MRV + Forward Checking + Unit Propagation + Count-2 Column Branching (`dfsMRV`)**
   - Karena $N \le 12$, diagonal `d1` dan `d2` berjumlah $2N - 1 \le 23 \le 32$, sehingga seluruh bitmask ancaman cukup dalam `uint32_t` tunggal tanpa operasi 64-bit.
   - Pada setiap node `dfsMRV`:
     - **Leaf Unroll 1–3 & 4 baris sisa:** `rem == 1`, `rem == 2`, `rem == 3`, dan `rem == 4` dievaluasi langsung dengan cek tutupan kolom `(s1 | ... | sk) == remCols` dan loop bitmask ketat tanpa rekursi.
     - **Single-Pass Row Scan + Bitwise Column Counting:** menghitung `safe = safeOf(r, ...)` untuk setiap baris tersisa (`!safe` $\Rightarrow$ prune langsung), memilih baris beropsi minimum (`bestCnt == 1` $\Rightarrow$ *naked single* iteratif tanpa rekursi), sekaligus mengakumulasi bit kolom `seen1`, `seen2`, `seen3`.
     - **Column Cover & Hidden Singles:** jika `seen1 | cols != mask`, ada kolom kosong yang tidak dapat diisi baris mana pun $\Rightarrow$ prune. Jika `uniq = seen1 & ~seen2` tidak kosong, kolom tersebut hanya muncul di 1 baris (*hidden single*) $\Rightarrow$ paksa isi secara iteratif.
     - **Count-2 Column Branching:** bila setiap baris punya $> 2$ opsi (`bestCnt > 2`) tetapi ada kolom beropsi tepat $2$ (`cnt2 = seen2 & ~seen3`), solver mencabang pada kolom tersebut (faktor cabang 2) alih-alih pada baris ($\ge 3$).
   - **Referensi:** Haralick & Elliott (1980) untuk *Fail-First* (MRV) dan *Forward Checking*; Russell & Norvig (2020) Bab 6 untuk *Constraint Propagation* (naked/hidden singles); Knuth (2000, 2022) untuk pemilihan variabel kolom berderajat minimum (S heuristic / Exact Cover).

3. **Deteksi Simetri Cermin & Auto-Transpose (`runMRVSym`, `solveHoles`)**
   - Jika papan lubang simetris terhadap cermin horizontal (`hSym`) atau vertikal (`vSym`), ratu pertama pada baris/kolom tersempit `r0` cukup dicoba di paruh kiri `0 .. n/2 - 1` (dan kolom tengah `n/2` bila $N$ ganjil, diteruskan ke paruh kiri baris tersempit kedua `r1`).
   - Seluruh solusi non-simetris atau ter-transpose ditulis apa adanya ke buffer stack `HolesSolver::buf[14200 * 12]` lewat `pushRaw` oleh **satu fungsi non-template `dfsMRV`**, lalu ditranspose/dicerminkan satu kali di akhir saat membungkus `std::vector<std::vector<int>>`.

### 2.3 Flowchart Algoritma (`holes-final.cpp`)

#### Level Abstraksi (Logika Algoritma)

<img src="holes/holes-abs.png" />

#### Level Implementasi
<img src="holes/holes-fc.png" />

### 2.4 Analisis Kompleksitas Waktu

![Screenshot Leaderboard Waktu - Holes](./assets/leaderboard-time-holes.png)
> *Catatan: Ganti path gambar di atas dengan tangkapan layar leaderboard waktu aktual setelah submission.*

Misalkan $N$ ukuran papan, $H$ jumlah lubang, $T_{\text{nodes}}$ jumlah simpul pada pohon pencarian (`dfsD4` atau `dfsMRV`), dan $S \le 14.200$ jumlah solusi valid untuk $N \le 12$.

1. **Best Case — $\Theta(N^2)$**
   - Terjadi saat validasi awal langsung mendeteksi baris atau kolom penuh lubang (`!allow` atau `colUnion != mask`) ataupun ketika seluruh baris di tingkat atas terpangkas seketika oleh *forward checking* / *unit propagation* iteratif (papan mustahil dengan $S = 0$ atau solusi tunggal dengan paksaan berantai $O(N)$).
   - Preprocessing grid membutuhkan tepat $O(N^2)$ operasi.

2. **Average Case — $O\!\left(N^2 + T_{\text{nodes}} \cdot k_{\text{avg}} + S \cdot N\right)$**
   - Pada papan lubang jarang ($H < N^2/6$ non-simetris), $D_4$ memangkas pohon pencarian sebesar $\sim 8\times$ dibanding DFS biasa dan *early pruning* `alive` memotong cabang yang melanggar lubang sebelum mencapai unroll 5 baris terakhir ($k_{\text{avg}} = O(1)$ per langkah di `dfsD4`).
   - Pada papan lubang sedang/padat ($H \ge N^2/6$), jumlah kandidat per baris menyusut drastis, sementara `dfsMRV` ($k_{\text{avg}} \le N - 4$ per node) bersama *naked single*, *hidden single*, *count-2 branching*, dan unroll `rem == 1..4` memangkas $T_{\text{nodes}}$ beberapa orde besar dibanding pencarian baris berurutan. Simetri `hSym`/`vSym` memangkas $T_{\text{nodes}}$ tambahan $2\times$.

3. **Worst Case — $O\!\left(N^2 + \frac{N!}{c} + S \cdot N\right)$ (eksponensial $O(N!)$ pada batas teoretis)**
   - Masalah *N-Queens with Blocked Cells* (Holes) merupakan reduksi langsung dari *N-Queens Completion* sehingga tergolong **NP-complete** untuk keputusan eksistensi dan **#P-complete** untuk pencacahan (Gent, Jefferson & Nightingale, 2017).
   - Pada papan kosong $N = 12$ ($H = 0$, $S = 14.200$), `solveD4<false>` hanya mengeksplorasi ~$\frac{1}{8}$ pohon pencarian 5-row unroll dengan konstanta bitops sangat kecil. Pada papan dengan sedikit lubang non-simetris di bawah ambang `useMRV` atau tepat di atas ambang tanpa unit propagation awal, pencarian tetap dibatasi oleh $N!$, namun untuk $N \le 12$ faktor pemangkasan diagonal + unroll menjaga total simpul jauh di bawah $N!$.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan | Kelebihan | Kekurangan |
   |------------|-----------|------------|
   | **Baseline `holes-v1` (row-by-row + `fMask`)** | Kode ringkas (~55 baris), sederhana. | Tanpa MRV, tanpa simetri, tanpa forward checking kolom; lambat di papan berlubang besar maupun kosong. |
   | **MRV Murni `holes-v2`** | Baik untuk papan berlubang sangat padat / baris sempit. | Overhead scan MRV mahal untuk papan kosong atau lubang jarang ($H$ kecil) karena gagal memanfaatkan simetri $D_4$ dan unroll 5 baris. |
   | **DLX (*Dancing Links*)** | Elegan untuk *Exact Cover* umum. | Pointer chasing di array/node kurang cache-friendly di WASM dibanding bitmask `uint32_t` register, serta perlu penanganan manual diagonal sekunder yang opsional. |
   | **Final `holes-final.cpp` (Hybrid $D_4$ `alive` + 32-bit MRV Non-Template)** | Memilih $D_4$ (`alive` pruning + 5-row unroll) pada lubang jarang dan 32-bit MRV (unit prop + `cnt2` + simetri `hSym`/`vSym` + unroll 1..4) pada lubang padat; tanpa duplikasi template sehingga ukuran biner & waktu kompilasi kecil. | Struktur hibrida lebih panjang (`592` baris) daripada solver satu strategi. |

5. **Hasil Run di Komputer Lokal** (`g++ -O2 -std=c++17`, CPU lokal, verifikasi 412 kasus uji `N=1..12` + ASan/UBSan lolos 100%):
   - Waktu kompilasi objek (`g++ -O2 -c`): **`0.74s`** (turun dari `0.96s` pada `holes-v3` sebelumnya, dan `0` compiler warning).
   - Benchmark 27 kasus uji (`verify_holes.cpp bench`, $N = 4..12$, campuran kosong, acak, padat, simetris): **`10.52 ms`** / **`10.67 ms`** (turun dari `11.98 ms` / `15.93 ms` sebelum diringkas; `N=12 H=0`: `1.54–1.57 ms`, `N=12 H=18`: `1.27–1.28 ms`).

6. **Hasil Run Submission di Web Leaderboard**
   - Patokan awal sebelum diringkas: **`8.11 ms`**, waktu compile **`2.0s`**.
   - Hasil submission `holes-final.cpp` pada 27 test case web leaderboard: `[Isi hasil submission final di web leaderboard]`.

### 2.5 Analisis Kompleksitas Ruang

![Screenshot Leaderboard Memori - Holes](./assets/leaderboard-memory-holes.png)
> *Catatan: Ganti path gambar di atas dengan tangkapan layar leaderboard memori aktual setelah submission.*

1. **Best Case — $\Theta(1)$** ($\approx 100$ byte stack, $0$ byte output)
   - *Pemicu:* $N \le 3$ atau validasi awal `solveHoles` menemukan minimal satu baris/kolom yang seluruh selnya lubang (`!rowAllow[r]` atau `!colAllow[c]`).
   - **Static:** $O(1)$ — nol variabel global mutable (`sourceViolations: []`, `nm` bersih).
   - **Stack / Auxiliary:** `HolesSolver` tidak pernah dialokasikan; hanya array lokal `rowAllow[12]` dan `colAllow[12]` ($\approx 100$ byte).
   - **Output / Heap:** $0$ byte (`sols` dikembalikan kosong tanpa alokasi).

2. **Average Case — $O(k_{\text{max\_sols}} \cdot N + N^2) = O(1)$ stack + $\Theta(S \cdot N)$ output**
   - *Pemicu:* Papan $N \le 12$ dengan sejumlah lubang yang meloloskan validasi awal dan dieksekusi melalui `dfsD4` atau `dfsMRV` dengan jumlah solusi $S \ll 14.200$.
   - **Static:** $O(1)$.
   - **Stack / Auxiliary:** `HolesSolver` dialokasikan di stack `solveHoles` sebesar $\approx 170{,}6\text{ KB}$ (`buf[14200 * 12]` = $170.400$ B, `rmask[12]` = $48$ B, `ok[12][12]` = $144$ B, `solCount` = $4$ B), ditambah $\le N$ frame rekursi (`rowSafe[12]` = $48$ B/frame $\Rightarrow < 1\text{ KB}$). Nol alokasi heap selama seluruh proses DFS.
   - **Output / Heap:** $\Theta(S \cdot N)$ dengan satu kali `sols.reserve(mirror ? hs.solCount * 2 : hs.solCount)` sebelum penyalinan `sols`.

3. **Worst Case — $\Theta(k_{\text{max\_sols}} \cdot N)$ stack + $\Theta(S_{\max} \cdot N)$ output**
   - *Pemicu:* Papan $N = 12$ kosong atau nyaris simetris dengan jumlah solusi maksimum $S_{\max} = 14.200$.
   - **Static:** $O(1)$.
   - **Stack / Auxiliary:** Tetap terikat $\approx 171{,}5\text{ KB}$ di stack (`HolesSolver` + kedalaman maksimum $12$ frame rekursi) tanpa risiko heap fragmentation atau `push_back` doubling saat pencarian.
   - **Output / Heap:** $\Theta(14.200 \times 12)$ elemen pasangan koordinat $(r, c)$ dalam `sols` setelah `reserve` tunggal.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan Memori | Kelebihan | Kekurangan |
   |-------------------|-----------|------------|
   | **Direct `push_back` ke `vector<vector<int>>` saat DFS** | Stack frame sangat kecil ($< 1\text{ KB}$). | Mengakibatkan reallocasi & fragmentasi heap saat $S$ besar (mis. `14.200` solusi). |
   | **Array 2D `board[N][N]` tiap level rekursi** | Mudah dipahami. | Memori per frame $O(N^2)$, bukan $O(N)$, buruk di cache. |
   | **Final `holes-final.cpp` (`HolesSolver::buf` flat di stack + `reserve`)** | Nol alokasi heap selama pencarian, setiap solusi hanya 12 byte di buffer sebelum materialisasi tepat ukuran $S$, dan tidak memakai `StagingBuf` overflow maupun global state. | Memakai $\approx 170{,}6\text{ KB}$ stack saat masuk fase pencarian. |

---

## Bagian 3 — Kasus Pre-placed (`preplaced-final.cpp`)

### 3.1 Abstraksi Algoritma

Diberikan ukuran papan $N$ ($1 \le N \le 12$) dan daftar $P$ ratu awal (*pre-placed queens*) pada koordinat $(r_i, c_i)$.

- **Tujuan:** Menemukan seluruh konfigurasi valid berukuran $N$ yang memuat seluruh $P$ ratu awal pada posisinya dan saling bebas serangan, lalu mengembalikannya dalam `vector<vector<int>>`.
- **Arsitektur Solver (`solvePreplaced`):**
  1. Validasi $N$ dan batas koordinat serta konflik antar-$P$ ratu awal lewat 4 bitmask 32-bit (`fixedRows`, `fixedCols`, `fixedD1`, `fixedD2`).
  2. Jika $P = 0$: jalankan `dfsMRV` ($N \le 6$) atau simetri $D_4$ `solveD4Empty()` ($N \ge 7$).
  3. Jika $P \ge 1$: bangun `rowAllow[r]` untuk baris tersisa (`!safe` atau `seen1 != freeCols` langsung return `{}`), lalu jalankan propagasi paksaan (*naked singles* & *hidden singles* via `placeFixed`). Jika seluruh baris habis (`!remRows`), langsung kembalikan 1 solusi tanpa mengalokasikan `PreplacedSolver`.
  4. Untuk papan sisa longgar (`n >= 8 && remCnt >= n - 2`) yang salah satu dari 4 sisi tepinya (5 baris bawah, 5 baris atas, 5 kolom kanan, atau 5 kolom kiri) bebas dari ratu terkunci: orientasikan papan via `vflip`/`transposed` dan jalankan **`dfsFast5`** (5-row leaf unroll).
  5. Untuk papan sisa lainnya: pilih sumbu tersempit (`transposed` bila `remCnt >= 5` dan kolom lebih sempit) dan jalankan **`dfsMRV`** 4-argumen register.

### 3.2 Algoritma yang Digunakan, Konsep, Cara Kerja, dan Referensi

1. **Pre-Validation & Iterative Constraint Propagation (`placeFixed`)**
   - Sebelum menyentuh stack pencarian besar, seluruh ratu awal dicek konflik dalam $O(P)$ menggunakan bitmask 32-bit.
   - Untuk $P \ge 1$, domain baris sisa diinisialisasi ke `rowAllow[r]` sekaligus mencatat `hasSingle` serta `seen1`/`seen2`. Selama ada baris beropsi tunggal (*naked single*, `(safe & (safe - 1)) == 0`) atau kolom yang hanya muat di satu baris (*hidden single*, `seen1 & ~seen2`), `placeFixed(r, c)` mengunci ratu secara iteratif dan mencoret domain baris tersisa. Bila terjadi domain kosong atau kolom tak ter-cover, eksekusi berhenti segera ($0$ rekursi).
   - **Referensi:** Russell & Norvig (2020) Bab 6 (Arc Consistency / Forward Checking / Unit Propagation); Mackworth (1977) untuk konsistensi jaringan kendala.

2. **Shared 5-Row Leaf Unroll Across 4 Edges (`dfsFast5`)**
   - Unroll 5 baris terakhir yang sebelumnya hanya dipakai oleh `solveD4Empty` digeneralisasi ke `dfsFast5(r, mode, ...)` tanpa duplikasi kode template:
     - `mode = 0, 1`: $D_4$ corner dan side pada $P = 0$.
     - `mode = 2`: papan pre-placed dengan `n >= 8` dan `remCnt >= n - 2` (sisa $\le 2$ ratu terkunci) di mana salah satu blok tepi sepanjang $5$ baris/kolom tidak mengandung ratu terkunci. Baris/kolom yang sudah terkunci dilewati dalam $O(1)$ (`if (fixedRows & (1u << r))`), sementara 5 baris terakhir dievaluasi penuh oleh unroll bitmask.
   - **Referensi:** Richards (1997) TR-433 untuk bitmask DFS; Knuth (2022) TAOCP Vol. 4B untuk unrolling daun pencarian kombinatorial.

3. **4-Register-Argument MRV Solver (`dfsMRV`)**
   - Seluruh state tetap (`n`, `nm1`, `freeMask`, `allow[]`, `cur[]`, `transposed`, `vflip`) disimpan sebagai member `PreplacedSolver`, sehingga fungsi rekursif `dfsMRV(remRows, cols, d1, d2)` hanya membawa **4 parameter integer 32-bit** yang muat sepenuhnya di register CPU/WASM.
   - Di dalam `dfsMRV`:
     - Leaf unroll untuk sisa `rem == 1`, `2`, `3`, dan `4` baris dengan verifikasi cepat tutupan kolom `(s1 | ... | sk) == remCols`.
     - MRV loop dengan *naked single* iteratif, deteksi kolom tak tercover (`seen1 != remCols`), *hidden single* iteratif (`seen1 & ~seen2`), dan *count-2 column branching* (`seen2 & ~seen3`).
   - **Referensi:** Haralick & Elliott (1980); Gent, Jefferson & Nightingale (2017) (*n*-Queens Completion); Bell & Stevens (2009).

4. **Direct Orientation Packing (`pushRaw`) & Late Allocation**
   - `PreplacedSolver` (yang membawa buffer stack `buf[14200 * 12]`) baru dialokasikan setelah validasi dan propagasi awal gagal menuntaskan papan.
   - Saat solusi ditemukan oleh `dfsMRV` atau `dfsFast5`, transformasi `transposed` dan `vflip` langsung diterapkan ketika menyalin ke `buf` di `pushRaw`, sehingga `unpackSols` langsung melakukan salinan linear `sols.emplace_back(src, src + n)`.

### 3.3 Flowchart Algoritma (`preplaced-final.cpp`)

#### Level Abstraksi (Logika Algoritma)

<img src="preplaced/preplaced-abs.png" />

#### Level Implementasi

<img src="preplaced/preplaced-fc.png" />

### 3.4 Analisis Kompleksitas Waktu

![Screenshot Leaderboard Waktu - Pre-placed](./assets/leaderboard-time-preplaced.png)
> *Catatan: Ganti path gambar di atas dengan tangkapan layar leaderboard waktu aktual setelah submission.*

Misalkan $N$ ukuran papan, $P$ jumlah ratu awal, $R = N - P$ jumlah baris bebas sebelum propagasi, $R' \le R$ jumlah baris tersisa setelah propagasi awal, $T_{\text{nodes}}$ jumlah simpul pencarian, dan $S \le 14.200$ jumlah solusi valid.

1. **Best Case — $O(P + N^2)$ (atau $O(P)$ jika langsung konflik)**
   - Jika terdapat konflik antar-$P$ ratu awal atau koordinat di luar batas, fungsi berhenti dalam $O(P)$.
   - Jika papan hampir penuh atau terpecahkan tuntas oleh propagasi berantai `placeFixed` (`!remRows`), total waktu hanya inisialisasi domain $O(R \cdot N) = O(N^2)$ ditambah propagasi $O(R^2)$ tanpa rekursi.

2. **Average Case — $O\!\left(N^2 + T_{\text{nodes}} \cdot k_{\text{avg}} + S \cdot N\right)$**
   - Pada kasus tipikal leaderboard ($P \ge 2$ dari solusi acak valid), propagasi `placeFixed` memangkas $R \to R'$ jauh lebih kecil dan rata-rata jumlah solusi $S$ kecil, sehingga `dfsMRV` ($4$ argumen register, unroll `rem == 1..4`) selesai dalam hitungan **beberapa mikrodetik** ($\sim 5\text{ µs}$ pada 21 kasus uji lokal $P \ge 2$).
   - Pada kasus longgar ($P = 1$ atau $P = 2$ pada $N = 8..12$), jumlah solusi besar ($S \sim 10^2$–$10^3$): alih-alih menjalankan scan MRV $O(R')$ per node, jalur cepat `dfsFast5` hanya melakukan operasi bitmask $O(1)$ per baris hingga daun unroll 5 baris terakhir.
   - Pada $P = 0$, `solveD4Empty` memangkas ruang cari $8\times$.

3. **Worst Case — $O\!\left(N^2 + \frac{(N-P)!}{c} + S \cdot N\right)$**
   - Menurut Gent, Jefferson & Nightingale (2017), *n-Queens Completion* (menentukan apakah $P$ ratu dapat dilengkapi menjadi solusi penuh $N$-Queens) bersifat **NP-complete** dan pencacahannya **#P-complete**.
   - Pada skenario terburuk dengan $P = 0$ ($N = 12$) atau $P = 1$ tanpa propagasi lanjut (semua baris punya banyak kandidat dan tak ada posisi tunggal), kompleksitas eksponensial tetap berlaku pada $(N - P)!$, namun diperkecil drastis oleh pemangkasan diagonal, $D_4$ ($8\times$ pada $P=0$), dan 5-row unroll `dfsFast5`.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan | Kelebihan | Kekurangan |
   |------------|-----------|------------|
   | **Baseline `preplaced-v1` (row-by-row + `pCols`)** | Kode sangat ringkas (~75 baris). | Tidak memilih baris sempit lebih dulu; pada papan dengan $P$ sedang sering menjelajahi ribuan cabang buntu sebelum menemukan baris yang hanya punya 0–1 opsi. |
   | **MRV Murni `preplaced-v2`** | Cepat pada $P \ge 3$ tanpa kode panjang. | Tidak punya propagasi awal (`placeFixed`), tidak punya $D_4$ untuk $P=0$, tidak punya unroll daun 4–5 baris, dan memakai diagonal `uint64_t` + 8 parameter rekursi. |
   | **`preplaced-v3` (Hybrid FastShift + 2-fold Sym + `EmitCtx`)** | Sangat cepat untuk $P \ge 2$ ringan karena frame awal kecil (`dfsLeanTinyMRV`). | Duplikasi 6 instansiasi template + fungsi terpisah menambah waktu kompilasi (`0.98s` native / `>1.6s` WASM) dan ukuran kode (`672` baris). |
   | **Final `preplaced-final.cpp` (0-Template 4-Arg MRV + `dfsFast5` 4-Sisi)** | Waktu kompilasi tercepat (`0.60s` native), tetap menjaga kecepatan $P \ge 2$ (`5.3 µs`) dan jauh lebih cepat pada kasus longgar $P = 1..2$ berkat `dfsFast5` 4-sisi (`679.2 µs` vs `795.6 µs` pada 27 kasus). | Alokasi stack `PreplacedSolver` ($170{,}5\text{ KB}$) terjadi bila kasus tidak langsung tuntas oleh propagasi awal. |

5. **Hasil Run di Komputer Lokal** (`g++ -O2 -std=c++17`, CPU lokal, verifikasi 282 kasus uji `N=1..12` + ASan/UBSan lolos 100%):
   - Waktu kompilasi objek (`g++ -O2 -c`): **`0.60s`** (turun dari `0.98s` pada `preplaced-v3`, 0 warning).
   - Benchmark 27 kasus (`verify_preplaced.cpp bench`, 2.824 solusi): **`1.066,7 µs`** (turun dari `1.419,8 µs` baseline `v3`).
   - Benchmark 27 kasus realistis (`bench_pre_real`, campuran $P=1..\frac{2}{3}N$, 2.109 solusi): **`679,2 µs`** (turun dari `795,6 µs` baseline `v3`).
   - Subset 21 kasus terkendala ($P \ge 2$): **`5,3 µs`** (turun dari `12,7 µs` baseline `v3`).

6. **Hasil Run Submission di Web Leaderboard**
   - Patokan awal sebelum optimasi `dfsFast5` 4-sisi (`preplaced-v3` teringkas 523 baris): **`190 µs`** total time, compile **`1.6s`** (baseline `v3` sebelumnya: `184 µs`).
   - Hasil submission `preplaced-final.cpp` pada 27 test case web leaderboard: `[Isi hasil submission final di web leaderboard]`.

### 3.5 Analisis Kompleksitas Ruang

![Screenshot Leaderboard Memori - Pre-placed](./assets/leaderboard-memory-preplaced.png)
> *Catatan: Ganti path gambar di atas dengan tangkapan layar leaderboard memori aktual setelah submission.*

1. **Best Case — $\Theta(1)$** ($< 200$ byte stack, $\Theta(1)$ atau $\Theta(N)$ output)
   - *Pemicu:* Konflik langsung antar ratu pre-placed, domain kosong saat validasi awal, atau seluruh baris tersisa langsung terpecahkan oleh propagasi unit/hidden-single `placeFixed` (`!remRows`).
   - **Static:** $O(1)$ — nol variabel global mutable (`sourceViolations: []`, `nm` bersih).
   - **Stack / Auxiliary:** `PreplacedSolver` tidak pernah dialokasikan di stack; hanya beberapa skalar bitmask 32-bit, `rowAllow[12]` ($48$ B), dan `cur[12]` ($12$ B) ($\text{total} < 200$ byte, $0$ byte heap selama pencarian).
   - **Output / Heap:** $0$ byte jika tidak ada solusi, atau tepat $1$ vektor berukuran $N$ ketika `!remRows`.

2. **Average Case — $\Theta(k_{\text{max\_sols}} \cdot N)$ stack + $\Theta(S \cdot N)$ output**
   - *Pemicu:* $P \ge 1$ sehingga propagasi menyisakan sebagian baris untuk dicari oleh `dfsFast5` / `dfsMRV` dengan jumlah solusi $S \ll 14.200$.
   - **Static:** $O(1)$.
   - **Stack / Auxiliary:** `PreplacedSolver` dialokasikan di stack ($\approx 170{,}5\text{ KB}$: `buf[14200 * 12]` = $170.400$ B, `rmask[12]` = $48$ B, `allow[12]` = $48$ B, `cur[12]` = $12$ B, skalar $\approx 26$ B), ditambah $\le N - P$ frame rekursi (`rowSafe[12]` / `curBits[12]` = $48$ B/frame $\Rightarrow < 1\text{ KB}$). Nol alokasi heap selama propagasi dan DFS.
   - **Output / Heap:** $\Theta(S \cdot N)$ via satu kali `sols.reserve(ps.solCount)` di `unpackSols` tanpa *reallocation doubling*.

3. **Worst Case — $\Theta(k_{\text{max\_sols}} \cdot N)$ stack + $\Theta(S_{\max} \cdot N)$ output**
   - *Pemicu:* Papan $N = 12$ tanpa pre-placed atau konfigurasi dengan cabang dan solusi maksimum (hingga batas $14.200$ solusi).
   - **Static:** $O(1)$.
   - **Stack / Auxiliary:** Tetap terikat $\approx 171{,}5\text{ KB}$ di stack (`PreplacedSolver` + kedalaman maksimum $12$ frame rekursi) dengan $0$ byte heap selama pencarian.
   - **Output / Heap:** $\Theta(S_{\max} \cdot N)$ (maksimum $14.200 \times 12$ pasangan `(int, int)`) yang dialokasikan sekaligus oleh `reserve`.

4. **Perbandingan dengan Pendekatan / Algoritme Lain**

   | Pendekatan Memori | Kelebihan | Kekurangan |
   |-------------------|-----------|------------|
   | **`EmitCtx` direct `push_back` ke `sols` (`preplaced-v3`)** | Menghindari buffer stack `170 KB` pada kasus kecil. | Memerlukan `sols.push_back` di tengah DFS dan pointer indirection `EmitCtx` yang mencegah `pushRaw` seketat array kontigu; butuh cabang `reserve` manual agar tidak realloc. |
   | **Flat `staticBuf[262144]` + `overflowBuf` (`v3` awal)** | Aman untuk $N > 12$ tak terbatas. | Stack $256\text{ KB}$ + overhead template `vector<uint8_t>` & pengecekan `__builtin_expect` di setiap penulisan solusi. |
   | **Final `preplaced-final.cpp` (Late `PreplacedSolver` + `buf[14200*12]`)** | Kasus cepat yang tuntas di propagasi hanya memakai $< 200\text{ B}$ stack; kasus pencarian punya 0 heap allocation di DFS dan buffer $170{,}4\text{ KB}$ cukup untuk seluruh $S \le 14.200$ tanpa `overflowBuf`. | Pada $P \ge 1$ yang butuh masuk ke `dfsMRV` dengan $S$ sangat kecil (mis. $S = 2$), tetap menyentuh frame stack `170,5 KB`. |

---

## Daftar Referensi

1. Bell, J., & Stevens, B. (2009). A survey of known results and research areas for $n$-queens. *Discrete Mathematics*, 309(1), 1–31.
2. Richards, M. (1997). *Backtracking algorithms in MCPL using bit patterns and recursion* (Technical Report No. UCAM-CL-TR-433). University of Cambridge Computer Laboratory.
3. Gent, I. P., Jefferson, C., & Nightingale, P. (2017). Complexity of $n$-Queens Completion. *Journal of Artificial Intelligence Research*, 59, 815–848.
4. Gent, I. P., Petrie, K. E., & Puget, J.-F. (2006). Symmetry in constraint programming. Dalam F. Rossi, P. van Beek, & T. Walsh (Eds.), *Handbook of Constraint Programming* (hlm. 329–376). Elsevier.
5. Haralick, R. M., & Elliott, G. L. (1980). Increasing tree search efficiency for constraint satisfaction problems. *Artificial Intelligence*, 14(3), 263–313.
6. Russell, S., & Norvig, P. (2020). *Artificial Intelligence: A Modern Approach* (4th ed., Bab 6: Constraint Satisfaction Problems). Pearson.
7. Mackworth, A. K. (1977). Consistency in networks of relations. *Artificial Intelligence*, 8(1), 99–118.
8. Knuth, D. E. (2000). Dancing links. Dalam *Millennial Perspectives in Computer Science* (hlm. 187–214). Palgrave; serta *The Art of Computer Programming, Vol. 4B: Combinatorial Algorithms, Part 2* (2022). Addison-Wesley.
9. Tomita, E., & Seki, T. (2003). An efficient branch-and-bound algorithm for finding a maximum clique. Dalam *Discrete Mathematics and Theoretical Computer Science* (LNCS 2731, hlm. 278–289). Springer.
10. San Segundo, P., Rodríguez-Losada, D., & Jiménez, A. (2011). An exact bit-parallel algorithm for the maximum clique problem. *Computers & Operations Research*, 38(2), 571–581.
11. Andrade, D. V., Resende, M. G. C., & Werneck, R. F. (2012). Fast local search for the maximum independent set problem. *Journal of Heuristics*, 18(4), 525–547.
12. Lamm, S., Sanders, P., Schulz, C., Strash, D., & Werneck, R. F. (2017). Finding near-optimal independent sets at scale. *Journal of Heuristics*, 23(4), 207–229.
13. Cormen, T. H., Leiserson, C. E., Rivest, R. L., & Stein, C. (2022). *Introduction to Algorithms* (4th ed.). MIT Press; serta Tarjan, R. E. (1975). Efficiency of a good but not linear set union algorithm. *Journal of the ACM*, 22(2), 215–225.
