#include "methods.h"
#include <libserialport.h>
#include <libubox/blob.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>
#include <ubusmsg.h>
#include "device.h"
#include "types.h"
#include "utils.h"

#define MAX_BUF_SIZE 256
#define PORT_TIMEOUT 5000

int devices_devices(struct ubus_context *ctx, struct ubus_object *obj,
		    struct ubus_request_data *req, const char *methods,
		    struct blob_attr *msg)
{

	struct DeviceList *devices = get_devices();
	if (devices == NULL) {
		return UBUS_STATUS_NO_DATA;
	}

	struct blob_buf b = {0};

	blob_buf_init(&b, 0);

	void *array_c = blobmsg_open_array(&b, NULL);

	for (int i = 0; i < devices->size; i++) {
		void *table_c = blobmsg_open_table(&b, NULL);

		char *device_json = get_device_json(&(devices->items[i]));
		blobmsg_add_json_from_string(&b, device_json);

		free(device_json);
		blobmsg_close_table(&b, table_c);
	}


	blobmsg_close_array(&b, array_c);
	ubus_send_reply(ctx, req, b.head);
	blob_buf_free(&b);

	free_devices(devices);

	syslog(LOG_INFO,
	       "[INFO] Successfully returned result from devices call");
	return 0;
}

int devices_on_off(struct ubus_context *ctx, struct ubus_object *obj,
		   struct ubus_request_data *req, const char *methods,
		   struct blob_attr *msg)
{

	int ret = 0;

	struct blob_attr *tb[__DEVICES_ON_MAX];
	struct blob_buf b = {};

	blobmsg_parse(devices_on_off_policy, __DEVICES_ON_MAX, tb,
		      blob_data(msg), blob_len(msg));

	if (!tb[DEVICES_ON_PIN] || !tb[DEVICES_ON_PORT])
		return UBUS_STATUS_INVALID_ARGUMENT;

	int32_t pin = blobmsg_get_u32(tb[DEVICES_ON_PIN]);
	char *port_str = blobmsg_get_string(tb[DEVICES_ON_PORT]);

	struct DeviceList *devices = get_devices();
	if (devices == NULL) {
		return UBUS_STATUS_NO_DATA;
	}

	struct sp_port *port = NULL;

	int init_res = init_port_read_write(devices, &port, port_str);
	if (init_res != UBUS_STATUS_OK) {
		free_devices(devices);
		return init_res;
	}

	char payload[30 + int32_t_len(pin)];

	snprintf(payload, 30 + int32_t_len(pin),
		 "{\"action\": \"%s\", \"pin\": %d}", methods, pin);

	int size = strlen(payload);
	int result;

	result = sp_blocking_write(port, payload, size, PORT_TIMEOUT);
	if (result <= 0) {
		syslog(LOG_ERR, "[ERROR] Failed to write data to port");
		ret = UBUS_STATUS_CONNECTION_FAILED;
		goto cleanup;
	}

	char *recv_buf = calloc(MAX_BUF_SIZE, sizeof(char));
	if (recv_buf == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc failed on devices_get");
		ret = UBUS_STATUS_UNKNOWN_ERROR;
		goto cleanup;
	}

	result = sp_blocking_read(port, recv_buf, MAX_BUF_SIZE, PORT_TIMEOUT);
	if (result <= 0) {
		syslog(LOG_ERR, "[ERROR] Failed to read data from port");
		free(recv_buf);
		ret = UBUS_STATUS_TIMEOUT;
		goto cleanup;
	}

	recv_buf[result] = '\0';

	blob_buf_init(&b, 0);
	blobmsg_add_json_from_string(&b, recv_buf);
	ubus_send_reply(ctx, req, b.head);
	blob_buf_free(&b);

	free(recv_buf);

	syslog(LOG_INFO,
	       "[INFO] Successfully returned result from on/off call");

cleanup:
	if (port != NULL)
		sp_close(port);
	free_devices(devices);

	return ret;
}

int devices_get(struct ubus_context *ctx, struct ubus_object *obj,
		struct ubus_request_data *req, const char *methods,
		struct blob_attr *msg)
{

	int ret = 0;

	struct blob_attr *tb[__DEVICES_GET_MAX];
	struct blob_buf b = {};

	blobmsg_parse(devices_get_policy, __DEVICES_GET_MAX, tb, blob_data(msg),
		      blob_len(msg));

	if (!tb[DEVICES_GET_PIN] || !tb[DEVICES_GET_PORT]
	    || !tb[DEVICES_GET_MODEL] || !tb[DEVICES_GET_SENSOR])
		return UBUS_STATUS_INVALID_ARGUMENT;

	int32_t pin = blobmsg_get_u32(tb[DEVICES_GET_PIN]);
	char *port_str = blobmsg_get_string(tb[DEVICES_GET_PORT]);
	char *model_str = blobmsg_get_string(tb[DEVICES_GET_MODEL]);
	char *sensor_str = blobmsg_get_string(tb[DEVICES_GET_SENSOR]);

	struct DeviceList *devices = get_devices();
	if (devices == NULL) {
		return UBUS_STATUS_NO_DATA;
	}

	struct sp_port *port = NULL;

	int init_res = init_port_read_write(devices, &port, port_str);
	if (init_res != UBUS_STATUS_OK) {
		free_devices(devices);
		return init_res;
	}

	size_t payload_len =
		54 + int32_t_len(pin) + strlen(model_str) + strlen(sensor_str);
	char payload[payload_len];

	snprintf(
		payload, payload_len,
		"{\"action\": \"get\", \"sensor\": \"%s\", \"pin\": %d, \"model\": \"%s\"}",
		sensor_str, pin, model_str);

	int size = strlen(payload);
	int result;

	result = sp_blocking_write(port, payload, size, PORT_TIMEOUT);
	if (result <= 0) {
		syslog(LOG_ERR, "[ERROR] Failed to write data to port");
		ret = UBUS_STATUS_CONNECTION_FAILED;
		goto cleanup;
	}

	char *recv_buf = calloc(MAX_BUF_SIZE, sizeof(char));
	if (recv_buf == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc failed on devices_get");
		ret = UBUS_STATUS_UNKNOWN_ERROR;
		goto cleanup;
	}

	result = sp_blocking_read(port, recv_buf, MAX_BUF_SIZE, PORT_TIMEOUT);
	if (result <= 0) {
		syslog(LOG_ERR, "[ERROR] Failed to read data from port");
		free(recv_buf);
		ret = UBUS_STATUS_TIMEOUT;
		goto cleanup;
	}

	recv_buf[result] = '\0';

	blob_buf_init(&b, 0);
	blobmsg_add_json_from_string(&b, recv_buf);
	ubus_send_reply(ctx, req, b.head);
	blob_buf_free(&b);

	free(recv_buf);

	syslog(LOG_INFO, "[INFO] Successfully returned result from get call");

cleanup:
	if (port != NULL) {
		sp_close(port);
	}

	free_devices(devices);

	return ret;
}
