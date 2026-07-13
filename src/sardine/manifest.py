from typing import Any, Type, Union

import numpy as np

from sardine._sardine import Context

from .mapping import Mapping


def make_manifest(type_: Type, *args: Any, **kwargs: Any):
    """
    @brief Builds a manifest for `type_` by delegating to its `__make_manifest__`.

    When `type_` is a numeric numpy dtype (e.g. `np.float32`), the request is
    routed to the numpy path instead: it expects an `Issuer` and a mapping
    (a `Mapping`, an int element count, or a shape tuple) and emits a manifest
    describing the full backing region plus the extents/strides/offset of the
    (possibly sub-) view. See `_make_numpy_manifest`.

    @param type_ The type to build a manifest for. Must expose a `__make_manifest__`
                 static method (as bound by `sardine::sardine_register` on the C++ side),
                 or be a numeric numpy dtype.
    @param args, kwargs Forwarded to `type_.__make_manifest__` (or the numpy path).
    @throws TypeError if `type_` does not support manifest creation.
    """
    dtype = _numeric_numpy_dtype_or_none(type_)
    if dtype is not None:
        return _make_numpy_manifest(dtype, *args, **kwargs)

    make = getattr(type_, "__make_manifest__", None)

    if make is not None:
        return make(*args, **kwargs)

    raise TypeError(f"sardine.make_manifest: {type_!r} does not support manifest creation")


def _numeric_numpy_dtype_or_none(type_: Any):
    """Return `np.dtype(type_)` if it is a numeric dtype, else None.

    Only bool/int/uint/float/complex dtypes are treated as numpy manifests. This
    deliberately excludes object ('O') and other flexible dtypes so that plain
    Python types (e.g. `object`) still fall through to the `__make_manifest__`
    path and raise TypeError as before.
    """
    try:
        dtype = np.dtype(type_)
    except (TypeError, ValueError):
        return None
    return dtype if dtype.kind in "biufc" else None


def _as_mapping(mapping: Union[Mapping, int, tuple]) -> Mapping:
    if isinstance(mapping, Mapping):
        return mapping
    if isinstance(mapping, (int, np.integer)):
        return Mapping(int(mapping))
    if isinstance(mapping, tuple):
        return Mapping(*mapping)
    raise TypeError(
        "sardine.make_manifest: numpy mapping must be a Mapping, an int element "
        f"count, or a shape tuple, got {mapping!r}"
    )


def _make_numpy_manifest(dtype, issuer, mapping, *, is_const: bool = False):
    """Build a memory manifest for a numpy `dtype` region described by `mapping`.

    The backing region is sized for the *root* allocation (so slicing does not
    shrink it), while the emitted mapping carries the (sub-)view's extents,
    byte strides and byte offset.
    """
    dtype = np.dtype(dtype)
    m = _as_mapping(mapping)
    itemsize = dtype.itemsize

    elem_strides = m.strides
    # Manifest strides/offset are unsigned; reversed slices (negative strides)
    # can't be represented, so reject them explicitly rather than corrupt.
    if any(s < 0 for s in elem_strides):
        raise ValueError(
            "sardine.make_manifest: negative strides (reversed slices) are not "
            "supported by the manifest"
        )

    # Omit strides when the view is contiguous: the reader then reconstructs
    # row-major strides from the extents.
    byte_strides = [] if m.is_contiguous else [s * itemsize for s in elem_strides]

    return issuer.make_manifest(
        extents=m.extents,
        strides=byte_strides,
        dtype=dtype,
        offset=m.offset * itemsize,
        total_byte_size=m.base_count * itemsize,
        is_const=is_const,
    )


def from_manifest(ctx: Context, type_: Type, manifest: Any):
    """
    @brief Resolves `manifest` into an instance of `type_` using `ctx`.

    @param ctx A sardine.Context (or subclass, e.g. sequenced.Context).
    @param type_ The type to resolve. Must expose a `__from_manifest__` static method
                 (as bound by `sardine::sardine_register` on the C++ side) accepting
                 `ctx`'s concrete type.
    @param manifest The manifest describing how to build the value.
    @throws TypeError if `type_` does not support manifest resolution.
    """
    read = getattr(type_, "__from_manifest__", None)

    if read is not None:
        return read(ctx, manifest)

    raise TypeError(f"sardine.Context.from_manifest: {type_!r} does not support manifest resolution")


# Attached to the base Context class so sequenced.Context (which inherits from
# Context in pybind11) picks it up too, without needing a second attachment.
Context.from_manifest = from_manifest