from typing import Type, TypeVar

import numpy as np

from sardine._sardine import cache as _cache
from sardine.host.managed import _ndarray_args

T = TypeVar('T')

def create(type: Type[T], *args, **kwargs) -> T:
    """
    @brief Creates an instance of the requested type in the process-wide cache.

    @param type The type to instantiate.
    @param args The arguments to pass to the constructor of the requested type.
    @param kwargs The keyword arguments to pass to the constructor of the requested type.
    @return An instance of the requested type.
    @throws TypeError if the requested type is not supported by the module.

    Passing ``np.ndarray`` allocates a numpy array in the cache-backed shared memory:
    ``create(np.ndarray, shape, dtype=..., order='C'|'F')``.
    """
    if type is np.ndarray:
        shape, dtype, fortran = _ndarray_args(*args, **kwargs)
        return _cache.ndarray_create(shape, dtype, fortran)
    return type.__cache_create__(*args, **kwargs)
