# PARCO-Computing-2027-253011

Repository for the Intro to Parallel Programming course, for the A.Y. 2026/2027.

**Project:** Kernel k-means — serial, OpenMP and MPI implementations in C.

## Project specification

Kernel k-means extends k-means to clusters that are not linearly separable, such as concentric
circles or two moons. Instead of clustering the points directly, it works with a kernel matrix
$K$ ($n \times n$), where $K_{ij} = \kappa(x_i, x_j)$ for a kernel function $\kappa$
(e.g. RBF: $\kappa(x,y) = \exp(-\gamma \lVert x-y \rVert^2)$).

Starting from an initial assignment of the $n$ points to $k$ clusters, each iteration assigns
point $i$ to the cluster $c$ that minimizes

$$
d(i,c) = K_{ii} - \frac{2}{|C_c|} \sum_{j \in C_c} K_{ij} + \frac{1}{|C_c|^2} \sum_{j,l \in C_c} K_{jl}
$$

where $C_c$ is the set of points currently in cluster $c$. The algorithm repeats until the
assignments stop changing or a maximum number of iterations is reached. The last term depends
only on the cluster, so it is computed once per iteration. Each iteration costs $O(n^2)$ with $K$
precomputed, and $K$ itself takes $O(n^2 d)$ to build and $O(n^2)$ memory.

Data: synthetic non-linearly separable data (circles, moons) and Gaussian blobs, or a public
dataset, with $n$ up to a few tens of thousands depending on the available memory.
Initialization: a k-means++-style initialization or a fixed random assignment.

> **Notation.** The original text uses $N$ and $K$ both for the number of points/clusters and
> for the kernel matrix. In this repository: $n$ = number of points, $k$ = number of clusters,
> $d$ = number of features, $K$ = kernel matrix.

### Tasks

1. **Serial baseline** with fixed seeds and a fixed initial assignment, so results are
   reproducible. Build $K$ explicitly and check that on the circles/moons data the result
   separates the true clusters.
