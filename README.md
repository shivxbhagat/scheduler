---
title: Operating Systems
subtitle: Custom User-Level Threading Library & Scheduler
date: Winter 2025
---

# Overview

Runs on Aviary, a virtual machine running Ubuntu/Unix at the University of Manitoba. The code is written in C.

This directory contains the following:

- This `README.md` file (you're reading it!).
- A `Makefile` that can build the concurrency code.
- Several interfaces that describe how concurrency could be used
  (`nqp_thread.h`, `nqp_thread_locks.h`, and `nqp_thread_sched.h`).
    - `nqp_thread.h`: the interface for the thread library.
    - `nqp_thread.c`: the implementation of the thread library.
    - `nqp_thread_locks.h`: the interface for the lock library.
    - `nqp_thread_locks.c`: the implementation of the lock library.
    - `nqp_thread_sched.h`: the interface for the scheduler library.
    - `nqp_thread_sched.c`: the implementation of the scheduler library.
        - The implementation of the schedular is based on Two threads, First In First Out (FIFO), Round Robin (RR), and Multi-Level Feedback Queue (MLFQ) scheduling policies.
- `lock_test.c`: code that test the locks in `nqp_thread_locks.h`.
- `def.h`: a header file that contains the definitions global variables, constants, and structs that is used in both the `nqp_thread` and `nqp_thread_sched` classes.
    - `def.c`: a source file that contains the implementation of the global variables, constants, and structs that is used in both the `nqp_thread` and `nqp_thread_sched` classes.

# Building and running

You can compile all programs on the command line:

- make sure to have all .h files in the same directory as the .c files

```bash
make
```

- this will just make the object files for `def.c`, `nqp_thread.c`, `nqp_thread_locks.c`, and `nqp_thread_sched.c` files, and the executable for `lock_test.c` file.

## Running the tests

You can run the tests by running the following command:

```bash
./lock_test
```

This will run the tests in `lock_test.c` and print the results to the console.

- The output will contain 2 tests, one with a lock and one without a lock.

### NOTE:

The current implementation's output for MLFQ policy is bit not similar to the one provided in the README file on gitlab, but when I reduce the `settings.mlfq_settings.queue_time_allotment = 125000;` to `settings.mlfq_settings.queue_time_allotment = 30000;` the output is similar to the one provided in the README file on gitlab. I am not sure if this is a bug or not, but I will leave it as it is for now. If you want to change it, you can do so in the `nqp_thread_sched.c` file, which is used for testing all the scheduling policies.

#### Sample output with `settings.mlfq_settings.queue_time_allotment = 125000;`

```bash
iiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnn
iiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn
All done!
```

#### Sample output with `settings.mlfq_settings.queue_time_allotment = 30000;`

```bash
iiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnn
iiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssnnnnnnnnnnnnnniiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiisssssssssssssiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiiinnnnnnnnnnnnnnsssssssssssssiiiiiiiiiiiiinnnnnnnnnnnnnnsssssssssssssiiiiiiiiiiiiinnnnnnnnnnnnnnsssssssssssssssssssssssssssssssssssssssssssssssssssssssssssnnnnnnnnnnnnnnsssssssssssssnnnnnnnnnnnnnnsssssssssssssnnnnnnnnnnnnnnsssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssnnnnnnnnnnnnnnsssssssssssssnnnnnnnnnnnnnnsssssssssssssnnnnnnnnnnnnnnssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssssnnnnnnnnnnnnnnssssssnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnn
All done!
```
