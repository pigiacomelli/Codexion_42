*This project has been created as part of the 42 curriculum by pgiacome.*

# Codexion

## Description

Codexion is a multithreaded C simulation inspired by the dining philosophers
problem. Each coder runs in an independent thread and needs two shared USB
dongles to compile. After compiling, the coder debugs and refactors before
starting a new cycle.

The goal of the project is to coordinate access to the limited dongles with
POSIX threads, mutexes and condition variables, without deadlocks, data races
or starvation, and to detect burnouts precisely.

The simulation ends when every coder reaches the required number of compiles,
when a coder burns out, or when an internal error occurs.

Two scheduling policies decide who gets a dongle when several coders want it:

- `fifo`: the request that arrived first has priority.
- `edf`: the request with the earliest burnout deadline
  (`last_compile_start + time_to_burnout`) has priority. Arrival order is used
  to break ties, so the policy is fully deterministic.

## Instructions

### Compilation

```sh
make
```

The program is compiled with `cc -Wall -Wextra -Werror -pthread`.

Other Makefile rules:

```sh
make clean              # remove object files
make fclean             # remove object files and binaries
make re                 # rebuild everything
make test_heap_compare  # build and run the priority heap unit tests
make test_dongle_order  # check FIFO, EDF and cooldown in a controlled queue
```

### Execution

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

- All arguments are mandatory.
- All times are expressed in milliseconds.
- Numbers must be non-negative integers and `number_of_coders` must be at
  least 1.
- `scheduler` must be exactly `fifo` or `edf`.
- Invalid input makes the program exit with status `1`.
- A target of zero compiles is satisfied immediately, including with one coder.

Example:

```sh
./codexion 5 800 200 100 100 5 10 edf
```

### Output

Each line contains a timestamp in milliseconds since the start of the
simulation, a coder ID (from 1 to `number_of_coders`) and a state:

```text
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
200 1 is debugging
300 1 is refactoring
1204 3 burned out
```

Only the first burnout is printed, and no state is printed after the
simulation stops.

## Blocking cases handled

- **Deadlock (Coffman conditions).** A coder never holds one dongle while
  waiting for the other: its single request is registered in the waiting heaps
  of both dongles and both dongles are taken atomically, only when the request
  is at the top of both heaps. This breaks the *hold and wait* condition.
  Because the priority order (deadline, then a global arrival sequence) is a
  total order shared by every dongle, the most urgent pending request is always
  at the top of both of its heaps, so a *circular wait* can never form. The two
  dongle mutexes are also always locked by increasing dongle ID.
- **Starvation.** Each dongle keeps a binary min-heap of waiting requests.
  A request can acquire its two dongles once both are available and it leads
  both queues. The first requests enter the queues in groups of non-adjacent
  coders to favor concurrent compilation at startup. FIFO order and EDF tie-breaking
  use the sequence assigned when a request enters its queues.
- **Dongle cooldown.** When a dongle is released, its `available_at` time is
  set to `now + dongle_cooldown`. A request can only be granted once the
  current time has reached `available_at` for both dongles.
- **Precise burnout detection.** A dedicated monitor thread checks every coder
  about once per millisecond and compares `now - last_compile_start` with
  `time_to_burnout`. It prints the burnout and stops the simulation atomically,
  well within the 10 ms limit.
- **Log serialization.** Every message is printed while holding a log mutex,
  so two lines can never interleave. The stop state is checked under the same
  lock, so no message can appear after a burnout.
- **Single coder.** With one coder there is only one dongle. The coder takes it
  once, can never compile, and simply waits until the monitor detects the
  burnout, instead of trying to take the same dongle twice.
- **Clean shutdown.** All sleeps and dongle waits are interruptible: when the
  simulation stops, waiting requests are removed from the heaps, every thread
  exits, is joined, and all memory, mutexes and condition variables are freed.

## Thread synchronization mechanisms

| Primitive | Protects | Used by |
|---|---|---|
| `dongle.mutex` (`pthread_mutex_t`) | `owner_id`, `available_at`, waiting heap | coders |
| `dongle.condition` (`pthread_cond_t`) | wake-up of coders waiting for a dongle | coders |
| `coder.mutex` (`pthread_mutex_t`) | `last_compile_start`, `compile_count` | coder, monitor |
| `state_mutex` (`pthread_mutex_t`) | stop reason, request sequence and first request order | all threads |
| `stop_condition` (`pthread_cond_t`) | first request ordering, interruptible sleeps and stop event | all threads |
| `log_mutex` (`pthread_mutex_t`) | standard output | all threads |

How they coordinate:

- **Coders and dongles.** To compile, a coder locks its two dongle mutexes (by
  increasing ID), pushes its request into both heaps and then waits on the
  dongle condition variable with `pthread_cond_timedwait` (1 ms timeout, so
  cooldown expirations and changes on the other dongle are noticed quickly).
  Releasing a dongle updates its state under its mutex and broadcasts its
  condition variable. Since `owner_id` is only read or written with the mutex
  held, two coders can never own the same dongle.
- **Coders and monitor.** The coder updates `last_compile_start` and
  `compile_count` under its own mutex, and the monitor reads them under the
  same mutex. This prevents a data race where the monitor could read a
  half-updated deadline and report a false burnout.
- **Stop event.** `stop_reason` is a custom event: it is written once under
  `state_mutex` and announced with `pthread_cond_broadcast(&stop_condition)`.
  Coders sleep with `pthread_cond_timedwait` on this condition instead of
  `usleep`, so they wake up immediately when the simulation stops.
- **Logging.** `log_state` takes `log_mutex` and then `state_mutex`, and
  prints only if the simulation is still running. `log_burnout` sets the stop
  reason and prints in the same critical section, so the burnout message is
  always the last line.
- **Lock ordering.** Locks are always taken in the same order
  (coder → log → state and dongle → state, dongles by increasing ID), which
  rules out deadlocks between the mutexes themselves.

## Project structure

```text
include/          Public and internal headers
src/coder/        Coder lifecycle, work cycle and single coder case
src/dongle/       Dongle initialization, atomic pair acquisition, cooldown
src/heap/         FIFO/EDF binary priority heap
src/monitor/      Completion and burnout monitoring
src/parsing/      Command-line validation
src/simulation/   Global initialization and stop state
src/time/         Time measurement and interruptible waits
src/log/          Serialized state output
tests/            Heap tests and a regression test for dongle grant order
```

## Resources

- POSIX Threads manual pages: `pthread_create`, `pthread_mutex_*`,
  `pthread_cond_*`.
- `gettimeofday(2)` and `clock_gettime(2)` manual pages for timestamps and
  timed waits.
- E. G. Coffman, M. Elphick, A. Shoshani, *System Deadlocks* (1971): the four
  necessary conditions for deadlock.
- E. W. Dijkstra, the dining philosophers problem.
- Binary heap / priority queue, FIFO and Earliest Deadline First scheduling
  (Liu & Layland, 1973).
- Valgrind Memcheck, Helgrind and DRD documentation for memory and concurrency
  validation.

### AI usage

AI assistance was used to:

- explain synchronization concepts (condition variables, Coffman conditions,
  EDF scheduling);
- review the code against the subject and suggest test cases;
- help redesign the dongle acquisition so both dongles are requested at once,
  fixing a starvation case under `edf`;
- help reorganize functions to comply with the Norm;
- help write this README.

All generated suggestions were reviewed, tested and understood before being
kept in the project.
