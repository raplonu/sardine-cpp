from sardine._sardine import sequenced as _sequenced

from .context import Context as _BaseContext


class Context(_sequenced.Context, _BaseContext):
    pass
