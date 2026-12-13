# QCommute — Symbolic Liouvillian & Nested Commutator Engine for Pauli Strings

QCommute computes arbitrarily deep nested applications of the Heisenberg / Lindblad
superoperator $\mathcal{L}^n O$:

$$\mathcal{L}\bullet = [H,\,\bullet] + \frac{i}{2}\sum_{c}\sum_{j}\bigl[C_j^{(c)},\,\bigl[C_j^{(c)},\,\bullet\bigr]\bigr]$$

where **H** (Hamiltonian) and **O** (observable) are translation-invariant sums of
Pauli strings on a 1-D, 2-D, or 3-D hypercubic lattice, and **$C_j^{(c)}$** are
optional Hermitian single-site Lindblad jump operators. In closed quantum systems
($C_j = 0$), $\mathcal{L}^n O$ reduces to the standard $n$-fold nested commutator
$[H, [H, \ldots [H, O]\ldots]]$.

From the resulting operator series, QCommute evaluates:
- **squared norms / moments** $\|\mathcal{L}^n O\|^2 = (\mathcal{L}^n O \mid \mathcal{L}^n O)$ (equal to the even autocorrelation moments $\mu_{2n} = (O \mid \mathcal{L}^{2n} O)$ in Hermitian closed systems);
- **direct autocorrelation moments** $(O \mid \mathcal{L}^n O)$ across both even and odd steps $n$ (essential for dissipative Lindblad dynamics and non-Hermitian observables);
- **quench coefficients** $\operatorname{tr}(\rho_0 \mathcal{L}^n O)$ for translation-invariant product states, including extended sequences for $z$-polarized initial states and diskless in-RAM statistics for layer $n+1$.

The computation is:
- **exact** — coefficients are multivariate polynomials in the coupling and dissipation constants with arbitrary-precision integer entries (GNU MP);
- **parallelised & lazy** — all CPU cores are utilised simultaneously, while GMP polynomial multiplications are deferred lazily until terms pass hash-window or polarization filters;
- **disk-backed & sharded** — intermediate layers are streamed to disk in automatically sharded subdirectories (`shard_<N>/`) so multi-terabyte runs exceeding physical RAM and ext4 single-directory limits remain feasible.

### Publications & Citation

If you use QCommute in your research, please cite:

