"""Dtype-agnostic n-dimensional region descriptor with numpy-style slicing.

A :class:`Mapping` describes the *shape* of a memory region and, once sliced,
a strided/offset sub-view of it. It carries no data and no dtype: quantities are
expressed in *elements*, and the element size is bound later by
:func:`sardine.make_manifest`.

Slicing is delegated to numpy so that all the usual semantics (steps, negative
indices, ellipsis, integer indexing that drops a dimension, ...) come for free.
Internally we build a fake ``uint8`` array via ``as_strided`` over a 1-byte
buffer: it allocates nothing yet exposes numpy's real slicing machinery. Because
the element size is 1, numpy's byte strides and byte offsets are exactly the
element strides/offsets we want. We never read or write through this array.
"""

from __future__ import annotations

import numpy as np


def _contiguous_strides(shape):
    """Row-major (C) strides, in elements, for ``shape``."""
    strides = []
    acc = 1
    for extent in reversed(shape):
        strides.append(acc)
        acc *= extent
    strides.reverse()
    return tuple(strides)


class Mapping:
    """Numpy-style description of a region and (optionally) a sub-view of it.

    ``Mapping(256, 128)`` describes the full allocation. ``mapping[::2, 64:]``
    returns a new :class:`Mapping` that shares the same *root* allocation but
    views a strided/offset sub-region — mirroring how a numpy view relates to
    its base array.
    """

    __slots__ = ("_root", "_view")

    def __init__(self, *shape):
        shape = tuple(int(s) for s in shape)
        if any(s < 0 for s in shape):
            raise ValueError(f"Mapping shape must be non-negative, got {shape}")

        # A single byte is enough: as_strided never touches the buffer, it only
        # fabricates the shape/strides metadata that numpy slicing operates on.
        base = np.empty(1, dtype=np.uint8)
        root = np.lib.stride_tricks.as_strided(
            base, shape=shape, strides=_contiguous_strides(shape), writeable=False
        )
        self._root = root
        self._view = root

    @classmethod
    def _wrap(cls, root, view):
        obj = cls.__new__(cls)
        obj._root = root
        obj._view = view
        return obj

    def __getitem__(self, index) -> "Mapping":
        # numpy computes the sub-view; we keep the original root so the offset is
        # always measured against the base allocation, even across chained slices.
        return Mapping._wrap(self._root, self._view[index])

    @property
    def extents(self):
        """Shape of the current view, as a list of ints."""
        return [int(s) for s in self._view.shape]

    @property
    def strides(self):
        """Strides of the current view, in *elements*."""
        return [int(s) for s in self._view.strides]

    @property
    def offset(self):
        """Offset of the view's first element, in *elements*, relative to root."""
        view_ptr = self._view.__array_interface__["data"][0]
        root_ptr = self._root.__array_interface__["data"][0]
        return view_ptr - root_ptr

    @property
    def base_count(self):
        """Total number of elements in the root allocation."""
        return int(np.prod(self._root.shape)) if self._root.shape else 1

    @property
    def is_contiguous(self):
        """Whether the current view is C-contiguous (so strides may be omitted)."""
        return bool(self._view.flags["C_CONTIGUOUS"])

    def __repr__(self):
        return (
            f"Mapping(extents={self.extents}, strides={self.strides}, "
            f"offset={self.offset}, base_count={self.base_count})"
        )
