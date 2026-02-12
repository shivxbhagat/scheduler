# Compiler and flags
CC = clang
CFLAGS = -Wall -Werror -Wextra -Wpedantic -D_FORTIFY_SOURCE=3 -g

# Source files (shared across all targets)
SRC_COMMON = nqp_thread.c nqp_thread_sched.c def.c nqp_thread_locks.c

# Targets
TARGETS = nqp_printer nqp_refiner nqp_sched_tasks nqp_list_insertion lock_test
# TARGETS = lock_test

# Default target
all: $(TARGETS)

# Compile each target with common source files
nqp_printer: nqp_printer.c $(SRC_COMMON)
	$(CC) $(CFLAGS) $^ -o $@

nqp_refiner: nqp_refiner.c $(SRC_COMMON)
	$(CC) $(CFLAGS) $^ -o $@

nqp_sched_tasks: nqp_sched_tasks.c $(SRC_COMMON)
	$(CC) $(CFLAGS) $^ -o $@

nqp_list_insertion: nqp_list_insertion.c $(SRC_COMMON)
	$(CC) $(CFLAGS) $^ -o $@

lock_test: lock_test.c $(SRC_COMMON)
	$(CC) $(CFLAGS) $^ -o $@

# Clean
clean:
	rm -f $(TARGETS) *.o *.dSYM
