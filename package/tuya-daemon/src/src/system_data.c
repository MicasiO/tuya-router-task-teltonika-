#include "system_data.h"
#include "utils.h"
#include <errno.h>
#include <ifaddrs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/syslog.h>
#include <unistd.h>
#include <linux/if_link.h>

static int read_cpu_stats(struct CpuStats *stats);

struct NetStats *get_net_stats()
{
	struct NetStats *stats = calloc(1, sizeof(struct NetStats));
	if (stats == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc call failed on NetStats: %s",
		       strerror(errno));
		return NULL;
	}
	struct ifaddrs *ifaddr;

	if (getifaddrs(&ifaddr) == -1) {
		syslog(LOG_ERR, "[ERROR] getifaddr call failed on NetStats: %s",
		       strerror(errno));
		free(stats);
		stats = NULL;
		return NULL;
	}

	int size = 0;
	for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
		if (ifa->ifa_addr == NULL)
			continue;

		if (strcmp(ifa->ifa_name, "lo") == 0)
			continue;

		if (ifa->ifa_addr->sa_family == AF_PACKET
		    && ifa->ifa_data != NULL) {
			size += 1;
		}
	}

	if (size == 0) {
		freeifaddrs(ifaddr);
		return stats;
	}

	stats->size = size;
	stats->interfaces = calloc(size, sizeof(struct NetInterface));
	if (stats->interfaces == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc call failed on NetStats: %s",
		       strerror(errno));
		free(stats);
		stats = NULL;
		return NULL;
	}

	int i = 0;
	for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {

		// skip loopback and NULL
		if (ifa->ifa_addr == NULL || strcmp(ifa->ifa_name, "lo") == 0)
			continue;

		if (ifa->ifa_addr->sa_family == AF_PACKET
		    && ifa->ifa_data != NULL) {
			struct rtnl_link_stats *link_stats =
				(struct rtnl_link_stats *)ifa->ifa_data;


			stats->interfaces[i].name = strdup(ifa->ifa_name);
			stats->interfaces[i].tx = link_stats->tx_bytes;
			stats->interfaces[i].rx = link_stats->rx_bytes;
			stats->interfaces[i].net_mask = NULL;
			stats->interfaces[i].ip = NULL;

			i += 1;
		}
	}

	for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {

		// skip loopback and NULL
		if (ifa->ifa_addr == NULL || strcmp(ifa->ifa_name, "lo") == 0)
			continue;

		if (ifa->ifa_addr->sa_family == AF_INET) {

			for (int i = 0; i < stats->size; i++) {

				if (strcmp(stats->interfaces[i].name,
					   ifa->ifa_name)
				    == 0) {
					stats->interfaces[i].net_mask =
						ip_to_str(ifa->ifa_netmask);
					stats->interfaces[i].ip =
						ip_to_str(ifa->ifa_addr);

					break;
				}
			}
		}
	}

	freeifaddrs(ifaddr);

	return stats;
}

struct SysStats *get_sys_stats()
{
	struct sysinfo raw_info = {0};
	struct SysStats *stats = calloc(1, sizeof(struct SysStats));
	if (stats == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc call failed on SysStats: %s",
		       strerror(errno));
		return NULL;
	}

	if (sysinfo(&raw_info) != 0) {
		syslog(LOG_ERR, "[ERROR] sysinfo call failed on SysStats: %s",
		       strerror(errno));
		return NULL;
	}

	stats->free_mem = raw_info.freeram * raw_info.mem_unit;
	stats->total_mem = raw_info.totalram * raw_info.mem_unit;
	stats->uptime = raw_info.uptime;

	return stats;
}

float get_cpu_usage()
{
	struct CpuStats t1, t2;
	if (read_cpu_stats(&t1) != 0)
		return -1.0f;

	sleep(1);

	if (read_cpu_stats(&t2) != 0)
		return -1.0f;

	unsigned long delta_user = t2.user - t1.user;
	unsigned long delta_nice = t2.nice - t1.nice;
	unsigned long delta_system = t2.system - t1.system;
	unsigned long delta_idle = t2.idle - t1.idle;
	unsigned long delta_iowait = t2.iowait - t1.iowait;
	unsigned long delta_irq = t2.irq - t1.irq;
	unsigned long delta_softirq = t2.softirq - t1.softirq;

	unsigned long total_time = delta_user + delta_nice + delta_system
				   + delta_idle + delta_iowait + delta_irq
				   + delta_softirq;

	unsigned long active_time = total_time - (delta_idle + delta_iowait);

	if (total_time == 0)
		return 0.0f;

	return (float)active_time / total_time * 100.0f;
}

void free_net_stats(struct NetStats *stats)
{
	if (stats == NULL) {
		return;
	}

	for (int i = 0; i < stats->size; i++) {
		if (stats->interfaces[i].ip != NULL) {
			free(stats->interfaces[i].ip);
			stats->interfaces[i].ip = NULL;
		}
		if (stats->interfaces[i].name != NULL) {
			free(stats->interfaces[i].name);
			stats->interfaces[i].name = NULL;
		}
		if (stats->interfaces[i].net_mask != NULL) {
			free(stats->interfaces[i].net_mask);
			stats->interfaces[i].net_mask = NULL;
		}
	}

	free(stats->interfaces);
	stats->interfaces = NULL;
	free(stats);
	stats = NULL;
}


void free_sys_stats(struct SysStats *stats)
{
	if (stats == NULL) {
		return;
	}

	free(stats);
	stats = NULL;
}


static int read_cpu_stats(struct CpuStats *stats)
{
	FILE *fp = fopen("/proc/stat", "r");
	if (!fp) {
		syslog(LOG_ERR, "[ERROR] fopen call failed: %s",
		       strerror(errno));
		return -1;
	}

	char line[256];
	if (!fgets(line, sizeof(line), fp)) {
		syslog(LOG_ERR, "[ERROR] fgets call failed: %s",
		       strerror(errno));
		fclose(fp);
		return -1;
	}

	int fields_read =
		sscanf(line, "cpu %lu %lu %lu %lu %lu %lu %lu", &stats->user,
		       &stats->nice, &stats->system, &stats->idle,
		       &stats->iowait, &stats->irq, &stats->softirq);

	fclose(fp);

	if (fields_read != 7) {
		syslog(LOG_ERR,
		       "[ERROR] failed to parse /proc/stat: expected 7 fields, got %d ",
		       fields_read);
		return -1;
	}

	return 0;
}
