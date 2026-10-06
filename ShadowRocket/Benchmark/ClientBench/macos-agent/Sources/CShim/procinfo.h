#ifndef CB_PROCINFO_H
#define CB_PROCINFO_H

#include <stdint.h>

extern char **environ;   /* crt_externs — Swift can't see NSGetEnviron macro */

typedef struct {
    uint64_t resident_size;
    uint64_t virtual_size;
    uint64_t total_user_ns;
    uint64_t total_system_ns;
    int32_t  threads_current;
    int32_t  num_running;
    int32_t  pageins;
    int32_t  faults;
    int32_t  syscalls_mach;
    int32_t  syscalls_unix;
} cb_taskinfo_t;

int cb_task_info(int pid, cb_taskinfo_t *out);
int cb_rusage_peak(int pid, uint64_t *phys_peak, uint64_t *phys_footprint);
int cb_pid_alive(int pid);
int cb_pid_comm(int pid, char *buf, int buflen);
int cb_pid_ppid(int pid);
int cb_pid_path(int pid, char *buf, int buflen);
int cb_list_all_pids(int *pids, int max);
int cb_if_bytes(const char *ifname, uint64_t *ibytes, uint64_t *obytes);

#endif
