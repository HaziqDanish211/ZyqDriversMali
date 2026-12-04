/*
 * Copyright 2026 Noysz
 * SPDX-License-Identifier: MIT
 */

#include "panvk_mem_prof.h"

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "git_sha1.h"
#include "util/detect_os.h"
#include "util/log.h"
#include "util/os_time.h"
#include "util/u_atomic.h"

#include "panfrost/lib/pan_env.h"
#include "panvk_device.h"
#include "panvk_physical_device.h"
#include "panvk_priv_bo.h"

#if DETECT_OS_ANDROID
#include "util/u_android_app_dir.h"
#endif

#ifdef HAVE_PAN_KMOD_KBASE
#include "kmod/kbase_kmod.h"
#endif

#define MB(x) ((double)(x) / (1024.0 * 1024.0))
#define PANVK_MEM_PROF_INTERVAL_NS 2000000000ull

#if DETECT_OS_ANDROID
static FILE *
panvk_mem_prof_open_android_file(const char *app)
{
   char dir[1024], path[1536], timestamp[32];
   if (!u_android_app_diagnostics_dir("memory", dir, sizeof(dir))) {
      mesa_logw("PanVK memory tracker cannot create its output directory: %s",
                strerror(errno));
      return NULL;
   }

   time_t now = time(NULL);
   struct tm local_time;
   if (!localtime_r(&now, &local_time) ||
       !strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S",
                 &local_time)) {
      mesa_logw("PanVK memory tracker cannot format a session timestamp");
      return NULL;
   }

   int n = snprintf(path, sizeof(path),
                    "%s/panvk_memtrack_%s_%s_%d.txt", dir, app, timestamp,
                    (int)getpid());
   if (n < 0 || (size_t)n >= sizeof(path)) {
      mesa_logw("PanVK memory tracker output path is too long");
      return NULL;
   }

   FILE *out = fopen(path, "a");
   if (!out)
      mesa_logw("PanVK memory tracker cannot open %s: %s", path,
                strerror(errno));
   else
      mesa_logi("ZyqDiagnostics memory report: %s", path);
   return out;
}
#endif

void
panvk_mem_prof_init(struct panvk_device *dev)
{
   struct panvk_mem_prof *p = &dev->mem_prof;
   const char *v = pan_env_flag("PANVK_MEM_PROF");

#if DETECT_OS_ANDROID
   if (!getenv("PANVK_MEM_PROF"))
      v = "1";
#endif

   memset(p, 0, sizeof(*p));
   if (!v)
      return;

   p->enabled = true;
   p->out = stderr;
   simple_mtx_init(&p->lock, mtx_plain);

   char app[256] = "N/A";
#if DETECT_OS_ANDROID
   if (!u_android_app_package_name(app, sizeof(app))) {
      mesa_logw("PanVK memory tracker cannot determine the app package name");
      snprintf(app, sizeof(app), "N/A");
   }
#endif
   if (strchr(v, '/')) {
      FILE *out = fopen(v, "a");
      if (out) {
         p->out = out;
         mesa_logi("ZyqDiagnostics memory report: %s", v);
      } else {
         mesa_logw("PanVK memory tracker cannot open %s: %s", v,
                   strerror(errno));
      }
   } else {
#if DETECT_OS_ANDROID
      FILE *out = panvk_mem_prof_open_android_file(app);
      if (out)
         p->out = out;
#endif
   }

   setvbuf(p->out, NULL, _IOLBF, 0);
   p->start_ns = os_time_get_nano();
   p->last_ns = 0;

#ifdef HAVE_PAN_KMOD_KBASE
   struct kbase_kmod_mem_stats stats;
   kbase_kmod_mem_stats(&stats);
   p->base_allocs = stats.allocs;
   p->base_frees = stats.frees;
   p->base_alloc_bytes = stats.alloc_bytes;
   p->base_freed_bytes = stats.freed_bytes;
   p->base_failed_allocs = stats.failed_allocs;
#endif

   struct panvk_physical_device *pdev =
      to_panvk_physical_device(dev->vk.physical);
   time_t wall_time = time(NULL);
   struct tm local_time;
   char session_started[64] = "N/A";
   if (localtime_r(&wall_time, &local_time))
      strftime(session_started, sizeof(session_started), "%Y-%m-%d %H:%M:%S %z",
               &local_time);
   fprintf(p->out, "ZyqDriversMali - GPU Memory Tracker\n");
   fprintf(p->out, "GPU: %s\n", pdev->name);
   fprintf(p->out, "Driver: PanVK Mesa %s%s\n", PACKAGE_VERSION,
           MESA_GIT_SHA1);
   fprintf(p->out, "Application: %s\n", app);
   fprintf(p->out, "Session started: %s\n", session_started);
   fprintf(p->out,
           "Metric scope: this process's kbase allocations; GPU VA and "
           "backing are reported separately.\n");
   fflush(p->out);
}

void
panvk_mem_prof_finish(struct panvk_device *dev)
{
   struct panvk_mem_prof *p = &dev->mem_prof;

   if (!p->enabled)
      return;

   p->last_ns = 0;
   panvk_mem_prof_tick(dev);

   simple_mtx_lock(&p->lock);
   fprintf(p->out, "Session status: COMPLETE\n");
   fflush(p->out);
   if (p->out != stderr)
      fclose(p->out);
   p->enabled = false;
   simple_mtx_unlock(&p->lock);
   simple_mtx_destroy(&p->lock);
}

