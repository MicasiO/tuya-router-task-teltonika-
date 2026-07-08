#ifndef MESSENGER_H
#define MESSENGER_H

#include "network_data.h"
#include "tuyalink_core.h"
#include "utils.h"
#include "system_data.h"

int init_device(struct Arguments *arguments, tuya_mqtt_context_t *client);
void send_report(tuya_mqtt_context_t *client, struct NetworkInfoList *net_stats,
		 struct SystemInfo *sys_stats, char *device_id);

#endif
