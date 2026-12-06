"""Unit tests for sardine.sequenced: ring manifests + producer/consumer tensors.

Mirrors the C++ producer_consumer_test.cpp flow (RingSpanProCon / RingIntegerProCon)
through the Python bindings, exercising the numpy tensor special case.
"""

import uuid

import numpy as np
import pytest

import sardine.host.shm as shm_mod
from sardine import Context, Mapping, sequenced


def _shm_name():
    return f"/sardine_test_seq_{uuid.uuid4().hex}"


class TestBindings:
    def test_next_policy_values(self):
        assert {"last", "next", "check_next"} <= set(dir(sequenced.NextPolicy))

    def test_ring_issuer_is_a_buffer_issuer(self):
        issuer = sequenced.RingIssuer(shm_mod.bytes.Issuer(_shm_name()), 4)
        assert isinstance(issuer, sequenced.Issuer)
        assert issuer.scheme == "ring"

    def test_sequenced_context_is_a_context(self):
        assert isinstance(sequenced.Context(), Context)

    def test_reader_family_subscript_resolves_tensor(self):
        from sardine._sardine import sequenced as _seq
        # np.ndarray and any numeric dtype both map to the numpy endpoint.
        assert sequenced.Producer[np.ndarray] is _seq.Producer
        assert sequenced.Producer[np.int32] is _seq.Producer
        assert sequenced.Consumer[np.float64] is _seq.Consumer
        # bare (unsubscripted) family still resolves via from_manifest delegation.
        assert hasattr(sequenced.Producer, "__from_manifest__")


class TestNumpyManifest:
    def test_scalar_slot_manifest(self):
        issuer = sequenced.RingIssuer(shm_mod.bytes.Issuer(_shm_name()), 4)
        manifest = sequenced.make_manifest(np.int32, issuer, 1)

        assert manifest["scheme"] == "ring"
        ring = manifest["data"]
        # one slot is 1 int32 = 4 bytes; the payload region holds all 4 slots.
        assert ring["data"]["size"] == 1 * 4
        assert ring["payload"]["data"]["size"] == 4 * (1 * 4)
        assert ring["mapping"]["extent"] == [1]
        assert ring["mapping"]["data_type"]["bits"] == 32

    def test_span_slot_manifest(self):
        issuer = sequenced.RingIssuer(shm_mod.bytes.Issuer(_shm_name()), 4)
        manifest = sequenced.make_manifest(np.int32, issuer, 3)

        ring = manifest["data"]
        assert ring["mapping"]["extent"] == [3]
        # one slot is 3 int32 = 12 bytes
        assert ring["data"]["size"] == 3 * 4

    def test_negative_stride_rejected(self):
        issuer = sequenced.RingIssuer(shm_mod.bytes.Issuer(_shm_name()), 4)
        with pytest.raises(ValueError):
            sequenced.make_manifest(np.float32, issuer, Mapping(8)[::-1])

    def test_plain_object_raises_type_error(self):
        with pytest.raises(TypeError):
            sequenced.make_manifest(object)


class TestProducerConsumer:
    def test_span_round_trip(self):
        ring_size, span = 4, 3
        name = _shm_name()
        ctx = sequenced.Context()

        issuer = sequenced.RingIssuer(
            shm_mod.bytes.Issuer(name), ring_size, sequenced.NextPolicy.check_next
        )
        manifest = sequenced.make_manifest(np.int32, issuer, span)

        p = ctx.from_manifest(sequenced.Producer[np.int32], manifest)
        c = ctx.from_manifest(sequenced.Consumer[np.int32], manifest)

        # from_manifest created the shm; fill slot i with {i*10, i*10+1, i*10+2}.
        host = shm_mod.open(name, dtype=np.int32)
        assert host.size == ring_size * span
        for i in range(ring_size):
            for j in range(span):
                host[i * span + j] = i * 10 + j

        # Producer starts at slot 1, consumer at slot 0.
        assert list(p.view()) == [10, 11, 12]
        assert list(c.view()) == [0, 1, 2]

        p.view()[:] = 41
        p.send(ctx)
        assert list(p.view()) == [20, 21, 22]
        assert list(c.view()) == [0, 1, 2]

        c.recv(ctx)
        assert list(c.view()) == [41, 41, 41]
        assert list(p.view()) == [20, 21, 22]

        # Producer did not send, so a further recv leaves the consumer put.
        p.view()[:] = 42
        c.recv(ctx)
        assert list(c.view()) == [41, 41, 41]

        p.send(ctx)
        c.recv(ctx)
        assert list(c.view()) == [42, 42, 42]

        p.revert(ctx)
        c.revert(ctx)
        assert list(p.view()) == [42, 42, 42]
        assert list(c.view()) == [41, 41, 41]

    def test_view_is_zero_copy_into_shm(self):
        name = _shm_name()
        ctx = sequenced.Context()
        issuer = sequenced.RingIssuer(shm_mod.bytes.Issuer(name), 4)
        manifest = sequenced.make_manifest(np.float64, issuer, 2)

        p = ctx.from_manifest(sequenced.Producer[np.float64], manifest)
        view = p.view()
        assert isinstance(view, np.ndarray)
        assert view.dtype == np.float64

        # Writes through the view land in the backing shm.
        view[:] = [1.5, 2.5]
        host = shm_mod.open(name, dtype=np.float64)
        # producer starts at slot 1 -> elements [2:4] of the backing region.
        assert list(host[2:4]) == [1.5, 2.5]
