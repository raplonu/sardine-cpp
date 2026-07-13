from typing import Any, Type

from sardine._sardine import Context


def make_manifest(type_: Type, *args: Any, **kwargs: Any):
    """
    @brief Builds a manifest for `type_` by delegating to its `__make_manifest__`.

    @param type_ The type to build a manifest for. Must expose a `__make_manifest__`
                 static method (as bound by `sardine::sardine_register` on the C++ side).
    @param args, kwargs Forwarded to `type_.__make_manifest__`.
    @throws TypeError if `type_` does not support manifest creation.
    """
    make = getattr(type_, "__make_manifest__", None)

    if make is not None:
        return make(*args, **kwargs)

    raise TypeError(f"sardine.make_manifest: {type_!r} does not support manifest creation")


def from_manifest(ctx: Context, type_: Type, manifest: Any):
    """
    @brief Resolves `manifest` into an instance of `type_` using `ctx`.

    @param ctx A sardine.Context (or subclass, e.g. sequenced.Context).
    @param type_ The type to resolve. Must expose a `__from_manifest__` static method
                 (as bound by `sardine::sardine_register` on the C++ side) accepting
                 `ctx`'s concrete type.
    @param manifest The manifest describing how to build the value.
    @throws TypeError if `type_` does not support manifest resolution.
    """
    read = getattr(type_, "__from_manifest__", None)

    if read is not None:
        return read(ctx, manifest)

    raise TypeError(f"sardine.Context.from_manifest: {type_!r} does not support manifest resolution")


# Attached to the base Context class so sequenced.Context (which inherits from
# Context in pybind11) picks it up too, without needing a second attachment.
Context.from_manifest = from_manifest