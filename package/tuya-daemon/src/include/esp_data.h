#ifndef ESP_DATA_H
#define ESP_DATA_H

#include "cJSON.h"
#include <libubox/blobmsg.h>

enum {
	ESP_DEVICES_PORT,
	ESP_DEVICES_VENDOR,
	ESP_DEVICES_PRODUCT,
	__ESP_DEVICES_MAX
};
enum { ESP_DATA_HUMIDITY, ESP_DATA_TEMPERATURE, __ESP_DATA_MAX };
enum { ESP_RESULT_RC, ESP_RESULT_MSG, ESP_RESULT_DATA, __ESP_RESULT_MAX };

struct EspDevice {
	char *port;
	char *vendor_id;
	char *product_id;
};

struct EspResult {
	int rc;
	char *msg;
	char *data;
};


cJSON *ubus_get_devices();
cJSON *ubus_get_toggle(char *value, struct blob_buf *port_pin);
cJSON *ubus_get_sensor(struct blob_buf *port_pin_model_sensor);

#endif
