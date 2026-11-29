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

## Repository layout (planned)

```
include/    headers
src/        serial, OpenMP and MPI sources (one shared copy of the numeric kernels)
scripts/    data generation, initial labels, reference implementation, label check, job files
results/    raw timings (CSV) and plots
```

## Build and run

To be completed when the serial version is in place.
