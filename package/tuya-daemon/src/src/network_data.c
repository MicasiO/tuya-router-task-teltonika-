#include "network_data.h"
#include "cJSON.h"
#include <libubox/blob.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/syslog.h>
#include <libubox/blobmsg.h>
#include <uci.h>

static const struct blobmsg_policy network_policy[] = {
	[NET_IP_DATA] = {.name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY},
	[NET_DEVICE] = {.name = "device", .type = BLOBMSG_TYPE_STRING}};

static const struct blobmsg_policy net_device_policy[] = {
	[NET_DEV_STATS] = {.name = "statistics", .type = BLOBMSG_TYPE_TABLE}};

static void network_info_callback(struct ubus_request *req, int type,
				  struct blob_attr *msg);
static void network_device_callback(struct ubus_request *req, int type,
				    struct blob_attr *msg);

static void loop_network_devices(struct NetworkInfoList *info,
				 struct ubus_context *ubus_ctx,
				 struct uci_package *package);

struct NetworkInfoList *get_network_info_list()
{
	struct uci_package *package = NULL;
	struct uci_context *uci_ctx = uci_alloc_context();

	struct NetworkInfoList *info =
		init_network_info_list(uci_ctx, &package);
	if (info == NULL) {
		syslog(LOG_ERR,
		       "[ERROR] calloc call failed on NetworkInfoList: %s",
		       strerror(errno));
		goto cleanup;
	}

	struct ubus_context *ubus_ctx = ubus_connect(NULL);
	if (ubus_ctx == NULL) {
		info = NULL;
		syslog(LOG_ERR, "[ERROR] Failed connecting to ubus");
		goto cleanup;
	}

	loop_network_devices(info, ubus_ctx, package);

cleanup:
	if (ubus_ctx != NULL) {
		ubus_free(ubus_ctx);
	}

	if (uci_ctx != NULL) {
		uci_free_context(uci_ctx);
	}
	return info;
}


void free_network_info(struct NetworkInfoList *net_info)
{
	if (net_info == NULL) {
		return;
	}

	for (int i = 0; i < net_info->size; i++) {
		if (net_info->interfaces[i].ip != NULL) {
			free(net_info->interfaces[i].ip);
			net_info->interfaces[i].ip = NULL;
		}
		if (net_info->interfaces[i].name != NULL) {
			free(net_info->interfaces[i].name);
			net_info->interfaces[i].name = NULL;
		}
	}

	free(net_info->interfaces);
	net_info->interfaces = NULL;
	free(net_info);
	net_info = NULL;
}

static void loop_network_devices(struct NetworkInfoList *info,
				 struct ubus_context *ubus_ctx,
				 struct uci_package *package)
{
	struct uci_element *i = NULL;
	int net_if_idx = 0;
	uci_foreach_element(&package->sections, i)
	{
		struct uci_section *section = uci_to_section(i);
		char *section_type = section->type;
		char *section_name = section->e.name;

		if (strcmp(section_type, "interface") != 0
		    || strcmp(section_name, "loopback") == 0) {
			continue;
		}

		info->interfaces[net_if_idx].name = strdup(section_name);

		char lookup[64];
		snprintf(lookup, sizeof(lookup), "network.interface.%s",
			 section_name);

		syslog(LOG_DEBUG, "[DEBUG] requesting %s through ubus...",
		       lookup);

		uint32_t id;
		if (ubus_lookup_id(ubus_ctx, lookup, &id) == 0) {
			ubus_invoke(ubus_ctx, id, "status", NULL,
				    network_info_callback,
				    &(info->interfaces[net_if_idx]), 3000);
		}

		net_if_idx += 1;
	}
}

struct NetworkInfoList *init_network_info_list(struct uci_context *uci_ctx,
					       struct uci_package **package)
{
	struct NetworkInfoList *info =
		calloc(1, sizeof(struct NetworkInfoList));
	if (info == NULL) {
		return NULL;
	}

	int size = 0;

	// calculate NetworkInfoList size
	if (uci_load(uci_ctx, "network", package) != UCI_OK) {
		syslog(LOG_ERR,
		       "[ERROR] uci_load call failed on NetworkInfoList");
		free(info);
		return NULL;
	}

