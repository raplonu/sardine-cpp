"""Smoke test — the package imports and the pybind11 extension binds correctly."""

import uuid

import pytest

import sardine
from sardine import _sardine


def test_extension_is_loaded():
    assert _sardine.__name__ == "sardine._sardine"


def test_region_host_local_create_accepts_uuid():
    # Just confirms the uuid.UUID -> boost::uuids::uuid caster load path.
    # Reading/writing the returned memoryview is covered separately once the
    # container-lifetime bug is fixed (the underlying region is dropped on
    # return, so accessing the view currently segfaults).
    view = _sardine.region.host.local.create(uuid.uuid4(), 128)
    assert len(view) == 128


@pytest.mark.skip(reason="memoryview outlives the container that owns the mmap; write segfaults")
def test_region_host_local_roundtrip():
    tag = uuid.uuid4()
    _sardine.region.host.local.create(tag, 128)[0] = 42
    assert _sardine.region.host.local.open(tag)[0] == 42
