#ifndef TYPES_H
#define TYPES_H

#include <libubus.h>

enum { DEVICES_ON_PORT, DEVICES_ON_PIN, __DEVICES_ON_MAX };
enum {
	DEVICES_GET_PORT,
	DEVICES_GET_PIN,
	DEVICES_GET_MODEL,
	DEVICES_GET_SENSOR,
	__DEVICES_GET_MAX
};

extern const struct blobmsg_policy devices_on_off_policy[];
extern const struct blobmsg_policy devices_get_policy[];

extern const struct ubus_method devices_methods[];

extern struct ubus_object_type devices_object_type;
extern struct ubus_object devices_object;

#endif
