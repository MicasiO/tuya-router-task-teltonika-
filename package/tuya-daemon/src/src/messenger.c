#include <libubox/blob.h>
#include <stdio.h>
#include <stdlib.h>
#include "messenger.h"
#include <string.h>
#include <sys/syslog.h>
#include <unistd.h>
#include "cJSON.h"
#include "esp_data.h"
#include "tuya_cacert.h"
#include "tuya_error_code.h"
#include "tuyalink_core.h"
#include "utils.h"

#define FILE_LOG_LOCATION "/tmp/tuya_action.log"

extern volatile int running;

static void on_connected(tuya_mqtt_context_t *context, void *user_data);
static void on_disconnect(tuya_mqtt_context_t *context, void *user_data);
static void on_messages(tuya_mqtt_context_t *context, void *user_data,
			const tuyalink_message_t *msg);

static void send_float(float value, char *label, cJSON *json_root);
static void send_string(char *value, char *label, cJSON *json_root);

static void parse_action(tuya_mqtt_context_t *client, char *data);
static void parse_action_devices(tuya_mqtt_context_t *client);
static void parse_action_toggle(tuya_mqtt_context_t *client, cJSON *payload);
static void parse_action_sensor(tuya_mqtt_context_t *client, cJSON *payload);

static void send_devices_result(tuya_mqtt_context_t *client, const char *data[],
				int len);
static void send_toggle_result(tuya_mqtt_context_t *client, cJSON *data);
static void send_sensor_result(tuya_mqtt_context_t *client, cJSON *data);

int init_device(struct Arguments *arguments, tuya_mqtt_context_t *client)
{
	int ret = tuya_mqtt_init(client,
				 &(const tuya_mqtt_config_t){
					 .host = "m1.tuyacn.com",
					 .port = 8883,
					 .cacert = tuya_cacert_pem,
					 .cacert_len = sizeof(tuya_cacert_pem),
					 .device_id = arguments->dev_id,
					 .device_secret = arguments->dev_secret,
					 .keepalive = 100,
					 .timeout_ms = 2000,
					 .on_connected = on_connected,
					 .on_disconnect = on_disconnect,
					 .on_messages = on_messages});
	if (ret != OPRT_OK) {
		running = 0;
		return ret;
	}

	ret = tuya_mqtt_connect(client);
	if (ret != OPRT_OK) {
		running = 0;
		return ret;
	}

	return 0;
}


static void send_float(float value, char *label, cJSON *json_root)
{
	if (!running)
		return;

	cJSON *inner_obj = cJSON_CreateObject();
	cJSON_AddNumberToObject(inner_obj, "value", value);
	cJSON_AddItemToObject(json_root, label, inner_obj);
}

static void send_string(char *value, char *label, cJSON *json_root)
{
	if (!running)
		return;

	cJSON *inner_obj = cJSON_CreateObject();
	cJSON_AddStringToObject(inner_obj, "value", value);
	cJSON_AddItemToObject(json_root, label, inner_obj);
}

static void on_connected(tuya_mqtt_context_t *context, void *user_data)
{
	syslog(LOG_INFO, "[INFO] Connected to cloud");
}

static void on_disconnect(tuya_mqtt_context_t *context, void *user_data)
{
	syslog(LOG_INFO, "[INFO] Disconnected from cloud");
	running = 0;
}

static void on_messages(tuya_mqtt_context_t *context, void *user_data,
			const tuyalink_message_t *msg)
{
	switch (msg->type) {
	case THING_TYPE_ACTION_EXECUTE:
		parse_action(context, msg->data_string);
		break;
	default:
		break;
	}
}

static void parse_action(tuya_mqtt_context_t *client, char *data)
{
	if (!running)
		return;

	cJSON *root = cJSON_Parse(data);
	cJSON *action_code =
		cJSON_GetObjectItemCaseSensitive(root, "actionCode");
	cJSON *payload = cJSON_GetObjectItemCaseSensitive(root, "inputParams");

	if (strcmp(action_code->valuestring, "get_devices") == 0) {
		parse_action_devices(client);
	} else if (strcmp(action_code->valuestring, "set_toggle") == 0) {
		parse_action_toggle(client, payload);
	} else if (strcmp(action_code->valuestring, "get_sensor") == 0) {
		parse_action_sensor(client, payload);
	}

	cJSON_Delete(root);
}


static void parse_action_devices(tuya_mqtt_context_t *client)
{
	if (!running)
		return;

	syslog(LOG_INFO, "[INFO] Received action: \"get_devices\"");
	syslog(LOG_DEBUG,
	       "[DEBUG] Querying ubus esp-controller for devices...");

	cJSON *data = ubus_get_devices();
	if (data == NULL)
		return;

	cJSON *devices = cJSON_GetObjectItemCaseSensitive(data, "devices");
	int devices_str_arr_len = cJSON_GetArraySize(devices);

	char *devices_str_arr[devices_str_arr_len];

	int i = 0;
	cJSON *device = NULL;
	cJSON_ArrayForEach(device, devices)
	{
		devices_str_arr[i] = cJSON_PrintUnformatted(device);
		i += 1;
	}

	send_devices_result(client, devices_str_arr, devices_str_arr_len);

	// cleanup
	for (int j = 0; j < devices_str_arr_len; j++) {
		if (devices_str_arr[j] != NULL) {
			free(devices_str_arr[j]);
		}
	}

	cJSON_Delete(data);
}

