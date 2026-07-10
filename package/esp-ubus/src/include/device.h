#ifndef DEVICE_H
#define DEVICE_H

#include <libserialport.h>


struct DeviceList {
	int size;
	struct Device *items;
};

struct Device {
	struct sp_port *port;
	int vendor_id;
	int product_id;
};


struct DeviceList *get_devices();

char *get_device_json(struct Device *device);

enum ubus_msg_status init_port_read_write(struct DeviceList *devices,
					  struct sp_port **port,
					  const char *name);

void free_devices(struct DeviceList *devices);


#endif