void
panvk_mem_prof_tick(struct panvk_device *dev)
{
   struct panvk_mem_prof *p = &dev->mem_prof;

   if (!p->enabled)
      return;

   simple_mtx_lock(&p->lock);
   if (!p->enabled) {
      simple_mtx_unlock(&p->lock);
      return;
   }

   uint64_t now = os_time_get_nano();
   if (p->last_ns && now - p->last_ns < PANVK_MEM_PROF_INTERVAL_NS) {
      simple_mtx_unlock(&p->lock);
      return;
   }
   p->last_ns = now;

   struct panvk_physical_device *pdev =
      to_panvk_physical_device(dev->vk.physical);
   uint64_t vk_device_memory = p_atomic_read(&pdev->memory.heap_used);
   uint64_t allocs = 0, frees = 0, alloc_bytes = 0, freed_bytes = 0;
   uint64_t live_bos = 0, live_bytes = 0, commit_bytes = 0;
   uint64_t peak_live_bytes = 0, failed_allocs = 0, last_failed_bytes = 0;
   uint64_t unknown_commit_bos = 0;
   int32_t last_alloc_errno = 0;
   uint64_t growable_commit_bytes = 0, lazy_bos = 0, lazy_va_bytes = 0;
   uint64_t lazy_commit_bytes = 0;
#ifdef HAVE_PAN_KMOD_KBASE
   struct kbase_kmod_mem_stats stats;
   kbase_kmod_mem_stats(&stats);
   allocs = stats.allocs;
   frees = stats.frees;
   alloc_bytes = stats.alloc_bytes;
   freed_bytes = stats.freed_bytes;
   live_bos = stats.live_bos;
   live_bytes = stats.live_bytes;
   commit_bytes = stats.commit_bytes;
   peak_live_bytes = stats.peak_live_bytes;
   failed_allocs = stats.failed_allocs;
   last_failed_bytes = stats.last_failed_bytes;
   unknown_commit_bos = stats.unknown_commit_bos;
   last_alloc_errno = stats.last_alloc_errno;
   growable_commit_bytes = stats.growable_commit_bytes;
   lazy_bos = stats.lazy_bos;
   lazy_va_bytes = stats.lazy_va_bytes;
   lazy_commit_bytes = stats.lazy_commit_bytes;
#endif

   uint64_t elapsed = (now - p->start_ns) / 1000000000ull;
   fprintf(p->out, "\n[%02" PRIu64 ":%02" PRIu64 ":%02" PRIu64 "]\n",
           elapsed / 3600, (elapsed / 60) % 60, elapsed % 60);
#ifdef HAVE_PAN_KMOD_KBASE
   fprintf(p->out, "GPU Memory Allocated (current GPU VA): %.2f MB\n",
           MB(live_bytes));
   fprintf(p->out, "Known GPU Memory Initially Backed: %.2f MB\n",
           MB(commit_bytes));
   fprintf(p->out, "Imported BO Backing Not Measured: %" PRIu64 " BOs\n",
           unknown_commit_bos);
   fprintf(p->out, "Growable GPU Memory Currently Backed: %.2f MB\n",
           MB(growable_commit_bytes));
   fprintf(p->out, "Cumulative GPU VA Allocated: %.2f MB\n",
           MB(alloc_bytes - p->base_alloc_bytes));
   fprintf(p->out, "Cumulative GPU VA Freed: %.2f MB\n",
           MB(freed_bytes - p->base_freed_bytes));
   fprintf(p->out, "Allocation Count: %" PRIu64 "\n",
           allocs - p->base_allocs);
   fprintf(p->out, "Free Count: %" PRIu64 "\n", frees - p->base_frees);
   fprintf(p->out, "Failed Allocation Count: %" PRIu64 "\n",
           failed_allocs - p->base_failed_allocs);
   fprintf(p->out, "Peak GPU Memory (process GPU VA): %.2f MB\n",
           MB(peak_live_bytes));
   fprintf(p->out, "Live GPU Buffer Objects: %" PRIu64 "\n", live_bos);
   fprintf(p->out, "VkDeviceMemory Current: %.2f MB\n",
           MB(vk_device_memory));
   fprintf(p->out, "Lazy GPU Memory: %" PRIu64 " BOs, %.2f MB VA, "
                   "%.2f MB backed\n",
           lazy_bos, MB(lazy_va_bytes), MB(lazy_commit_bytes));
   if (failed_allocs > p->base_failed_allocs)
      fprintf(p->out, "Last Allocation Failure: %" PRIu64 " bytes, errno %d\n",
              last_failed_bytes, last_alloc_errno);
   else
      fprintf(p->out, "Last Allocation Failure: N/A\n");
#if DETECT_OS_ANDROID
   mesa_logi("ZyqDiagnostics memory: live_gpu_va=%" PRIu64
             " bytes, known_backing=%" PRIu64
             " bytes, imported_backing_unknown=%" PRIu64
             ", alloc_bytes=%" PRIu64 ", freed_bytes=%" PRIu64
             ", allocs=%" PRIu64 ", frees=%" PRIu64
             ", failed_allocs=%" PRIu64 ", peak_gpu_va=%" PRIu64
             " bytes, vk_device_memory=%" PRIu64 " bytes",
             live_bytes, commit_bytes, unknown_commit_bos,
             alloc_bytes - p->base_alloc_bytes,
             freed_bytes - p->base_freed_bytes,
             allocs - p->base_allocs, frees - p->base_frees,
             failed_allocs - p->base_failed_allocs, peak_live_bytes,
             vk_device_memory);
#endif
#else
   fprintf(p->out, "GPU memory statistics: N/A (kbase backend unavailable)\n");
#endif

   if (fflush(p->out) != 0)
      mesa_logw("PanVK memory tracker failed to flush its report: %s",
                strerror(errno));
   simple_mtx_unlock(&p->lock);
}
