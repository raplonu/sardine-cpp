"""Unit tests for sardine.make_manifest and the issuer bindings it consumes."""

import uuid

import pytest

import sardine
from sardine._sardine import Context, memory as memory_mod, sequenced, sync as sync_mod
from sardine._sardine.region import host as host_mod


def _shm_name():
    return f"/sardine_test_manifest_{uuid.uuid4().hex}"


class TestIssuers:
    def test_shm_issuer_is_a_memory_issuer(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        assert isinstance(issuer, memory_mod.Issuer)
        assert issuer.scheme == "host"

    def test_file_issuer_is_a_memory_issuer(self, tmp_path):
        issuer = host_mod.file.Issuer(str(tmp_path / "sardine_test_manifest.bin"))
        assert isinstance(issuer, memory_mod.Issuer)
        assert issuer.scheme == "host"

    def test_local_issuer_without_tag(self):
        issuer = host_mod.local.Issuer()
        assert isinstance(issuer, memory_mod.Issuer)

    def test_local_issuer_with_tag(self):
        issuer = host_mod.local.Issuer(uuid.uuid4())
        assert isinstance(issuer, memory_mod.Issuer)


class TestMakeManifest:
    def test_spin_lock_make_manifest_uses_issuer(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(sync_mod.SpinLock, issuer, True)

        assert isinstance(manifest, list)
        assert len(manifest) == 2

        data_manifest, sleep = manifest
        assert data_manifest["scheme"] == "host"
        assert sleep is True

    def test_type_without_make_manifest_raises_type_error(self):
        with pytest.raises(TypeError):
            sardine.make_manifest(sync_mod.Semaphore)

    def test_plain_object_raises_type_error(self):
        with pytest.raises(TypeError):
            sardine.make_manifest(object)


class TestContextInheritance:
    def test_sequenced_context_is_a_context(self):
        assert isinstance(sequenced.Context(), Context)


class TestFromManifest:
    @pytest.mark.parametrize("make_ctx", [Context, sequenced.Context])
    def test_spin_lock_round_trip(self, make_ctx):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(sync_mod.SpinLock, issuer, True)

        ctx = make_ctx()
        spin_lock = ctx.from_manifest(sync_mod.SpinLock, manifest)

        assert isinstance(spin_lock, sync_mod.SpinLock)
        spin_lock.unlock()
        assert spin_lock.value == sync_mod.LockState.Unlocked

    def test_type_without_from_manifest_raises_type_error(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(sync_mod.SpinLock, issuer, True)

        ctx = Context()
        with pytest.raises(TypeError):
            ctx.from_manifest(sync_mod.Semaphore, manifest)
