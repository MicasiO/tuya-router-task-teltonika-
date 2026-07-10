#ifndef METHODS_H
#define METHODS_H

#include <libubox/blob.h>
#include <libubus.h>


int devices_devices(struct ubus_context *ctx, struct ubus_object *obj,
		    struct ubus_request_data *req, const char *methods,
		    struct blob_attr *msg);

int devices_on_off(struct ubus_context *ctx, struct ubus_object *obj,
		   struct ubus_request_data *req, const char *methods,
		   struct blob_attr *msg);

int devices_get(struct ubus_context *ctx, struct ubus_object *obj,
		struct ubus_request_data *req, const char *methods,
		struct blob_attr *msg);

#endif
