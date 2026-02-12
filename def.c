// nqp_thread_defs.c
#include "def.h"

nqp_thread_t *current_thread = NULL;
nqp_thread_t *thread_list = NULL;
int num_threads = 0;
