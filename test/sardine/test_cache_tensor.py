"""Unit tests for instantiating numpy ndarrays backed by the process-wide cache."""

import gc

import numpy as np
import pytest

import sardine.host.cache as cache


class TestCacheNdarray:
    def test_create_returns_ndarray_with_shape_and_dtype(self):
        arr = cache.create(np.ndarray, (4, 8), dtype=np.float32)
        assert isinstance(arr, np.ndarray)
        assert arr.shape == (4, 8)
        assert arr.dtype == np.float32
        assert arr.flags["C_CONTIGUOUS"]

    def test_create_is_zero_initialized(self):
        arr = cache.create(np.ndarray, (4, 8), dtype=np.float64)
        assert np.array_equal(arr, np.zeros((4, 8)))

    def test_create_is_writable_shared_buffer(self):
        arr = cache.create(np.ndarray, (2, 3), dtype=np.int32)
        arr[:] = np.arange(6).reshape(2, 3)
        assert np.array_equal(arr, np.arange(6).reshape(2, 3))

    def test_fortran_order_is_f_contiguous(self):
        arr = cache.create(np.ndarray, (4, 8), dtype=np.float32, order="F")
        assert arr.flags["F_CONTIGUOUS"]
        assert not arr.flags["C_CONTIGUOUS"]

    def test_each_create_is_independent(self):
        a = cache.create(np.ndarray, (2, 2), dtype=np.float32)
        b = cache.create(np.ndarray, (2, 2), dtype=np.float32)
        a[:] = 1.0
        b[:] = 2.0
        assert np.all(a == 1.0)
        assert np.all(b == 2.0)

    def test_array_outlives_scope(self):
        arr = cache.create(np.ndarray, (4,), dtype=np.float64)
        arr[:] = [1.0, 2.0, 3.0, 4.0]
        gc.collect()
        assert np.array_equal(arr, [1.0, 2.0, 3.0, 4.0])

    def test_unsupported_dtype_rejected(self):
        with pytest.raises(RuntimeError):
            cache.create(np.ndarray, (2, 2), dtype=object)

    def test_invalid_order_rejected(self):
        with pytest.raises(ValueError):
            cache.create(np.ndarray, (2, 2), dtype=np.float32, order="Z")
