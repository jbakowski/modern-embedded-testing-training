# Lab 1: A second target

You will make zonectl run as an ordinary Linux process by writing one file,
`port/linux/osal_linux.c`, on POSIX threads. Not one line of `app/` changes:
that is the point of the seam.

**Goal:** the same application code builds for a second target, and the OS
layer is proven by tests before anything runs on top of it.

**Work in:** `starter/`. **Compare with:** `solution/` when you're done.
New to zonectl? Read the [device description](../README.md#the-device-zonectl) first.

## The seam

Application code calls only `include/osal.h`. Each target links its own
implementation; the FreeRTOS one in `port/freertos/` is there to compare against.

| osal.h | On the board (FreeRTOS) | On Linux (your job) |
| --- | --- | --- |
| `osal_task_create` | `xTaskCreate` | `pthread_create`, then detach |
| `osal_queue_create`, `_send`, `_recv` | `xQueueCreate`, `xQueueSend`, `xQueueReceive` | a ring buffer, one mutex, two condition variables |
| `osal_queue_count` | `uxQueueMessagesWaiting` | the count, read under the mutex |
| `osal_mutex_create`, `_lock`, `_unlock` | `xSemaphoreCreateMutex`, `Take`, `Give` | `pthread_mutex_*` |
| `osal_delay_ms` | `vTaskDelay` | `nanosleep` |
| `osal_time_ms` | `xTaskGetTickCount` | `clock_gettime(CLOCK_MONOTONIC)` |

## Steps

1. Read `include/osal.h` and `port/freertos/osal_freertos.c`. Every function is
   a thin wrapper; yours will be too, except the queue.
2. Run `make test`. It stops at the first unimplemented function and names it.
   The checks start with the queue, so the first one named is
   `osal_queue_create`. The queue needs a mutex and timed waits, so a good
   order is still: time, mutexes, tasks, queues.
3. **Tasks.** `pthread_create` wants a `void *(*)(void *)`, but an osal task
   function returns `void`: wrap it in a small trampoline. Detach the thread,
   since nothing ever joins a task. Thread names are limited to 15 characters.
4. **Queues.** Use a ring buffer of `depth × item_size` bytes, a mutex, and two
   condition variables: `not_empty` and `not_full`. Handle `OSAL_NO_WAIT`
   (return at once) and `OSAL_WAIT_FOREVER` (block until it can proceed).
5. **Timed waits.** `pthread_cond_timedwait` takes an absolute deadline. Create
   the condition variables with `pthread_condattr_setclock(CLOCK_MONOTONIC)` and
   compute the deadline on that clock. Always wait in a loop: wake-ups can be
   spurious.
6. Run the firmware and talk to it by hand:

```bash
make && ./build/zonectl                # terminal 1
nc localhost 5000                      # terminal 2: type PING, ARM 1, TRIGGER 1, STATUS 1, QUEUE
python3 tools/station.py               # terminal 3: watch QUEUE drop back to 0
```

## Done when

- [ ] `make test` prints `8 passed, 0 failed`.
- [ ] `make clean && make SANITIZE=thread test` also passes, with no ThreadSanitizer warnings.
  On recent kernels (Ubuntu 24.04, current WSL2) a TSan binary started normally can die with
  `FATAL: ThreadSanitizer: unexpected memory mapping`: the kernel randomises addresses more than
  this TSan expects. That is not a bug in your code. `make test` already runs the checks with
  address randomisation off (`setarch -R`); to run `zonectl` itself under TSan, do the same
  (`setarch $(uname -m) -R ./build/zonectl`) or lower it until reboot with
  `sudo sysctl vm.mmap_rnd_bits=28`.
- [ ] By hand: an alarm with no station running shows `QUEUE 1`; once you start the station it returns to `QUEUE 0`.

## Think about

- `stack_bytes` and `priority` are ignored on Linux. What class of bug can this
  build therefore never find?
- Your timed waits use `CLOCK_MONOTONIC`. What would go wrong with the default
  clock if NTP stepped the system time during a test run?
- Stretch: run the tests pinned to one core with `taskset -c 0 ./build/test_osal`.
  Does anything change, and should it?
