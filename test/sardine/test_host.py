"""Unit tests for sardine.host Python wrappers (shm, file, local, cache)."""

import uuid

import numpy as np
import pytest

import sardine.host.shm as shm_mod
import sardine.host.file as file_mod
import sardine.host.local as local_mod
import sardine.host.cache as cache_mod
from sardine._sardine.sync import LockState, Mutex, Semaphore, SpinLock


# ---------------------------------------------------------------------------
# local
# ---------------------------------------------------------------------------

class TestLocalHost:
    def test_create_returns_ndarray(self):
        arr = local_mod.create(uuid.uuid4(), 16)
        assert isinstance(arr, np.ndarray)

    def test_create_length_reflects_size(self):
        arr = local_mod.create(uuid.uuid4(), 16, dtype=np.float64)
        assert len(arr) == 16

    def test_create_length_with_int32(self):
        arr = local_mod.create(uuid.uuid4(), 16, dtype=np.int32)
        assert len(arr) == 16

    def test_create_dtype_is_respected(self):
        arr = local_mod.create(uuid.uuid4(), 8, dtype=np.float32)
        assert arr.dtype == np.float32

    def test_roundtrip(self):
        tag = uuid.uuid4()
        region = local_mod.create(tag, 8)  # keep alive: local memory lives only while a handle exists
        region[0] = 1.0
        assert local_mod.open(tag)[0] == 1.0


# ---------------------------------------------------------------------------
# shm
# ---------------------------------------------------------------------------

def _shm_name():
    return f"/sardine_test_{uuid.uuid4().hex}"


class TestShmHost:
    def test_create_returns_ndarray(self):
        arr = shm_mod.create(_shm_name(), 16)
        assert isinstance(arr, np.ndarray)

    def test_create_length_reflects_size(self):
        arr = shm_mod.create(_shm_name(), 16, dtype=np.float64)
        assert len(arr) == 16

    def test_create_length_with_int32(self):
        arr = shm_mod.create(_shm_name(), 16, dtype=np.int32)
        assert len(arr) == 16

    def test_create_dtype_is_respected(self):
        arr = shm_mod.create(_shm_name(), 8, dtype=np.float32)
        assert arr.dtype == np.float32

    def test_open_or_create_returns_ndarray(self):
        arr = shm_mod.open_or_create(_shm_name(), 16)
        assert isinstance(arr, np.ndarray)

    def test_roundtrip(self):
        name = _shm_name()
        shm_mod.create(name, 8)[0] = 42.0
        assert shm_mod.open(name)[0] == 42.0


# ---------------------------------------------------------------------------
# file
# ---------------------------------------------------------------------------

class TestFileHost:
    @pytest.fixture()
    def tmp_path_str(self, tmp_path):
        return str(tmp_path / "sardine_test.bin")

    def test_create_returns_ndarray(self, tmp_path_str):
        arr = file_mod.create(tmp_path_str, 16)
        assert isinstance(arr, np.ndarray)

    def test_create_length_reflects_size(self, tmp_path_str):
        arr = file_mod.create(tmp_path_str, 16, dtype=np.float64)
        assert len(arr) == 16

    def test_create_length_with_int32(self, tmp_path_str):
        arr = file_mod.create(tmp_path_str, 16, dtype=np.int32)
        assert len(arr) == 16

    def test_create_dtype_is_respected(self, tmp_path_str):
        arr = file_mod.create(tmp_path_str, 8, dtype=np.float32)
        assert arr.dtype == np.float32

    def test_open_or_create_returns_ndarray(self, tmp_path_str):
        arr = file_mod.open_or_create(tmp_path_str, 16)
        assert isinstance(arr, np.ndarray)

    def test_roundtrip(self, tmp_path_str):
        file_mod.create(tmp_path_str, 8)[0] = 99.0
        assert file_mod.open(tmp_path_str)[0] == 99.0


# ---------------------------------------------------------------------------
# cache
# ---------------------------------------------------------------------------

class TestCacheHost:
    def test_create_with_args_returns_requested_type(self):
        sem = cache_mod.create(Semaphore, 1)
        assert isinstance(sem, Semaphore)

    def test_create_with_no_args_returns_requested_type(self):
        # Regression test: __cache_create__ used to raise "Could not activate
        # keep_alive!" for zero-arg initializers (e.g. Mutex.add_default())
        # because register_managed()'s default policy ties the returned
        # object's lifetime to a first constructor argument that, for cache
        # creation, doesn't exist.
        mut = cache_mod.create(Mutex)
        assert isinstance(mut, Mutex)

    def test_created_semaphore_is_usable(self):
        sem = cache_mod.create(Semaphore, 1)
        assert sem.acquire(False) is True
        assert sem.acquire(False) is False

    def test_created_mutex_is_usable(self):
        mut = cache_mod.create(Mutex)
        assert mut.acquire(True) is True
        mut.release()

    def test_created_spinlock_respects_init_value(self):
        lock = cache_mod.create(SpinLock, LockState.Unlocked, False)
        assert lock.value == LockState.Unlocked

    def test_each_call_creates_an_independent_instance(self):
        # Every __cache_create__ call is tagged with a fresh random uuid, so
        # two calls never alias the same underlying semaphore.
        sem1 = cache_mod.create(Semaphore, 0)
        sem2 = cache_mod.create(Semaphore, 1)
        assert sem1.acquire(False) is False
        assert sem2.acquire(False) is True