static void parse_action_toggle(tuya_mqtt_context_t *client, cJSON *payload)
{
	if (!running)
		return;

	syslog(LOG_INFO, "[INFO] Received action: \"set_toggle\"");
	syslog(LOG_DEBUG, "[DEBUG] Querying ubus esp-controller for toggle...");

	cJSON *port = cJSON_GetObjectItemCaseSensitive(payload, "port");
	cJSON *pin = cJSON_GetObjectItemCaseSensitive(payload, "pin");
	cJSON *on_off = cJSON_GetObjectItemCaseSensitive(payload, "on_off");

	if (port == NULL || pin == NULL || on_off == NULL)
		return;

	struct blob_buf port_pin = {0};
	blob_buf_init(&port_pin, 0);

	blobmsg_add_string(&port_pin, "port", port->valuestring);
	blobmsg_add_u32(&port_pin, "pin", pin->valueint);

	cJSON *data = ubus_get_toggle(on_off->valuestring, &port_pin);

	send_toggle_result(client, data);

	// cleanup
	blob_buf_free(&port_pin);
	cJSON_Delete(data);
}

static void parse_action_sensor(tuya_mqtt_context_t *client, cJSON *payload)
{
	if (!running)
		return;

	syslog(LOG_INFO, "[INFO] Received action: \"get_sensor\"");
	syslog(LOG_DEBUG, "[DEBUG] Querying ubus esp-controller for sensor...");

	cJSON *port = cJSON_GetObjectItemCaseSensitive(payload, "port");
	cJSON *pin = cJSON_GetObjectItemCaseSensitive(payload, "pin");
	cJSON *model = cJSON_GetObjectItemCaseSensitive(payload, "model");
	cJSON *sensor = cJSON_GetObjectItemCaseSensitive(payload, "sensor");

	if (port == NULL || pin == NULL || model == NULL || sensor == NULL)
		return;

	struct blob_buf port_pin_model_sensor = {0};
	blob_buf_init(&port_pin_model_sensor, 0);

	blobmsg_add_string(&port_pin_model_sensor, "port", port->valuestring);
	blobmsg_add_string(&port_pin_model_sensor, "model", model->valuestring);
	blobmsg_add_string(&port_pin_model_sensor, "sensor",
			   sensor->valuestring);
	blobmsg_add_u32(&port_pin_model_sensor, "pin", pin->valueint);

	cJSON *data = ubus_get_sensor(&port_pin_model_sensor);

	send_sensor_result(client, data);

	// cleanup
	blob_buf_free(&port_pin_model_sensor);
	cJSON_Delete(data);
}

static void send_devices_result(tuya_mqtt_context_t *client, const char *data[],
				int len)
{
	if (!running)
		return;

	cJSON *root = cJSON_CreateObject();

	cJSON_AddItemToObject(root, "devices",
			      cJSON_CreateStringArray(data, len));

	char *out = cJSON_PrintUnformatted(root);

	tuyalink_thing_property_report(client, NULL, out);

	syslog(LOG_DEBUG, "[DEBUG] Sent devices property");

	free(out);
	cJSON_Delete(root);
}

static void send_toggle_result(tuya_mqtt_context_t *client, cJSON *data)
{
	if (!running)
		return;

	cJSON *root = cJSON_CreateObject();
	cJSON *msg = cJSON_GetObjectItemCaseSensitive(data, "msg");

	cJSON_AddStringToObject(root, "toggle", msg->valuestring);

	char *out = cJSON_PrintUnformatted(root);

	tuyalink_thing_property_report(client, NULL, out);

	syslog(LOG_DEBUG, "[DEBUG] Sent toggle property");

	free(out);
	cJSON_Delete(root);
}

static void send_sensor_result(tuya_mqtt_context_t *client, cJSON *data)
{
	if (!running)
		return;

	cJSON *root = cJSON_CreateObject();
	cJSON *sensor_data = cJSON_GetObjectItemCaseSensitive(data, "data");
	if (sensor_data != NULL) {
		cJSON *humidity = cJSON_GetObjectItemCaseSensitive(sensor_data,
								   "humidity");
		cJSON *temperature = cJSON_GetObjectItemCaseSensitive(
			sensor_data, "temperature");
		char data_str[256];
		snprintf(
			data_str, 256,
			"Sensor data retrieved. Temperature: %.2f, humidity: %d",
			temperature->valuedouble, humidity->valueint);

		cJSON_AddStringToObject(root, "sensor", data_str);
	} else {
		cJSON *msg = cJSON_GetObjectItemCaseSensitive(data, "msg");
		cJSON_AddStringToObject(root, "sensor", msg->valuestring);
	}

	char *out = cJSON_PrintUnformatted(root);

	tuyalink_thing_property_report(client, NULL, out);

	syslog(LOG_DEBUG, "[DEBUG] Sent sensor property");

	free(out);
	cJSON_Delete(root);
}
