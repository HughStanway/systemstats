#include <mach/host_info.h>
#include <mach/mach.h>
#include <mach/mach_host.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CPUSTATES 4
enum { CP_USER = 0, CP_NICE, CP_SYS, CP_IDLE };

typedef struct {
  double user_pct;
  double system_pct;
  double idle_pct;
} cpu_stats_t;

/// @brief 
/// @param ticks 
/// @return 
static int read_cpu_ticks(uint64_t ticks[CPUSTATES]) {
  host_cpu_load_info_data_t cpu_load;
  mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
  kern_return_t kr = host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO,
                                     (host_info_t)&cpu_load, &count);
  if (kr != KERN_SUCCESS) {
    return -1;
  }
  ticks[CP_USER] = cpu_load.cpu_ticks[CPU_STATE_USER];
  ticks[CP_NICE] = cpu_load.cpu_ticks[CPU_STATE_NICE];
  ticks[CP_SYS] = cpu_load.cpu_ticks[CPU_STATE_SYSTEM];
  ticks[CP_IDLE] = cpu_load.cpu_ticks[CPU_STATE_IDLE];
  return 0;
}

/// @brief Samples CPU load over an interval and fills percentages
/// @param interval Seconds to wait between samples
/// @param stats Output struct with percentages
/// @return 0 on success, -1 on error
int get_cpu_stat(int interval, cpu_stats_t *stats) {
  uint64_t prev[CPUSTATES], curr[CPUSTATES];
  if (interval <= 0) {
    interval = 1;
  }
  if (read_cpu_ticks(prev) < 0) {
    return -1;
  }
  sleep(interval);
  if (read_cpu_ticks(curr) < 0) {
    return -1;
  }

  uint64_t deltas[CPUSTATES];
  uint64_t total = 0;
  for (int i = 0; i < CPUSTATES; i++) {
    deltas[i] = curr[i] - prev[i];
    total += deltas[i];
  }
  if (total == 0) {
    return -1;
  }
  stats->user_pct = (deltas[CP_USER] + deltas[CP_NICE]) * 100.0 / total;
  stats->system_pct = deltas[CP_SYS] * 100.0 / total;
  stats->idle_pct = deltas[CP_IDLE] * 100.0 / total;
  return 0;
}

int main(int argc, char **argv) {
  int interval = 1;
  if (argc >= 2) {
    interval = atoi(argv[1]);
  }
  cpu_stats_t stats;
  while (1) {
    if (get_cpu_stat(interval, &stats) == 0) {
      printf("CPU: user %.2f%%, system %.2f%%, idle %.2f%%\n", stats.user_pct,
             stats.system_pct, stats.idle_pct);
    } else {
      fprintf(stderr, "Failed to get CPU stats\n");
    }
  }
}