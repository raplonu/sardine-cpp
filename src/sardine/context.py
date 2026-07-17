from typing import Any, Type

from sardine._sardine import Context as _Context


def from_manifest(ctx: _Context, type_: Type, manifest: Any):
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

    raise TypeError(
        f"sardine.Context.from_manifest: {type_!r} does not support manifest resolution"
    )


class Context(_Context):
    from_manifest = from_manifest
