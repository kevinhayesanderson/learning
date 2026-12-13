- Thread vs. Process:
  - Process: Isolation unit. Own virtual address space (heap, globals, code), own FD table, own PID.
  - Thread: Execution unit inside a process. Shares address space and FD table with sibling threads, but has its own stack, registers, and program counter (RIP).
  - Linux reality: Both are `task_struct` created via `clone()`; threads just share memory (`CLONE_VM`) and FDs (`CLONE_FILES`).

- Why Multithreading?
  - Parallelism (CPU-bound): Utilize multiple CPU cores simultaneously (requires multiple OS threads).
  - Concurrency (I/O-bound / structure): Manage multiple overlapping tasks.
  - 1:1 (OS threads) vs. M:N (Lightweight threads / Goroutines / Async tasks):
    - OS interleaving: Preemptive, kernel-scheduled, higher context-switch cost, larger stacks.
    - Runtime interleaving: Multiplexes M user-space tasks onto N OS threads. Cheap user-space switches, tiny stacks.
    - Interleaving on 1 core = Concurrency. Running on N cores simultaneously = Parallelism.

- How Blocking I/O Is Handled Without Stalling the Main Thread:
  - Problem: Calling blocking `read()` on 1 socket puts the entire OS thread to sleep, starving all other sockets.
  - Solution: Mark FDs non-blocking (`O_NONBLOCK`) and use an I/O multiplexing syscall (`select`, `poll`, `epoll`).
  - Clarification: The event loop DOES block—on `select()`/`epoll_wait()` (0% CPU)—waiting for ANY of the N FDs to become ready. It never blocks on an individual `read()`/`write()`.

- `select` System Call:
  - Inputs: `nfds` (highest FD + 1), `readfds`, `writefds`, `exceptfds` (bitsets of FDs to watch), and `timeout`.
  - Behavior: Blocks until >= 1 FD is ready, timeout expires, or a signal interrupts. Mutates the `fd_set`s in place to leave only ready FDs.
  - Event loop flow: Register FDs -> block in `select()` -> wake up -> iterate ready FDs -> perform non-blocking `read()`/`write()` -> repeat.
  - Limitations: Hard cap of `FD_SETSIZE` (1024) in glibc; O(N) scan on every call; must rebuild `fd_set`s every loop. Production Linux code uses `epoll` (O(1) active events, no 1024 cap) or `io_uring`.

- I/O Multiplexing:
  - Definition: Monitoring multiple I/O channels (sockets, pipes, timers) simultaneously from a single thread so the thread only wakes and does work when data is actually ready.
  - Readiness-based (`select`, `poll`, `epoll`, `kqueue`): Kernel notifies when an FD is ready for `read`/`write`.
  - Completion-based (`io_uring`, Windows `IOCP`): Kernel performs the I/O asynchronously and notifies when finished.
  - Modern high-performance architecture = N OS threads (parallelism) + M lightweight tasks (concurrency) + `epoll`/`io_uring` (I/O multiplexing).