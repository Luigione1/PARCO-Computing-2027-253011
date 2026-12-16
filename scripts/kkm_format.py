"""File formats and kernels shared by the data-generation scripts. Same layout as src/kkm_io.c.

points file : b"KKMPNT01" | uint64 n | uint64 d | n*d float64 (row major, little endian)
labels file : b"KKMLBL01" | uint64 n | n int32                 (.init, .lbs, .true)

read_points raises FormatError with a message that names the file; scripts call exit_on_error()
so that a wrong or truncated file ends with that message instead of a traceback.
"""
import struct
import sys

import numpy as np

MAGIC_POINTS = b"KKMPNT01"
MAGIC_LABELS = b"KKMLBL01"
MAGIC_LEN = 8
KERNELS = ("rbf", "poly", "linear")


class FormatError(Exception):
    """A file that is not in the expected KKM format (wrong magic, truncated, bad shape)."""


def _read_exact(f, path, size, what):

    data = f.read(size)

    if len(data) != size:
        raise FormatError(f"{path}: truncated {what}")

    return data


def _read_array(f, path, dtype, count, what):
    # np.fromfile returns fewer elements, without an error, when the file is short

    a = np.fromfile(f, dtype=dtype, count=count)

    if a.size != count:
        raise FormatError(f"{path}: truncated {what}, expected {count} values, found {a.size}")
    
    return a


def read_points(path):
    """Return the points as an (n, d) float64 array."""
    with open(path, "rb") as f:

        if _read_exact(f, path, MAGIC_LEN, "magic") != MAGIC_POINTS:
            raise FormatError(f"{path}: not a points file (bad magic)")

        # header: two uint64 (n, d). "<" = little endian , "Q" = uint64 (8 bytes)
        n, d = struct.unpack("<QQ", _read_exact(f, path, 16, "header"))

        if n == 0 or d == 0:
            raise FormatError(f"{path}: invalid size n={n} d={d}")

        # data: n*d float64 ("<f8" = little-endian 8-byte float), row major as in the C code:
        # point i is values [i*d, i*d + d), so reshape(n, d) makes row i = point i
        return _read_array(f, path, "<f8", n * d, "data").reshape(n, d)


def read_labels(path):
    """Return the labels (.init, .lbs, .true) as an (n,) int32 array."""
    with open(path, "rb") as f:

        if _read_exact(f, path, MAGIC_LEN, "magic") != MAGIC_LABELS:
            raise FormatError(f"{path}: not a labels file (bad magic)")

        (n,) = struct.unpack("<Q", _read_exact(f, path, 8, "header"))

        if n == 0:
            raise FormatError(f"{path}: invalid size n={n}")

        return _read_array(f, path, "<i4", n, "labels")


def write_points(path, X):

    X = np.ascontiguousarray(X, dtype="<f8")

    if X.ndim != 2:
        raise ValueError(f"points must be a 2-D array, got shape {X.shape}")

    with open(path, "wb") as f:
        f.write(MAGIC_POINTS)
        f.write(struct.pack("<QQ", X.shape[0], X.shape[1]))
        X.tofile(f)


def write_labels(path, y):

    y = np.ascontiguousarray(y, dtype="<i4")

    if y.ndim != 1:
        raise ValueError(f"labels must be a 1-D array, got shape {y.shape}")

    with open(path, "wb") as f:
        f.write(MAGIC_LABELS)
        f.write(struct.pack("<Q", y.shape[0]))
        y.tofile(f)


# ---- kernel used by make_init.py for k-means++ seeding in feature space -------------------
#   linear : x . y
#   poly   : (gamma x . y + coef0) ** degree
#   rbf    : exp(-gamma ||x - y||^2)

def kernel_row(X, sq, i, kind, gamma, coef0=1.0, degree=2):
    """Row i of the kernel matrix, without forming the matrix; sq[j] = ||x_j||^2."""
    
    g = X @ X[i]

    if kind == "linear":
        return g

    if kind == "poly":
        return (gamma * g + coef0) ** degree
    
    return np.exp(-gamma * np.maximum(sq + sq[i] - 2.0 * g, 0.0))


def add_kernel_args(ap):
    """The same kernel options in every script that needs a kernel."""
    ap.add_argument("--kernel", choices=KERNELS, default="rbf")
    ap.add_argument("--gamma", type=float, default=1.0)
    ap.add_argument("--coef0", type=float, default=1.0, help="poly only")
    ap.add_argument("--degree", type=int, default=2, help="poly only")


def exit_on_error(main):
    """Run main(); turn a FormatError or a missing file into a one-line message and exit 1."""
    try:
        main()
    except (FormatError, OSError) as e:
        sys.exit(f"error: {e}")
