"""Smoke test — the package imports and the pybind11 extension binds correctly."""

import uuid

import sardine
from sardine import _sardine


def test_extension_is_loaded():
    assert _sardine.__name__ == "sardine._sardine"


def test_region_host_local_roundtrip():
    tag = uuid.uuid4()
    view = _sardine.region.host.local.create(tag, 128)
    assert len(view) == 128

    view[0] = 42
    reopened = _sardine.region.host.local.open(tag)
    assert reopened[0] == 42
