#ifndef SYSTEM_DATA_H
#define SYSTEM_DATA_H

#include <stdint.h>
struct CpuStats {
	unsigned long user;
	unsigned long nice;
	unsigned long system;
	unsigned long idle;
	unsigned long iowait;
	unsigned long irq;
	unsigned long softirq;
};

// memory and uptime
struct SysStats {
	long uptime;
	unsigned long total_mem;
	unsigned long free_mem;
};

struct NetStats {
	struct NetInterface *interfaces;
	int size;
};

struct NetInterface {
	char *name;
	char *ip;
	char *net_mask;
	uint32_t tx;
	uint32_t rx;
};

float get_cpu_usage();
struct SysStats *get_sys_stats();
struct NetStats *get_net_stats();
void free_sys_stats(struct SysStats *stats);
void free_net_stats(struct NetStats *stats);

#endif
