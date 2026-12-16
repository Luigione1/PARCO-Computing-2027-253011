#!/usr/bin/env python3
"""Generate a dataset + ground truth in the KKM binary format (see kkm_format.py).

Writes <out>.pts (points) and <out>.true (ground-truth labels).
"""
import argparse
import sys

import numpy as np
from sklearn.datasets import make_blobs, make_circles, make_moons

from kkm_format import exit_on_error, write_labels, write_points


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kind", choices=["circles", "moons", "blobs"], required=True)
    ap.add_argument("-n", type=int, required=True)
    ap.add_argument("-d", type=int, default=2, help="only used by blobs")
    ap.add_argument("-k", type=int, default=2, help="only used by blobs")
    ap.add_argument("--noise", type=float, default=0.05)
    ap.add_argument("--factor", type=float, default=0.3, help="circles: inner/outer radius")
    ap.add_argument("--std", type=float, default=1.0, help="blobs: standard deviation of each blob")
    ap.add_argument("--seed", type=int, default=0)
    ap.add_argument("-o", "--out", required=True, help="prefix: writes <out>.pts and <out>.true")
    a = ap.parse_args()

    if a.kind == "circles":
        X, y = make_circles(n_samples=a.n, factor=a.factor, noise=a.noise, random_state=a.seed)
    elif a.kind == "moons":
        X, y = make_moons(n_samples=a.n, noise=a.noise, random_state=a.seed)
    else:
        X, y = make_blobs(n_samples=a.n, n_features=a.d, centers=a.k, cluster_std=a.std,
                          random_state=a.seed)

    write_points(a.out + ".pts", X)
    write_labels(a.out + ".true", y)
    print(f"{a.out}: n={X.shape[0]} d={X.shape[1]} k={len(np.unique(y))}", file=sys.stderr)


if __name__ == "__main__":
    exit_on_error(main)
