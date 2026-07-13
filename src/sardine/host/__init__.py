"""
Host memory region wrappers.

Submodules:
  shm   -- POSIX named shared memory (open/create by name, supports read-only)
  file  -- file-backed memory-mapped regions (open/create by path, supports read-only)
  local -- anonymous process-local regions identified by UUID tag (always writable)

Each submodule exposes open(), create(), and open_or_create(), all returning np.ndarray.
"""
