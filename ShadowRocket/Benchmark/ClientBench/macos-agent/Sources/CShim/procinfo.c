#include "procinfo.h"
#include <libproc.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <net/if_dl.h>

int cb_task_info(int pid, cb_taskinfo_t *out) {
    struct proc_taskinfo ti;
    int n = proc_pidinfo(pid, PROC_PIDTASKINFO, 0, &ti, sizeof(ti));
    if (n != (int)sizeof(ti)) return -1;
    out->resident_size = ti.pti_resident_size;
    out->virtual_size = ti.pti_virtual_size;
    out->total_user_ns = ti.pti_total_user;
    out->total_system_ns = ti.pti_total_system;
    /* pti_threads_user/system are per-thread CPU times, NOT counts.
       Real count: number of live thread identifiers. */
    {
        uint64_t tids[256];
        int tn = proc_pidinfo(pid, PROC_PIDLISTTHREADS, 0, tids, sizeof(tids));
        out->threads_current = tn > 0 ? (int32_t)(tn / (int)sizeof(uint64_t)) : -1;
    }
    out->num_running = ti.pti_numrunning;
    out->pageins = ti.pti_pageins;
    out->faults = ti.pti_faults;
    out->syscalls_mach = ti.pti_syscalls_mach;
    out->syscalls_unix = ti.pti_syscalls_unix;
    return 0;
}

int cb_rusage_peak(int pid, uint64_t *phys_peak, uint64_t *phys_footprint) {
    struct rusage_info_v4 ri;
    int n = proc_pid_rusage(pid, RUSAGE_INFO_V4, (rusage_info_t *)&ri);
    if (n != (int)sizeof(ri)) return -1;
    if (phys_peak) *phys_peak = ri.ri_lifetime_max_phys_footprint;
    if (phys_footprint) *phys_footprint = ri.ri_phys_footprint;
    return 0;
}

int cb_pid_alive(int pid) {
    struct proc_bsdinfo bi;
    int n = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &bi, sizeof(bi));
    return (n == (int)sizeof(bi)) ? 1 : 0;
}

int cb_pid_comm(int pid, char *buf, int buflen) {
    struct proc_bsdinfo bi;
    int n = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &bi, sizeof(bi));
    if (n != (int)sizeof(bi)) return -1;
    strncpy(buf, bi.pbi_name, (size_t)buflen - 1);
    buf[buflen - 1] = 0;
    return 0;
}

int cb_pid_ppid(int pid) {
    struct proc_bsdinfo bi;
    int n = proc_pidinfo(pid, PROC_PIDTBSDINFO, 0, &bi, sizeof(bi));
    if (n != (int)sizeof(bi)) return -1;
    return (int)bi.pbi_ppid;
}

int cb_list_all_pids(int *pids, int max) {
    return proc_listpids(PROC_ALL_PIDS, 0, pids, (int)(max * sizeof(int))) / (int)sizeof(int);
}

int cb_pid_path(int pid, char *buf, int buflen) {
    int n = proc_pidpath(pid, buf, (uint32_t)buflen);
    return n > 0 ? 0 : -1;
}

int cb_if_bytes(const char *ifname, uint64_t *ibytes, uint64_t *obytes) {
    struct ifaddrs *ifa = NULL;
    if (getifaddrs(&ifa) != 0) return -1;
    int found = -1;
    for (struct ifaddrs *cur = ifa; cur; cur = cur->ifa_next) {
        if (cur->ifa_addr && cur->ifa_addr->sa_family == AF_LINK &&
            strcmp(cur->ifa_name, ifname) == 0 && cur->ifa_data) {
            const struct if_data *d = (const struct if_data *)cur->ifa_data;
            *ibytes = d->ifi_ibytes;
            *obytes = d->ifi_obytes;
            found = 0;
            break;
        }
    }
    freeifaddrs(ifa);
    return found;
}
