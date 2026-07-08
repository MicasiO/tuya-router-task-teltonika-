#ifndef NETWORK_DATA_H
#define NETWORK_DATA_H

#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <stdint.h>
#include <uci.h>

enum { NET_IP_DATA, NET_DEVICE, __NET_MAX };
enum { NET_DEV_STATS, __NET_DEV_MAX };

struct NetworkInfoList {
	struct NetworkInfo *interfaces;
	int size;
};

struct NetworkInfo {
	char *name;
	char *ip;
	uint8_t subnet;
	uint32_t tx;
	uint32_t rx;
};

struct NetworkInfoList *get_network_info_list();
struct NetworkInfoList *init_network_info_list(struct uci_context *uci_ctx,
					       struct uci_package **package);

void free_network_info(struct NetworkInfoList *net_info);

#endif
