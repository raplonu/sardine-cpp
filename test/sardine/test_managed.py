"""Unit tests for sardine.host.managed (the Managed struct Python wrapper)."""

import uuid

import pytest

import sardine.host.managed as managed_mod


def _shm_name():
    return f"/sardine_test_managed_{uuid.uuid4().hex}"


class TestManaged:
    def test_create_returns_managed(self):
        m = managed_mod.create(_shm_name(), 4096)
        assert isinstance(m, managed_mod.Managed)

    def test_create_memory_total_matches_requested_size(self):
        m = managed_mod.create(_shm_name(), 4096)
        assert m.memory_total == 4096

    def test_create_memory_used_and_available_sum_to_total(self):
        m = managed_mod.create(_shm_name(), 4096)
        assert m.memory_used + m.memory_available == m.memory_total

    def test_create_named_is_empty(self):
        m = managed_mod.create(_shm_name(), 4096)
        assert list(m.named) == []
        assert len(m.named) == 0

    def test_repr_contains_used_and_total(self):
        m = managed_mod.create(_shm_name(), 4096)
        assert str(m.memory_used) in repr(m)
        assert str(m.memory_total) in repr(m)

    def test_open_missing_raises(self):
        with pytest.raises(RuntimeError):
            managed_mod.open(_shm_name())

    def test_open_or_create_returns_managed(self):
        m = managed_mod.open_or_create(_shm_name(), 4096)
        assert isinstance(m, managed_mod.Managed)

    def test_roundtrip_open_after_create(self):
        name = _shm_name()
        created = managed_mod.create(name, 4096)
        opened = managed_mod.open(name)
        assert opened.memory_total == created.memory_total

    def test_roundtrip_open_or_create_after_create(self):
        name = _shm_name()
        managed_mod.create(name, 4096)
        reopened = managed_mod.open_or_create(name, 4096)
        assert reopened.memory_total == 4096