1. **O. Lychkovskiy, V. Khrushchev, and I. Shirokov**,  
   *"QCommute: A tool for symbolic computation of nested commutators in quantum many-body spin-1/2 systems"*,  
   [SciPost Phys. Codebases **84**, (2026)](https://doi.org/10.21468/SciPostPhysCodeb.84) ([arXiv:2604.04778](https://doi.org/10.48550/arXiv.2604.04778)).
2. **I. Shirokov, V. Khrushchev, F. Uskov, I. Dudinets, I. Ermakov, and O. Lychkovskiy**,  
   *"Recursion method for quench dynamics: Strengths and limitations"*,  
   [SciPost Phys. Core **9**, 049 (2026)](https://doi.org/10.21468/SciPostPhysCore.9.3.049) ([arXiv:2503.24362](https://doi.org/10.48550/arXiv.2503.24362)).

---

## Requirements

| Tool | Minimum version |
|------|----------------|
| C++ compiler | C++20 (GCC ≥ 10, Clang ≥ 13) |
| [Meson](https://mesonbuild.com/) | 0.56 |
| [Ninja](https://ninja-build.org/) | any |
| [GMP](https://gmplib.org/) | 6.x |

Install GMP on Ubuntu/Debian:

```sh
sudo apt install libgmp-dev

## Building

```sh
git clone https://github.com/QCommute/QCommute.git
cd QCommute

# Release build (optimised, recommended for production runs)
meson setup --buildtype=release build-release
ninja -C build-release

# Debug build (adds -DDEBUG for verbose per-window diagnostic output)
meson setup --buildtype=debug -Ddebug_output=true build-debug
ninja -C build-debug
```

Both commands produce the binary `build-release/main` (or `build-debug/main`).

After any source change, rebuilding is as simple as:

```sh
ninja -C build-release
```

Ninja detects which translation units changed and recompiles only those.

---

## Quick Start

### 1. Define a closed or open quantum lattice model

Create a plain-text input file. The general format is:

```
H:
<Pauli string>
...
C:
<Single-site Pauli operator>
...
O:
<Pauli string>
...
n:
<number of steps>

```

Each term is a product of a polynomial prefactor `[c,d0,d1,...]` and lattice Pauli
operators `Sx(...)`, `Sy(...)`, `Sz(...)` in 1-D, 2-D, or 3-D. The `C:` section is
**optional** (zero, one, or multiple `C:` blocks may appear between `H:` and `O:`,
each defining an independent Hermitian jump channel $C_j^{(c)}$ entering
$\partial_t A_t = i[H, A_t] - \frac{1}{2}\sum_{c,j}[C_j^{(c)}, [C_j^{(c)}, A_t]]$).

#### Example A: Closed 2-D transverse-field Ising model (`examples/Comm.txt`)

```
H:
[1]*Sx(1,1)*Sx(2,1)
[1]*Sx(1,1)*Sx(1,2)
[1,1]*Sz(1,1)
O:
[1]*Sz(1,1)
n:
23

```

Here `[1,1]` denotes the monomial $1 \cdot h_0^1$, while `[1]` is the constant $1$.

#### Example B: Open 1-D tilted-field Ising chain with a single-site Lindblad dissipator

For $H = \sum_j \sigma_j^x \sigma_{j+1}^x + h_x \sum_j \sigma_j^x + h_z \sum_j \sigma_j^z$
and $C_j = \alpha \sigma_j^z + \beta \sigma_j^x + \beta \sigma_j^y$ with symbolic
parameters $(h_0, h_1, h_2, h_3) = (h_x, h_z, \alpha, \beta)$:

```
H:
[1]*Sx(1)*Sx(2)
[1,1]*Sx(1)
[1,0,1]*Sz(1)
C:
[1,0,0,1]*Sz(1)
[1,0,0,0,1]*Sx(1)
[1,0,0,0,1]*Sy(1)
O:
[1]*Sz(1)
n:
18

```

### 2. Compute Liouvillian layers

```sh
./build-release/main examples/Comm.txt \
    --memory-limit 8192 \
    --res-dir ./results

```

Progress is written to **stderr**; `./results/` stores one subdirectory per layer
along with `<layer>/layer_meta.txt`.

### 3. Compute moments and autocorrelation overlaps

```sh
# Squared norms ||L^n O||^2 (= even moments mu_{2n} for Hermitian closed systems):
./build-release/main momentum ./results

# Direct autocorrelation overlaps (O | L^n O) for open/dissipative or closed systems:
./build-release/main autocorr ./results

# Evaluate a single specific layer only (e.g. layer 24):
./build-release/main momentum ./results 24
./build-release/main autocorr ./results 24

```

Output is printed to **stdout** in Wolfram Mathematica syntax. Note that for
multi-term observables (such as energy or spin currents), `autocorr` also prints
`autocorrNorm0 = (O | O)` so normalized moments $(O \mid \mathcal{L}^n O)/(O \mid O)$
are obtained immediately.

### 4. Compute quench coefficients

```sh
./build-release/main quench ./results

```

Output is a Mathematica list of polynomials in `px`, `py`, `pz`, `h0`, `h1`, …

---

## Advanced Workflows (v1.1 – v1.2)

### Resuming from an existing layer (`--start-from-layer`)

Resume an interrupted run or extend `n` starting directly from completed layer `K`:

```sh
./build-release/main examples/Comm.txt \
    --res-dir ./results \
    --memory-limit 950000 \
    --start-from-layer 23

```

Metadata is loaded automatically from `<K>/layer_meta.txt` (or scanned in parallel
for legacy v1.0 directories; explicit values can also be passed via
`--layer-meta <O_size> <tableSize> <expRatio> <avgBytesPerHash>`).

### Diskless $(n+1)$-th layer statistics in RAM (`next-layer-stats`)

When layer $n+1$ is too large to store on disk, compute its exact statistics
directly in RAM window-by-window (0 bytes of `.comm` storage, automatic per-window
checkpoints in `./results/stats_layer_<n+1>/`):

```sh
# Compute moment, quench, and autocorr together (or select one via --stat):
./build-release/main next-layer-stats examples/Comm.txt ./results 24 \
    --stat momentum --memory-limit 950000 > moment_25.txt

# Single-pass O(1)-RAM evaluation of (O | L^{n+1} O) without hash-table allocation:
./build-release/main next-layer-stats open_model.txt ./results 18 \
    --stat autocorr > autocorr_19.txt

```

### Extending quench coefficients for a $z$-polarized state (`quench-z`)

For an uncorrelated initial state polarized along the $z$-axis ($p_x = p_y = 0$) in
models where each Liouvillian step reduces $n_x$ and $n_y$ by at most $1$, `quench-z`
prunes terms with $n_x > m - k$ or $n_y > m - k$ on the fly to compute $m$ additional
quench coefficients beyond $n_{\max}$:

```sh
./build-release/main quench-z examples/Comm.txt ./results 24 4 \
    --memory-limit 900000 > quench_z_25_to_28.txt

```

### Recovering missing blocks in a layer (`recover-layer`)

Recompute only missing or zero-sized `.comm` block files in `<LAYER>` in a single
pass over `<LAYER - 1>`:

```sh
./build-release/main recover-layer examples/Comm.txt ./results 24 16635286208 48267883030

```

---

## Command-Line Reference

```
main [FILE] [OPTION]...                                              Compute nested Liouvillian layers
main momentum DIRECTORY [LAYER]                                      Compute squared norms (L^n O | L^n O)
main autocorr DIRECTORY [LAYER] [--full-scan]                        Compute overlaps (O | L^n O)
main quench   DIRECTORY [LAYER]                                      Compute quench polynomials
main next-layer-stats FILE RES_DIR BASE_LAYER [OPTION]...            Compute layer (BASE_LAYER+1) stats in RAM
main quench-z FILE RES_DIR N_MAX M [--memory-limit N] [--keep-temp]  Compute M extra z-quench coefficients
main recover-layer FILE RES_DIR LAYER PREV_TABLE_SIZE CUR_TABLE_SIZE Recompute missing .comm blocks in LAYER
main validate FILE1 FILE2                                            Check that two Pauli-string files match
main --help                                                          Print help message and exit
main --version                                                       Print version and licence information

```

### Options for the main computation

| Option | Default | Description |
| --- | --- | --- |
| `--memory-limit N` | unlimited | Cap total RAM usage at N megabytes; splits large hash tables into disk-backed windows. |
| `--res-dir DIRECTORY` | `./tmp` | Directory where computed layers are stored. |
| `--start-from-layer K` | `0` | Resume computation starting from completed layer `K`. |
| `--layer-meta O T E B` | auto | Provide `O_size`, `tableSize`, `expansionRatio`, and `avgBytesPerHash` explicitly. |
| `--force` | off | Clear `--res-dir` (or incomplete target layer when resuming) before starting. |
| `--text-output` | off | Print the final operator in human-readable format to stdout. |

---

## Repository Layout

```
QCommute/
├── main.cpp                       CLI sub-commands, windowing, sharding, and statistics
├── Expression.h / .cpp            Pauli-string algebra, lazy polynomials, and Lindblad dissipator
├── Poly.h / .cpp                  Multivariate polynomial (compact packed encoding)
├── Poly2.h / .cpp                 Sparse map-based polynomial (Mathematica output & reductions)
├── BigInt.h / .cpp                Arbitrary-precision integer (GMP wrapper)
├── Sigma.h                        Lattice-site Pauli operator (template over D=1,2,3)
├── SerializationHelpers.h / .cpp  Low-level little-endian byte-buffer I/O
├── examples/
│   └── Comm.txt                   2-D transverse-field Ising model example
├── meson.build                    Build definition
└── meson_options.txt              Build options (e.g. debug_output)

```

---

## Licence

Copyright © 2025–2026 Ilya Shirokov, Viacheslav Khrushchev.

Licensed under **Creative Commons Attribution 4.0 International**
(CC BY 4.0). You are free to copy and redistribute the material for any
purpose, even commercially, provided you give appropriate credit.

See [LICENSE](https://www.google.com/search?q=LICENSE) or [https://creativecommons.org/licenses/by/4.0/](https://creativecommons.org/licenses/by/4.0/) for
the full licence text.
