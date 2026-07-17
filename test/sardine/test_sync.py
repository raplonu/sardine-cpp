"""Unit tests for sardine._sardine.sync (Semaphore, Mutex, SpinLock, LockState)."""

import uuid

import pytest

import sardine.host.managed as managed_mod
from sardine._sardine.sync import LockState, Mutex, Semaphore, SpinLock


def _shm_name():
    return f"/sardine_test_sync_{uuid.uuid4().hex}"


@pytest.fixture()
def managed():
    return managed_mod.create(_shm_name(), 4096)


class TestSemaphore:
    def test_create_returns_semaphore(self, managed):
        sem = managed.create(Semaphore, "sem", 1)
        assert isinstance(sem, Semaphore)

    def test_default_init_value_is_zero(self, managed):
        sem = managed.create(Semaphore, "sem")
        assert sem.acquire(False) is False

    def test_acquire_blocking_returns_true(self, managed):
        sem = managed.create(Semaphore, "sem", 1)
        assert sem.acquire(True) is True

    def test_acquire_non_blocking_true_when_permit_available(self, managed):
        sem = managed.create(Semaphore, "sem", 1)
        assert sem.acquire(False) is True

    def test_acquire_non_blocking_false_when_no_permit(self, managed):
        sem = managed.create(Semaphore, "sem", 0)
        assert sem.acquire(False) is False

    def test_release_default_adds_single_permit(self, managed):
        sem = managed.create(Semaphore, "sem", 0)
        sem.release()
        assert sem.acquire(False) is True
        assert sem.acquire(False) is False

    def test_release_count_adds_multiple_permits(self, managed):
        sem = managed.create(Semaphore, "sem", 0)
        sem.release(2)
        assert sem.acquire(False) is True
        assert sem.acquire(False) is True
        assert sem.acquire(False) is False

    def test_open_shares_state_with_create(self, managed):
        managed.create(Semaphore, "sem", 1)
        opened = managed.open(Semaphore, "sem")
        assert opened.acquire(False) is True
        assert opened.acquire(False) is False


class TestMutex:
    def test_create_returns_mutex(self, managed):
        mut = managed.create(Mutex, "mut")
        assert isinstance(mut, Mutex)

    def test_acquire_blocking_returns_true(self, managed):
        mut = managed.create(Mutex, "mut")
        assert mut.acquire(True) is True

    def test_acquire_non_blocking_true_when_unlocked(self, managed):
        mut = managed.create(Mutex, "mut")
        assert mut.acquire(False) is True

    def test_acquire_non_blocking_false_when_locked(self, managed):
        mut = managed.create(Mutex, "mut")
        mut.acquire(True)
        assert mut.acquire(False) is False

    def test_release_unlocks_for_next_acquire(self, managed):
        mut = managed.create(Mutex, "mut")
        mut.acquire(True)
        mut.release()
        assert mut.acquire(False) is True

    def test_open_shares_state_with_create(self, managed):
        managed.create(Mutex, "mut")
        opened = managed.open(Mutex, "mut")
        assert opened.acquire(False) is True
        assert opened.acquire(False) is False

    def test_open_or_create_returns_mutex(self, managed):
        mut = managed.open_or_create(Mutex, "mut")
        assert isinstance(mut, Mutex)


class TestLockState:
    def test_members(self):
        assert set(LockState.__members__) == {"Locked", "Unlocked"}

    def test_values_are_distinct(self):
        assert int(LockState.Locked) != int(LockState.Unlocked)


class TestSpinLock:
    def test_create_returns_spinlock(self, managed):
        lock = managed.create(SpinLock, "lock")
        assert isinstance(lock, SpinLock)

    def test_default_init_value_is_locked(self, managed):
        lock = managed.create(SpinLock, "lock")
        assert lock.value == LockState.Locked

    def test_create_with_unlocked_init_value(self, managed):
        lock = managed.create(SpinLock, "lock", LockState.Unlocked, False)
        assert lock.value == LockState.Unlocked

    def test_unlock_sets_value_unlocked(self, managed):
        lock = managed.create(SpinLock, "lock")
        lock.unlock()
        assert lock.value == LockState.Unlocked

    def test_lock_sets_value_locked(self, managed):
        lock = managed.create(SpinLock, "lock", LockState.Unlocked, False)
        lock.lock()
        assert lock.value == LockState.Locked

    def test_try_lock_succeeds_when_unlocked(self, managed):
        lock = managed.create(SpinLock, "lock", LockState.Unlocked, False)
        assert lock.try_lock() is True
        assert lock.value == LockState.Locked

    def test_try_lock_fails_when_locked(self, managed):
        lock = managed.create(SpinLock, "lock")
        assert lock.try_lock() is False

    # No test_open_* here: SpinLock stores its backing lock_state in shared
    # memory rather than a SpinLock itself (see spin_lock.hpp), but the generic
    # register_managed() still wires up __shm_open__ to `shm.open<SpinLock>()`,
    # which reinterprets those lock_state bytes as a SpinLock and segfaults.
