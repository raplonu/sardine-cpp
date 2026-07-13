
from sardine._sardine.region.host import local as bytes

import uuid
import numpy as np
import numpy.typing as npt

def open(tag: uuid.UUID, dtype: npt.DTypeLike = float) -> np.ndarray:
    """
    @brief Opens an anonymous local memory region by tag.

    @param tag The UUID identifying the local memory region.
    @param dtype The data type of the region.
    @return An ndarray representing the local memory region.
    """
    memory_v = bytes.open(tag)
    return np.frombuffer(memory_v, dtype=dtype)

def create(tag: uuid.UUID, size: int, dtype: npt.DTypeLike = float) -> np.ndarray:
    """
    @brief Creates an anonymous local memory region.

    @param tag The UUID identifying the local memory region.
    @param size The number of elements of dtype to allocate.
    @param dtype The data type of the region.
    @return An ndarray representing the local memory region.
    """
    size_in_bytes = size * np.dtype(dtype).itemsize
    memory_v = bytes.create(tag, size_in_bytes)
    return np.frombuffer(memory_v, dtype=dtype)

def open_or_create(tag: uuid.UUID, size: int, dtype: npt.DTypeLike = float) -> np.ndarray:
    """
    @brief Opens or creates an anonymous local memory region.

    @param tag The UUID identifying the local memory region.
    @param size The number of elements of dtype to allocate if creating.
    @param dtype The data type of the region.
    @return An ndarray representing the local memory region.
    """
    size_in_bytes = size * np.dtype(dtype).itemsize
    memory_v = bytes.open_or_create(tag, size_in_bytes)
    return np.frombuffer(memory_v, dtype=dtype)
