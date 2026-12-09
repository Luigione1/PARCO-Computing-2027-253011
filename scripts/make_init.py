#!/usr/bin/env python3
"""Write the initial assignment ONCE; the serial, OpenMP and MPI runs all read this file.

random : balanced random assignment (labels 0..k-1 repeated, shuffled)
kpp    : k-means++ in feature space, d2(i,c) = K_ii + K_cc - 2 K_ic. Only k rows of K are
         evaluated, so it works for n far beyond what a full kernel matrix allows.
         Use the same --kernel/--gamma/--coef0/--degree as the clustering run.
"""
import argparse

import numpy as np

from kkm_format import add_kernel_args, exit_on_error, kernel_row, read_points, write_labels


def main():

    ap = argparse.ArgumentParser()
    ap.add_argument("points")
    ap.add_argument("-k", type=int, required=True)
    ap.add_argument("--method", choices=["random", "kpp"], default="random")

    add_kernel_args(ap)

    ap.add_argument("--seed", type=int, default=0)
    ap.add_argument("-o", "--out", required=True)
    a = ap.parse_args()

    X = read_points(a.points)
    n = len(X)

    rng = np.random.default_rng(a.seed)
    kern = dict(kind=a.kernel, gamma=a.gamma, coef0=a.coef0, degree=a.degree)

    if a.method == "random":
        lab = np.arange(n) % a.k
        rng.shuffle(lab)

    else: # k-means++

        # sq[i] = ||x_i||^2 = sum over the d coordinates of x_i[t]^2 (one value per point):
        # X * X squares every coordinate, sum(axis=1) adds the d values of each row
        sq = np.sum(X * X, axis=1)

        # diag[i] = K_ii = ||phi(x_i)||^2, from sq without forming K
        if a.kernel == "rbf":
            diag = np.ones(n)                                   # exp(-gamma * 0) = 1
        elif a.kernel == "linear":
            diag = sq                                           # x_i . x_i
        else:
            diag = (a.gamma * sq + a.coef0) ** a.degree         # (gamma x_i . x_i + coef0)^degree

        c = int(rng.integers(n))

        d2 = np.maximum(diag + diag[c] - 2.0 * kernel_row(X, sq, c, **kern), 0.0)

        lab = np.zeros(n, dtype=np.int64)

        for j in range(1, a.k):

            c = int(rng.choice(n, p=d2 / d2.sum()))
            dn = np.maximum(diag + diag[c] - 2.0 * kernel_row(X, sq, c, **kern), 0.0)
            lab[dn < d2] = j
            d2 = np.minimum(d2, dn)

    write_labels(a.out, lab)
    print(f"{a.out}: n={n} k={a.k} method={a.method} sizes={np.bincount(lab, minlength=a.k).tolist()}")


if __name__ == "__main__":
    exit_on_error(main)
