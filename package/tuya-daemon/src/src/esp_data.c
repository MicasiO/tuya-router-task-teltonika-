#include "esp_data.h"
#include <libubox/blobmsg.h>
#include "cJSON.h"
#include <libubox/blob.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <sys/syslog.h>
#include <ubusmsg.h>

static const struct blobmsg_policy esp_devices_policy[] = {
	[ESP_DEVICES_PORT] = {.name = "port", .type = BLOBMSG_TYPE_STRING},
	[ESP_DEVICES_VENDOR] = {.name = "vendor_id",
				.type = BLOBMSG_TYPE_STRING},
	[ESP_DEVICES_PRODUCT] = {.name = "product_id",
				 .type = BLOBMSG_TYPE_STRING}};

static const struct blobmsg_policy esp_result_policy[] = {
	[ESP_RESULT_RC] = {.name = "rc", .type = BLOBMSG_TYPE_INT32},
	[ESP_RESULT_MSG] = {.name = "msg", .type = BLOBMSG_TYPE_STRING},
	[ESP_RESULT_DATA] = {.name = "data", .type = BLOBMSG_TYPE_TABLE}};

static void ubus_devices_callback(struct ubus_request *req, int type,
				  struct blob_attr *msg);

static void ubus_toggle_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg);

static void ubus_sensor_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg);


cJSON *ubus_get_devices()
{

	cJSON *root = cJSON_CreateObject();
	cJSON *devices = cJSON_AddArrayToObject(root, "devices");

	struct ubus_context *ctx = ubus_connect(NULL);
	if (ctx == NULL) {
		syslog(LOG_ERR, "[ERROR] Failed connecting to ubus");
		cJSON_Delete(root);
		return NULL;
	}

	uint32_t id;
	if (ubus_lookup_id(ctx, "esp-controller", &id) == 0) {
		int ubus_ret =
			ubus_invoke(ctx, id, "devices", NULL,
				    ubus_devices_callback, devices, 3000);

		if (ubus_ret != UBUS_STATUS_OK) {
			syslog(LOG_DEBUG, "[DEBUG] Failed to retrieve devices");

			cJSON_AddStringToObject(root, "msg",
						"Failed to retrieve devices");
		}
	}

	ubus_free(ctx);

	return root;
}

cJSON *ubus_get_toggle(char *value, struct blob_buf *port_pin)
{

	cJSON *root = cJSON_CreateObject();

	struct ubus_context *ctx = ubus_connect(NULL);
	if (ctx == NULL) {
		syslog(LOG_ERR, "[ERROR] Failed connecting to ubus");
		cJSON_Delete(root);
		return NULL;
	}

	uint32_t id;
	if (ubus_lookup_id(ctx, "esp-controller", &id) == 0) {
		int ubus_ret = ubus_invoke(ctx, id, value, port_pin->head,
					   ubus_toggle_callback, root, 10000);
		if (ubus_ret != UBUS_STATUS_OK) {
			syslog(LOG_DEBUG,
			       "[DEBUG] Retrieving available devices failed");

			switch (ubus_ret) {
			case UBUS_STATUS_INVALID_ARGUMENT:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. Invalid argument (wrong port?)");
				break;
			case UBUS_STATUS_CONNECTION_FAILED:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. Could not write data to port");
				break;
			case UBUS_STATUS_NO_DATA:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. No ports are available");
				break;
			default:
				cJSON_AddStringToObject(root, "msg",
							"Failed to toggle pin");
				break;
			}

			cJSON_AddNumberToObject(root, "rc", -1);
		}
	}

	ubus_free(ctx);

	return root;
}