2. **OpenMP:** parallelize the construction of $K$ and the assignment loop over points (each
   point's row sums are independent), with the per-cluster term computed via a reduction or
   per-thread accumulators.
3. **MPI:** every rank computes and stores only its own block of rows of $K$. The points
   ($n \times d$) are replicated, so no communication of $K$ is needed. At each iteration, the
   ranks exchange the full label vector (`MPI_Allgatherv`), and cluster sizes and the
   per-cluster term are combined with `MPI_Allreduce`. A final `MPI_Allreduce` of the number of
   changed labels decides convergence.
4. **Scaling study:** effect of $n$, $k$, $d$ and the kernel on scaling. Time the construction
   of $K$ and the clustering loop separately, and report the memory used per rank.

### Assessment

- Clustering identical to the serial one for the same initialization.
- Correct reductions in both versions (OpenMP and MPI).
- Strong scaling.
- Discussion of the computation/communication ratio as a function of $n$, $k$ and $d$, and of
  why distributing $K$ across ranks allows larger $n$.
- Code quality and reproducibility.

### References

1. Dhillon & Modha, *A data-clustering algorithm on distributed memory multiprocessors*
   (standard k-means with MPI) —
   [link](https://bigdata.oden.utexas.edu/publication/a-data-clustering-algorithm-on-distributed-memory-multiprocessors-2/)
2. Bellavita et al., *Popcorn: Accelerating Kernel K-means on GPUs through Sparse Linear
   Algebra*, PPoPP 2025 — [pdf](https://dl.acm.org/doi/pdf/10.1145/3710848.3710887)
3. Bellavita et al., *Communication-Avoiding Linear Algebraic Kernel K-Means on GPUs* —
   [arXiv 2601.17136](https://arxiv.org/pdf/2601.17136). Read Sections II-A and II-B for the
   formulation and Algorithm 1 for the 1D scheme; the other partitionings and the GPU parts are
   out of scope.

## Repository layout

```
include/    headers
src/        serial, OpenMP and MPI sources (one shared copy of the numeric kernels)
Makefile    release and debug builds
scripts/    Python tools that generate the input files (points, ground truth, initial labels)
pyproject.toml, uv.lock, requirements.txt
            Python dependencies (uv project, lock file, pinned list for pip)
results/    (planned) raw timings (CSV) and plots
```

Generated, not tracked by git:

```
build/      object files, one folder per configuration (build/release, build/debug)
bin/        executables
data/       input files: points (.pts), ground truth (.true), initial labels (.init)
out/        final labels (.lbs)
.venv/      Python virtual environment
```

## Build and run

> **Status.** The serial version is complete: argument parsing (kernel selection included),
> input, the kernel matrix (`compute_K` in `src/kernel.c`, all three kernels), the five
> iteration functions in `src/kkm_core.c` and output. Each iteration prints the objective and
> the number of changed labels on stdout, and a warning on stderr if the objective increases.
> The OpenMP and MPI versions are not written yet.

### Requirements

- A C11 compiler (GCC) and GNU Make. Tested with GCC 16.2 and Make 4.4 on Linux.
- For the scripts that generate the input files: Python ≥ 3.13 with numpy and scikit-learn,
  installed either with [`uv`](https://docs.astral.sh/uv/) or with pip. The C
  program itself does not need Python: input files can be generated on one machine and copied.

### Python setup

With uv (uses `pyproject.toml` and the exact versions in `uv.lock`):

```bash
uv sync                                   # creates .venv/ and installs the locked versions
uv run scripts/gen_data.py --help         # every script runs inside that environment
```

With pip (same versions, pinned in `requirements.txt`):

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python3 scripts/gen_data.py --help
```

`requirements.txt` is generated from the lock file; after changing the dependencies, run
`uv lock` and then
`uv export --format requirements-txt --no-hashes --no-emit-project > requirements.txt`.

### Build

```bash
make            # release: -O3 -g                       -> bin/main_serial
make debug      # AddressSanitizer + UBSan, -O1 -g      -> bin/main_serial_dbg
make clean      # remove build/ and bin/
```

The two configurations use separate object folders, so switching between them never mixes
release and debug objects. Use the debug build to test any change on a small dataset; use the
release build for timings.

### Run

```
bin/main_serial -p FILE -l FILE -k N -o FILE [-K linear|poly|rbf] [-g X] [-c Y] [-d Z] [-i N]

  -p, --input_points FILE         input points (.pts)
  -l, --input_labels FILE         initial labels (.init), values in 0..k-1
  -k, --clusters N                number of clusters (>= 2, <= number of points)
  -K, --kernel linear|poly|rbf    kernel function (default rbf)
  -g, --gamma X                   rbf and poly parameter (> 0, default 1.0)
  -c, --coef0 Y                   poly parameter (>= 0, default 1.0)
  -d, --degree Z                  poly degree (>= 1, default 2)
  -i, --max_iter N                maximum number of iterations (default 100)
  -o, --output FILE               final labels (.lbs)
  -h, --help                      print this message
```

| Kernel | $\kappa(x, y)$ | Parameters |
|---|---|---|
| `linear` | $x^\top y$ | none (equivalent to standard k-means) |
| `poly` | $(\gamma\, x^\top y + c_0)^{\text{degree}}$ | `-g`, `-c`, `-d` |
| `rbf` | $\exp(-\gamma \lVert x - y \rVert^2)$ | `-g` |

The kernel names, formulas and defaults are the same as in `scripts/kkm_format.py`, so the C
program and the scripts accept the same values. With `poly`, a negative `coef0` is rejected:
$K$ would no longer be positive semidefinite, and the objective would not be guaranteed to
decrease. Parameters that the chosen kernel does not use are ignored.

Kernel references:

- Definitions: Wikipedia,
  [Polynomial kernel](https://en.wikipedia.org/wiki/Polynomial_kernel),
  [Radial basis function kernel](https://en.wikipedia.org/wiki/Radial_basis_function_kernel),
  [Positive-definite kernel](https://en.wikipedia.org/wiki/Positive-definite_kernel) (why
  $K$ must be positive semidefinite). The parameter names (`gamma`, `coef0`, `degree`) follow
  [scikit-learn's pairwise kernels](https://scikit-learn.org/stable/modules/metrics.html).
- Popcorn (reference 2 above) builds $K$ for the polynomial and the Gaussian (RBF) kernel in its
  equations (11) and (12); its experiments use the polynomial kernel with $\gamma = 1$,
  $c_0 = 1$, degree 2, the defaults of `-g`, `-c` and `-d`.

Example on 2000 points on two concentric circles. The input files come from the scripts
(with pip, replace `uv run` with `python3`); `out/` must exist, the program does not create
folders:

```bash
mkdir -p data out
uv run scripts/gen_data.py --kind circles -n 2000 --factor 0.3 --seed 0 -o data/circles_2k
uv run scripts/make_init.py data/circles_2k.pts -k 2 --seed 0 -o data/circles_2k.init
bin/main_serial -p data/circles_2k.pts -l data/circles_2k.init -k 2 -g 5 -o out/serial.lbs
```

| Script | Input → output |
|---|---|
| `gen_data.py` | `--kind circles\|moons\|blobs`, `-n`, `--seed` → `<prefix>.pts`, `<prefix>.true` |
| `make_init.py` | `.pts`, `-k`, `--method random\|kpp`, `--seed` → `.init` (balanced random or k-means++ in kernel space) |

`make_init.py --method kpp` chooses the seeds in the feature space of a kernel
(`--kernel rbf|poly|linear`, `--gamma`, `--coef0`, `--degree`): use the same values as the
clustering run. The file formats and the kernel definitions live in one module,
`scripts/kkm_format.py`, imported by the scripts; a wrong, truncated or missing input file ends
the script with a one-line error and exit code 1.

Points and labels are little-endian binary files:

| File | Layout |
|---|---|
| points `.pts` | `"KKMPNT01"` \| `uint64 n` \| `uint64 d` \| `n*d` × `float64`, row major |
| labels `.init`, `.lbs`, `.true` | `"KKMLBL01"` \| `uint64 n` \| `n` × `int32` |

The initial labels are written once, from a fixed seed, and read by every version (serial,
OpenMP, MPI), so all runs start from the same assignment and their outputs can be compared
label by label.

### Check

With the skeleton, the output must be identical to the input labels:

```bash
cmp data/circles_2k.init out/serial.lbs && echo identical
```

Once the algorithm is implemented, the output is compared with a NumPy reference implementation
and with the ground truth (`.true`) through the adjusted Rand index, and the OpenMP and MPI
outputs must be identical to the serial one for the same initial labels.
