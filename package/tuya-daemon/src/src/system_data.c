#include "system_data.h"
#include <libubox/blob.h>
#include <libubox/blobmsg_json.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/syslog.h>
#include <libubox/blobmsg.h>
#include <uci.h>

static const struct blobmsg_policy ram_policy[] = {
	[RAM_TOTAL] = {.name = "total", .type = BLOBMSG_TYPE_INT64},
	[RAM_FREE] = {.name = "free", .type = BLOBMSG_TYPE_INT64}};

static const struct blobmsg_policy info_policy[] = {
	[INFO_UPTIME] = {.name = "uptime", .type = BLOBMSG_TYPE_INT32},
	[INFO_MEMORY] = {.name = "memory", .type = BLOBMSG_TYPE_TABLE}};

static void system_info_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg);

struct SystemInfo *get_system_info()
{
	struct SystemInfo *info = calloc(1, sizeof(struct SystemInfo));
	if (info == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc call failed on SystemInfo: %s",
		       strerror(errno));
		return NULL;
	}

	struct ubus_context *ctx = ubus_connect(NULL);
	if (!ctx) {
		info = NULL;
		syslog(LOG_ERR, "[ERROR] Failed connecting to ubus");
		return NULL;
	}

	uint32_t id;
	if (ubus_lookup_id(ctx, "system", &id) == 0) {
		ubus_invoke(ctx, id, "info", NULL, system_info_callback, info,
			    3000);
	}

	ubus_free(ctx);

	return info;
}


static void system_info_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg)
{
	if (!msg)
		return;

	struct SystemInfo *info = (struct SystemInfo *)req->priv;

	struct blob_attr *table[__INFO_MAX];
	blobmsg_parse(info_policy, __INFO_MAX, table, blob_data(msg),
		      blob_len(msg));

	if (table[INFO_UPTIME])
		info->uptime = blobmsg_get_u32(table[INFO_UPTIME]);

	if (table[INFO_MEMORY]) {
		struct blob_attr *mem_table[__RAM_MAX];
		blobmsg_parse(ram_policy, __RAM_MAX, mem_table,
			      blobmsg_data(table[INFO_MEMORY]),
			      blobmsg_data_len(table[INFO_MEMORY]));

		if (mem_table[RAM_TOTAL])
			info->total_ram = blobmsg_get_u64(mem_table[RAM_TOTAL]);

		if (mem_table[RAM_FREE])
			info->free_ram = blobmsg_get_u64(mem_table[RAM_FREE]);
	}

	syslog(LOG_DEBUG, "[DEBUG] System info retrieved from ubus");
}
