
from sardine._sardine.region.host import file as bytes

import numpy as np
import numpy.typing as npt

def open(name: str, dtype: npt.DTypeLike = float, read_only: bool = False) -> np.ndarray:
    """
    @brief Opens a file-backed memory-mapped region.

    @param name The file path of the memory-mapped region.
    @param dtype The data type of the region.
    @param read_only Whether to open the region in read-only mode.
    @return An ndarray representing the memory-mapped region.
    """
    memory_v = bytes.open(name, read_only)

    return np.frombuffer(memory_v, dtype=dtype)

def create(name: str, size: int, dtype: npt.DTypeLike = float, read_only: bool = False) -> np.ndarray:
    """
    @brief Creates a file-backed memory-mapped region.

    @param name The file path of the memory-mapped region.
    @param size The number of elements of dtype to allocate.
    @param dtype The data type of the region.
    @param read_only Whether to open the region in read-only mode.
    @return An ndarray representing the memory-mapped region.
    """
    size_in_bytes = size * np.dtype(dtype).itemsize

    memory_v = bytes.create(name, size_in_bytes, read_only)

    return np.frombuffer(memory_v, dtype=dtype)

def open_or_create(name: str, size: int, dtype: npt.DTypeLike = float, read_only: bool = False) -> np.ndarray:
    """
    @brief Opens or creates a file-backed memory-mapped region.

    @param name The file path of the memory-mapped region.
    @param size The number of elements of dtype to allocate if creating.
    @param dtype The data type of the region.
    @param read_only Whether to open the region in read-only mode.
    @return An ndarray representing the memory-mapped region.
    """
    size_in_bytes = size * np.dtype(dtype).itemsize

    memory_v = bytes.open_or_create(name, size_in_bytes, read_only)

    return np.frombuffer(memory_v, dtype=dtype)
