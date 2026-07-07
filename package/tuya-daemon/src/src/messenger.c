#include "messenger.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>
#include <unistd.h>
#include "cJSON.h"
#include "system_data.h"
#include "tuya_cacert.h"
#include "tuya_error_code.h"
#include "tuyalink_core.h"
#include "utils.h"

#define FILE_LOG_LOCATION "/tmp/tuya_action.log"

extern volatile __sig_atomic_t running;

static void on_connected(tuya_mqtt_context_t *context, void *user_data);
static void on_disconnect(tuya_mqtt_context_t *context, void *user_data);
static void on_messages(tuya_mqtt_context_t *context, void *user_data,
			const tuyalink_message_t *msg);

static void send_float(float value, char *label, cJSON *json_root);
static void send_string(char *value, char *label, cJSON *json_root);

static void parse_action(char *data);
static void parse_action_receive_text(const char *msg);

void send_report(tuya_mqtt_context_t *client, struct NetStats *net_stats,
		 struct SysStats *sys_stats, float cpu_usage, char *device_id)
{
	cJSON *root = cJSON_CreateObject();

	syslog(LOG_DEBUG, "[DEBUG] Reporting system uptime to cloud...");
	send_float(cpu_usage, "cpu_usage", root);

	syslog(LOG_DEBUG, "[DEBUG] Reporting system uptime to cloud...");
	send_float(sys_stats->uptime, "uptime", root);

	syslog(LOG_DEBUG, "[DEBUG] Reporting system free memory to cloud...");
	send_float((float)(sys_stats->free_mem / (powf(1024, 3))), "free_ram",
		   root);

	syslog(LOG_DEBUG, "[DEBUG] Reporting system total memory to cloud...");
	send_float((float)(sys_stats->total_mem / (powf(1024, 3))), "total_ram",
		   root);

	syslog(LOG_DEBUG,
	       "[DEBUG] Reporting system network interfaces to cloud...");

	cJSON *net_ifs_root = cJSON_CreateObject();
	cJSON *net_ifs_arr = cJSON_AddArrayToObject(net_ifs_root, "interfaces");

	for (int i = 0; i < net_stats->size; i++) {
		cJSON *inner_net_if = cJSON_CreateObject();

		cJSON_AddStringToObject(inner_net_if, "ip",
					net_stats->interfaces[i].ip);
		cJSON_AddStringToObject(inner_net_if, "net_mask",
					net_stats->interfaces[i].net_mask);
		cJSON_AddStringToObject(inner_net_if, "name",
					net_stats->interfaces[i].name);
		cJSON_AddNumberToObject(inner_net_if, "received",
					net_stats->interfaces[i].rx);
		cJSON_AddNumberToObject(inner_net_if, "sent",
					net_stats->interfaces[i].tx);

		cJSON_AddItemToArray(net_ifs_arr, inner_net_if);
	}

	char *net_ifs_formatted = cJSON_PrintUnformatted(net_ifs_root);

	send_string(net_ifs_formatted, "net_if", root);

	free(net_ifs_formatted);
	cJSON_Delete(net_ifs_root);

	char *json_string = cJSON_PrintUnformatted(root);

	tuyalink_thing_property_report(client, device_id, json_string);

	free(json_string);
	cJSON_Delete(root);

	syslog(LOG_INFO, "[INFO] Done sending report");
}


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
		parse_action(msg->data_string);
		break;
	default:
		break;
	}
}

static void parse_action(char *data)
{
	cJSON *root = cJSON_Parse(data);
	cJSON *action_code =
		cJSON_GetObjectItemCaseSensitive(root, "actionCode");

	if (strcmp(action_code->valuestring, "receive_text") == 0) {
		cJSON *input_params =
			cJSON_GetObjectItemCaseSensitive(root, "inputParams");

		cJSON *payload =
			cJSON_GetObjectItemCaseSensitive(input_params, "data");
		parse_action_receive_text(payload->valuestring);
	}

	cJSON_Delete(root);
}


static void parse_action_receive_text(const char *msg)
{
	syslog(LOG_INFO, "[INFO] Received action: \"receive_text\"");
	syslog(LOG_INFO, "[INFO] Saving action property to %s ...",
	       FILE_LOG_LOCATION);

	FILE *file = fopen(FILE_LOG_LOCATION, "a");

	if (file == NULL) {
		syslog(LOG_ERR, "[ERROR] Failed opening file: \"%s\", %s",
		       FILE_LOG_LOCATION, strerror(errno));

		return;
	}

	fprintf(file, "%s\n", msg);

	fclose(file);
}
