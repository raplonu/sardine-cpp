"""Sequenced (ring-buffered) producer/consumer support.

Mirrors the C++ ``sequenced`` flow (see test/lib/buffer/producer_consumer_test.cpp):
build a manifest from a *view* of some storage, then resolve it as a producer
(writes into the ring) or a consumer (reads from it). As in :mod:`sardine.manifest`,
a numeric numpy dtype is special-cased onto the numpy path, so ``np.float32`` &co.
describe a tensor view of a ring slot.
"""

from typing import Any, Type

import numpy as np

from sardine._sardine import sequenced as _sequenced

from .context import Context as _BaseContext
# Reuse the numpy-dtype detection and mapping normalisation from the memory path
# so both manifest builders agree on what "a tensor" is and how a shape is spelled.
from .manifest import _numeric_numpy_dtype_or_none, _as_mapping


class Context(_sequenced.Context, _BaseContext):
    pass


# Re-export the C++ bindings so users can spell everything through this module.
Issuer = _sequenced.Issuer
RingIssuer = _sequenced.RingIssuer
NextPolicy = _sequenced.NextPolicy


class _ReaderFamily:
    """Subscriptable selector for a reader endpoint (producer/consumer).

    Keyed on the element dtype, mirroring :func:`make_manifest`: the manifest that
    ``make_manifest(np.int32, ...)`` produced is resolved with
    ``Producer[np.int32]``. The result exposes ``__from_manifest__``, so it drops
    straight into the generic context resolver:

        manifest = sequenced.make_manifest(np.int32, issuer, shape)
        p = ctx.from_manifest(sequenced.Producer[np.int32], manifest)

    Any numeric numpy dtype selects the numpy-backed endpoint, while
    ``Producer[SomeBoundType]`` yields that type's own endpoint. ``np.ndarray`` is
    also accepted as an alias for the tensor endpoint. Used without a subscript it
    defaults to the tensor endpoint, so a bare
    ``ctx.from_manifest(sequenced.Producer, manifest)`` works too.
    """

    def __init__(self, name: str, tensor_cls: type):
        self._name = name
        self._tensor_cls = tensor_cls

    def __getitem__(self, type_: Type) -> type:
        return _reader_class(type_, self._tensor_cls)

    def __from_manifest__(self, ctx, manifest):
        return self._tensor_cls.__from_manifest__(ctx, manifest)

    def __repr__(self):
        return f"<sequenced.{self._name}[...]>"


Producer = _ReaderFamily("Producer", _sequenced.Producer)
Consumer = _ReaderFamily("Consumer", _sequenced.Consumer)


def make_manifest(type_: Type, *args: Any, **kwargs: Any):
    """Build a sequenced manifest for ``type_`` by delegating to its ``__make_manifest__``.

    When ``type_`` is a numeric numpy dtype (e.g. ``np.float32``) the request is
    routed to the numpy path instead: it expects a sequenced ``Issuer`` (typically
    a :class:`RingIssuer`) and a mapping (a :class:`sardine.Mapping`, an int element
    count, or a shape tuple) and emits a manifest describing one ring slot's view.
    See ``_make_numpy_manifest``.

    @param type_ The type to build a manifest for, or a numeric numpy dtype.
    @param args, kwargs Forwarded to ``type_.__make_manifest__`` (or the numpy path).
    @throws TypeError if ``type_`` does not support manifest creation.
    """
    dtype = _numeric_numpy_dtype_or_none(type_)
    if dtype is not None:
        return _make_numpy_manifest(dtype, *args, **kwargs)

    make = getattr(type_, "__make_manifest__", None)
    if make is not None:
        return make(*args, **kwargs)

    raise TypeError(f"sardine.sequenced.make_manifest: {type_!r} does not support manifest creation")


def _reader_class(type_: Type, tensor_cls: Type) -> Type:
    """Pick the reader class: the numpy-backed endpoint for tensors, else ``type_`` itself."""
    if type_ is np.ndarray or _numeric_numpy_dtype_or_none(type_) is not None:
        return tensor_cls
    return type_


def _make_numpy_manifest(dtype, issuer, mapping, *, is_const: bool = False):
    """Build a sequenced manifest for a numpy ``dtype`` slot described by ``mapping``.

    The emitted mapping carries the (sub-)view's extents, byte strides and byte
    offset; the sequenced issuer (e.g. the ring) derives the backing-region size
    from the mapping span and its own slot count, so no total size is passed here.
    """
    dtype = np.dtype(dtype)
    m = _as_mapping(mapping)
    itemsize = dtype.itemsize

    elem_strides = m.strides
    # Manifest strides/offset are unsigned; reversed slices (negative strides)
    # can't be represented, so reject them explicitly rather than corrupt.
    if any(s < 0 for s in elem_strides):
        raise ValueError(
            "sardine.sequenced.make_manifest: negative strides (reversed slices) are "
            "not supported by the manifest"
        )

    # Omit strides when the view is contiguous: the reader then reconstructs
    # row-major strides from the extents.
    byte_strides = [] if m.is_contiguous else [s * itemsize for s in elem_strides]

    return issuer.make_manifest(
        extents=m.extents,
        strides=byte_strides,
        dtype=dtype,
        offset=m.offset * itemsize,
        is_const=is_const,
    )