cJSON *ubus_sensor_toggle(struct blob_buf *port_pin_model_sensor)
{
	cJSON *root = cJSON_CreateObject();

	struct ubus_context *ctx = ubus_connect(NULL);
	if (ctx == NULL) {
		syslog(LOG_ERR, "[ERROR] Failed connecting to ubus");
		cJSON_Delete(root);
		return NULL;
	}

	uint32_t id;
	if (ubus_lookup_id(ctx, "esp-controller", &id) == 0) {
		int ubus_ret =
			ubus_invoke(ctx, id, value, port_pin_model_sensor->head,
				    ubus_sensor_callback, root, 10000);
		if (ubus_ret != UBUS_STATUS_OK) {
			syslog(LOG_DEBUG,
			       "[DEBUG] Retrieving available devices failed");

			switch (ubus_ret) {
			case UBUS_STATUS_INVALID_ARGUMENT:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. Invalid argument (wrong port?)");
				break;
			case UBUS_STATUS_CONNECTION_FAILED:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. Could not write data to port");
				break;
			case UBUS_STATUS_NO_DATA:
				cJSON_AddStringToObject(
					root, "msg",
					"Failed to toggle pin. No ports are available");
				break;
			default:
				cJSON_AddStringToObject(root, "msg",
							"Failed to toggle pin");
				break;
			}

			cJSON_AddNumberToObject(root, "rc", -1);
		}
	}

	ubus_free(ctx);

	return root;
}


static void ubus_devices_callback(struct ubus_request *req, int type,
				  struct blob_attr *msg)
{
	if (!msg)
		return;

	cJSON *devices = (cJSON *)req->priv;

	struct blob_attr *array_elem;
	size_t array_rem;

	blobmsg_for_each_attr(array_elem, msg, array_rem)
	{

		struct blob_attr *sub_array_elem;
		size_t sub_array_rem;

		blobmsg_for_each_attr(sub_array_elem, array_elem, sub_array_rem)
		{

			cJSON *device = cJSON_CreateObject();

			struct blob_attr *tb[__ESP_DEVICES_MAX];
			blobmsg_parse(esp_devices_policy, __ESP_DEVICES_MAX, tb,
				      blobmsg_data(sub_array_elem),
				      blobmsg_data_len(sub_array_elem));

			if (tb[ESP_DEVICES_PORT])
				cJSON_AddStringToObject(
					device, "port",
					blobmsg_get_string(
						tb[ESP_DEVICES_PORT]));

			if (tb[ESP_DEVICES_VENDOR])
				cJSON_AddStringToObject(
					device, "vendor_id",
					blobmsg_get_string(
						tb[ESP_DEVICES_VENDOR]));

			if (tb[ESP_DEVICES_PRODUCT])
				cJSON_AddStringToObject(
					device, "product_id",
					blobmsg_get_string(
						tb[ESP_DEVICES_PRODUCT]));


			cJSON_AddItemToArray(devices, device);
		}
	}

	syslog(LOG_DEBUG, "[DEBUG] Available devices retrieved from ubus");
}

static void ubus_toggle_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg)
{
	cJSON *root = (cJSON *)req->priv;

	if (!msg)
		return;

	struct blob_attr *table[__ESP_RESULT_MAX];
	blobmsg_parse(esp_result_policy, __ESP_RESULT_MAX, table,
		      blob_data(msg), blob_len(msg));

	if (table[ESP_RESULT_RC])
		cJSON_AddNumberToObject(root, "rc",
					blobmsg_get_u32(table[ESP_RESULT_RC]));

	if (table[ESP_RESULT_MSG])
		cJSON_AddStringToObject(
			root, "msg", blobmsg_get_string(table[ESP_RESULT_MSG]));


	syslog(LOG_DEBUG, "[DEBUG] Toggled device pin");
}

static void ubus_sensor_callback(struct ubus_request *req, int type,
				 struct blob_attr *msg)
{
	cJSON *root = (cJSON *)req->priv;

	if (!msg)
		return;

	struct blob_attr *table[__ESP_RESULT_MAX];
	blobmsg_parse(esp_result_policy, __ESP_RESULT_MAX, table,
		      blob_data(msg), blob_len(msg));

	if (table[ESP_RESULT_RC])
		cJSON_AddNumberToObject(root, "rc",
					blobmsg_get_u32(table[ESP_RESULT_RC]));

	if (table[ESP_RESULT_MSG])
		cJSON_AddStringToObject(
			root, "msg", blobmsg_get_string(table[ESP_RESULT_MSG]));

	if (table[ESP_RESULT_DATA])
		cJSON_AddStringToObject(
			root, "msg", blobmsg_get_string(table[ESP_RESULT_MSG]));


	syslog(LOG_DEBUG, "[DEBUG] Toggled device pin");
}
