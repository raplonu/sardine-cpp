"""
Host memory region wrappers.

Submodules:
  shm   -- POSIX named shared memory (open/create by name, supports read-only)
  file  -- file-backed memory-mapped regions (open/create by path, supports read-only)
  local -- anonymous process-local regions identified by UUID tag (always writable)
  cache -- process-wide pooled shared memory, keyed by an auto-generated UUID

shm, file, and local each expose open(), create(), and open_or_create(), all
returning np.ndarray. cache exposes only create(type, *args, **kwargs), which
returns an instance of the requested managed type (e.g. sync.Semaphore).
"""
