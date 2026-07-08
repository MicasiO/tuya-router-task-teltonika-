#ifndef SYSTEM_DATA_H
#define SYSTEM_DATA_H

#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <stdint.h>

enum { RAM_TOTAL, RAM_FREE, __RAM_MAX };
enum { INFO_UPTIME, INFO_MEMORY, __INFO_MAX };

struct SystemInfo {
	uint32_t uptime;
	uint64_t total_ram;
	uint64_t free_ram;
};

struct SystemInfo *get_system_info();

#endif
