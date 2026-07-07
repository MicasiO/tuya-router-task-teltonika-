#ifndef MESSENGER_H
#define MESSENGER_H

#include "tuyalink_core.h"
#include "utils.h"
#include "system_data.h"

int init_device(struct Arguments *arguments, tuya_mqtt_context_t *client);
void send_report(tuya_mqtt_context_t *client, struct NetStats *net_stats,
		 struct SysStats *sys_stats, float cpu_usage, char *device_id);

#endif