	struct uci_element *i = NULL;
	uci_foreach_element(&(*package)->sections, i)
	{
		struct uci_section *section = uci_to_section(i);
		char *section_type = section->type;
		char *section_name = section->e.name;

		if (strcmp(section_type, "interface") != 0
		    || strcmp(section_name, "loopback") == 0) {
			continue;
		}

		size += 1;
	}

	// now we have size and we can calloc appropriately
	info->size = size;
	info->interfaces = calloc(size, sizeof(struct NetworkInfo));
	if (info->interfaces == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc call failed on NetInfo: %s",
		       strerror(errno));
		free(info);
		return NULL;
	}

	return info;
}

static void network_info_callback(struct ubus_request *req, int type,
				  struct blob_attr *msg)
{
	if (!msg)
		return;

	struct NetworkInfo *info = (struct NetworkInfo *)req->priv;

	struct blob_attr *net_arr[__NET_MAX];
	blobmsg_parse(network_policy, __NET_MAX, net_arr, blob_data(msg),
		      blob_len(msg));

	if (!(net_arr[NET_IP_DATA])) {
		syslog(LOG_ERR,
		       "[ERROR] Failed to retrieve network info from interface: %s",
		       info->name);
		return;
	}

	// get rx tx values
	if (net_arr[NET_DEVICE]) {
		struct ubus_context *ctx = ubus_connect(NULL);
		if (ctx == NULL) {
			goto ip_subnet;
		}

		uint32_t id;
		if (ubus_lookup_id(ctx, "network.device", &id) == 0) {

			struct blob_buf b = {0};
			blob_buf_init(&b, 0);

			const char *dev_name =
				blobmsg_get_string(net_arr[NET_DEVICE]);
			blobmsg_add_string(&b, "name", dev_name);

			ubus_invoke(ctx, id, "status", b.head,
				    network_device_callback, info, 3000);

			blob_buf_free(&b);
		} else {
			syslog(LOG_ERR,
			       "[ERROR] Failed to retrieve ubus 'network.device'");
		}

		ubus_free(ctx);
	}

ip_subnet:;
	// get ip and subnet
	struct blob_attr *net_arr_attr = net_arr[0];

	char *json_data = blobmsg_format_json(net_arr_attr, true);

	cJSON *json_arr = cJSON_Parse(json_data);
	if (json_arr == NULL) {
		syslog(LOG_ERR, "[ERROR] cJSON_Parse failed on json_arr");
		free(json_data);
		return;
	}

	cJSON *json_obj = cJSON_GetArrayItem(json_arr, 0);
	if (json_obj != NULL) {
		cJSON *address_json =
			cJSON_GetObjectItemCaseSensitive(json_obj, "address");
		cJSON *mask_json =
			cJSON_GetObjectItemCaseSensitive(json_obj, "mask");

		info->ip = strdup(address_json->valuestring);
		info->subnet = mask_json->valueint;
	}

	cJSON_Delete(json_arr);
	free(json_data);

	syslog(LOG_DEBUG, "[DEBUG] Network info retrieved from ubus");
}

static void network_device_callback(struct ubus_request *req, int type,
				    struct blob_attr *msg)
{
	if (!msg)
		return;

	struct NetworkInfo *info = (struct NetworkInfo *)req->priv;

	struct blob_attr *table[__NET_DEV_MAX];
	blobmsg_parse(net_device_policy, __NET_DEV_MAX, table, blob_data(msg),
		      blob_len(msg));


	if (table[NET_DEV_STATS]) {

		char *json_data =
			blobmsg_format_json(table[NET_DEV_STATS], true);

		cJSON *json_obj = cJSON_Parse(json_data);
		if (json_obj == NULL) {
			syslog(LOG_ERR,
			       "[ERROR] cJSON_Parse failed on json_arr");
			free(json_data);
			return;
		}

		cJSON *rx_json = cJSON_GetObjectItemCaseSensitive(json_obj,
								  "rx_packets");
		cJSON *tx_json = cJSON_GetObjectItemCaseSensitive(json_obj,
								  "tx_packets");

		info->rx = rx_json->valueint;
		info->tx = tx_json->valueint;

		cJSON_Delete(json_obj);
		free(json_data);
	}
}
