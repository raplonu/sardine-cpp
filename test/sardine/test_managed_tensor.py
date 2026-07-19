"""Unit tests for instantiating numpy ndarrays backed by managed shared memory."""

import gc
import uuid

import numpy as np
import pytest

import sardine.host.managed as managed_mod


def _shm_name():
    return f"/sardine_test_managed_tensor_{uuid.uuid4().hex}"


class TestManagedNdarray:
    def test_create_returns_ndarray_with_shape_and_dtype(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        arr = m.create(np.ndarray, "img", (4, 8), dtype=np.float32)

        assert isinstance(arr, np.ndarray)
        assert arr.shape == (4, 8)
        assert arr.dtype == np.float32
        assert arr.flags["C_CONTIGUOUS"]

    def test_create_is_zero_initialized(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        arr = m.create(np.ndarray, "img", (4, 8), dtype=np.float64)
        assert np.array_equal(arr, np.zeros((4, 8)))

    def test_open_aliases_same_buffer(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        arr = m.create(np.ndarray, "img", (2, 3), dtype=np.int32)
        arr[:] = np.arange(6).reshape(2, 3)

        same = m.open(np.ndarray, "img")
        assert same.shape == (2, 3)
        assert same.dtype == np.int32
        assert np.array_equal(same, np.arange(6).reshape(2, 3))

        # writes propagate both ways (shared buffer, not a copy)
        same[0, 0] = 99
        assert arr[0, 0] == 99

    def test_fortran_order_is_f_contiguous(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        arr = m.create(np.ndarray, "img", (4, 8), dtype=np.float32, order="F")

        assert arr.flags["F_CONTIGUOUS"]
        assert not arr.flags["C_CONTIGUOUS"]
        assert arr.shape == (4, 8)

    def test_fortran_order_roundtrips_on_open(self):
        name = _shm_name()
        m = managed_mod.create(name, 1 << 20)
        arr = m.create(np.ndarray, "img", (3, 5), dtype=np.int32, order="F")
        arr[:] = np.arange(15).reshape(3, 5)

        # open reads the stored order flag; the reopened view is F-contiguous and equal.
        same = m.open(np.ndarray, "img")
        assert same.flags["F_CONTIGUOUS"]
        assert np.array_equal(same, np.arange(15).reshape(3, 5))
        same[2, 4] = 123
        assert arr[2, 4] == 123

    def test_invalid_order_rejected(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        with pytest.raises(ValueError):
            m.create(np.ndarray, "img", (2, 2), dtype=np.float32, order="Z")

    @pytest.mark.parametrize("dtype", [object, np.str_, np.void, "S4"])
    def test_unsupported_dtype_rejected(self, dtype):
        m = managed_mod.create(_shm_name(), 1 << 20)
        with pytest.raises(RuntimeError):
            m.create(np.ndarray, "img", (2, 2), dtype=dtype)

    def test_unsupported_dtype_does_not_leave_entity(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        with pytest.raises(RuntimeError):
            m.create(np.ndarray, "img", (2, 2), dtype=object)
        # rejection happens before allocation, so nothing is left behind
        assert not m.exists(np.ndarray, "img")

    def test_exists_and_destroy(self):
        m = managed_mod.create(_shm_name(), 1 << 20)
        assert not m.exists(np.ndarray, "img")
        m.create(np.ndarray, "img", (2, 2), dtype=np.float32)
        assert m.exists(np.ndarray, "img")
        m.destroy(np.ndarray, "img")
        assert not m.exists(np.ndarray, "img")

    def test_open_or_create_reuses_existing(self):
        name = _shm_name()
        m = managed_mod.create(name, 1 << 20)
        arr = m.open_or_create(np.ndarray, "img", (3,), dtype=np.float32)
        arr[:] = [1.0, 2.0, 3.0]

        again = m.open_or_create(np.ndarray, "img", (3,), dtype=np.float32)
        assert np.array_equal(again, [1.0, 2.0, 3.0])

    def test_array_outlives_managed_handle(self):
        # The numpy array's capsule keeps the segment mapped even after the
        # Managed handle is dropped.
        m = managed_mod.create(_shm_name(), 1 << 20)
        arr = m.create(np.ndarray, "img", (4,), dtype=np.float64)
        arr[:] = [1.0, 2.0, 3.0, 4.0]

        del m
        gc.collect()

        assert np.array_equal(arr, [1.0, 2.0, 3.0, 4.0])
        arr[0] = 42.0
        assert arr[0] == 42.0
