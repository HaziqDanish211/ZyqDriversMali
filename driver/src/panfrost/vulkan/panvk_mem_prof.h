/*
 * Copyright 2026 Noysz
 * SPDX-License-Identifier: MIT
 */

#ifndef PANVK_MEM_PROF_H
#define PANVK_MEM_PROF_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "util/simple_mtx.h"

struct panvk_device;

/* PANVK_MEM_PROF=1 enables the tracker; on Android it writes to ZyqDriversLog.
 * A path value selects a custom file. Samples are taken on active submits. */
struct panvk_mem_prof {
   bool enabled;
   FILE *out;
   simple_mtx_t lock;
   uint64_t start_ns, last_ns;
   uint64_t base_allocs, base_frees, base_alloc_bytes, base_freed_bytes;
   uint64_t base_failed_allocs;
};

void panvk_mem_prof_init(struct panvk_device *dev);
void panvk_mem_prof_finish(struct panvk_device *dev);
void panvk_mem_prof_tick(struct panvk_device *dev);

#endif /* PANVK_MEM_PROF_H */
