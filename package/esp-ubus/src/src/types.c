#include "types.h"
#include "methods.h"
#include <libubox/blobmsg.h>
#include <libubus.h>

const struct blobmsg_policy devices_on_off_policy[] = {
	[DEVICES_ON_PORT] = {.name = "port", .type = BLOBMSG_TYPE_STRING},
	[DEVICES_ON_PIN] = {.name = "pin", .type = BLOBMSG_TYPE_INT32}};

const struct blobmsg_policy devices_get_policy[] = {
	[DEVICES_GET_PORT] = {.name = "port", .type = BLOBMSG_TYPE_STRING},
	[DEVICES_GET_PIN] = {.name = "pin", .type = BLOBMSG_TYPE_INT32},
	[DEVICES_GET_MODEL] = {.name = "model", .type = BLOBMSG_TYPE_STRING},
	[DEVICES_GET_SENSOR] = {.name = "sensor", .type = BLOBMSG_TYPE_STRING}};

const struct ubus_method devices_methods[] = {
	UBUS_METHOD_NOARG("devices", devices_devices),
	UBUS_METHOD("on", devices_on_off, devices_on_off_policy),
	UBUS_METHOD("off", devices_on_off, devices_on_off_policy),
	UBUS_METHOD("get", devices_get, devices_get_policy)};

struct ubus_object_type devices_object_type =
	UBUS_OBJECT_TYPE("devices", devices_methods);

struct ubus_object devices_object = {.name = "esp-controller",
				     .type = &devices_object_type,
				     .methods = devices_methods,
				     .n_methods = ARRAY_SIZE(devices_methods)};
