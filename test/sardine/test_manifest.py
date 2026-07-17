"""Unit tests for sardine.make_manifest and the issuer bindings it consumes."""

import uuid

import numpy as np
import pytest

import sardine
from sardine import Context, Mapping, sequenced
from sardine._sardine import memory as memory_mod, sync as sync_mod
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


class TestMapping:
    def test_full_mapping_reports_shape(self):
        m = Mapping(256, 128)
        assert m.extents == [256, 128]
        assert m.offset == 0
        assert m.base_count == 256 * 128
        assert m.is_contiguous

    def test_sub_mapping_offset_and_strides(self):
        m = Mapping(256, 128)[::2, 64:]
        assert m.extents == [128, 64]
        # first element is (0, 64) -> row-major element offset 64
        assert m.offset == 64
        # row stride doubles (step 2), column stride stays 1 (elements)
        assert m.strides == [256, 1]
        assert m.base_count == 256 * 128
        assert not m.is_contiguous

    def test_chained_slicing_keeps_root(self):
        m = Mapping(256, 128)[::2][:, 64:]
        assert m.extents == [128, 64]
        assert m.offset == 64
        assert m.base_count == 256 * 128


class TestNumpyManifest:
    def test_full_mapping_manifest(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(np.float32, issuer, Mapping(256, 128))

        assert manifest["scheme"] == "host"
        # backing region spans the whole allocation
        assert manifest["data"]["size"] == 256 * 128 * 4
        assert manifest["mapping"]["extent"] == [256, 128]
        assert manifest["mapping"]["offset"] == 0
        # contiguous -> strides omitted
        assert manifest["mapping"]["stride"] == []

    def test_sub_mapping_manifest(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        sub = Mapping(256, 128)[::2, 64:]
        manifest = sardine.make_manifest(np.float32, issuer, sub)

        # region is still sized for the full base, not the shrunken sub-view
        assert manifest["data"]["size"] == 256 * 128 * 4
        assert manifest["mapping"]["extent"] == [128, 64]
        # byte offset of element (0, 64) for float32
        assert manifest["mapping"]["offset"] == 64 * 4
        # byte strides: row 256 elements * 4, column 1 element * 4
        assert manifest["mapping"]["stride"] == [256 * 4, 1 * 4]

    def test_int_arg_simple_case(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(np.float64, issuer, 256)

        assert manifest["data"]["size"] == 256 * 8
        assert manifest["mapping"]["extent"] == [256]
        assert manifest["mapping"]["offset"] == 0

    def test_shape_tuple_arg(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        manifest = sardine.make_manifest(np.int32, issuer, (16, 8))

        assert manifest["data"]["size"] == 16 * 8 * 4
        assert manifest["mapping"]["extent"] == [16, 8]

    def test_negative_stride_rejected(self):
        issuer = host_mod.shm.Issuer(_shm_name())
        with pytest.raises(ValueError):
            sardine.make_manifest(np.float32, issuer, Mapping(256, 128)[::-1])

    def test_object_dtype_not_routed_to_numpy(self):
        # np.dtype(object) succeeds but must NOT be treated as a numpy manifest
        with pytest.raises(TypeError):
            sardine.make_manifest(object)
