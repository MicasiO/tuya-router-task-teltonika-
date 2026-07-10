#include "device.h"
#include <libserialport.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>
#include <ubusmsg.h>
#include "utils.h"

struct DeviceList *get_devices()
{
	struct DeviceList *devices = calloc(1, sizeof(struct DeviceList));
	if (devices == NULL) {
		syslog(LOG_ERR, "[ERROR] calloc failed on get_devices");
		return NULL;
	}

	struct sp_port **port_list = NULL;
	enum sp_return result = sp_list_ports(&port_list);

	if (result != SP_OK) {
		syslog(LOG_ERR,
		       "[ERROR] sp_list_ports failed on get_devices\n");
		free(devices);
		return NULL;
	}

	int size = 0;
	for (int i = 0; port_list[i] != NULL; i++) {
		int test_vendor_id;
		int test_product_id;
		sp_get_port_usb_vid_pid(port_list[i], &test_vendor_id,
					&test_product_id);
		if (is_esp_device(test_vendor_id, test_product_id)) {
			size += 1;
		}
	}

	devices->size = size;

	if (size == 0) {
		sp_free_port_list(port_list);
		return devices;
	}

	devices->items = calloc(size, sizeof(struct Device));

	int item_idx = 0;
	for (int i = 0; port_list[i] != NULL; i++) {
		int test_vendor_id;
		int test_product_id;
		sp_get_port_usb_vid_pid(port_list[i], &test_vendor_id,
					&test_product_id);

		if (is_esp_device(test_vendor_id, test_product_id)) {
			sp_copy_port(port_list[i],
				     &(devices->items[item_idx].port));

			sp_get_port_usb_vid_pid(
				port_list[i],
				&(devices->items[item_idx].vendor_id),
				&(devices->items[item_idx].product_id));

			item_idx += 1;
		}
	}

	sp_free_port_list(port_list);

	syslog(LOG_DEBUG, "[DEBUG] Successfully retrieved serial ports\n");
	return devices;
}


char *get_device_json(struct Device *device)
{

	if (device == NULL) {
		return NULL;
	}

	struct blob_buf buf = {0};
	blobmsg_buf_init(&buf);

	char vendor_id_hex[5];
	char product_id_hex[5];


	snprintf(vendor_id_hex, 5, "%04x", device->vendor_id);
	snprintf(product_id_hex, 5, "%04x", device->product_id);

	blobmsg_add_string(&buf, "port", sp_get_port_name(device->port));
	blobmsg_add_string(&buf, "vendor_id", vendor_id_hex);
	blobmsg_add_string(&buf, "product_id", product_id_hex);

	char *res = blobmsg_format_json(buf.head, true);

	blob_buf_free(&buf);

	return res;
}


enum ubus_msg_status init_port_read_write(struct DeviceList *devices,
					  struct sp_port **port,
					  const char *name)
{
	for (int i = 0; i < devices->size; i++) {
		if (strcmp(name, sp_get_port_name(devices->items[i].port))
		    == 0) {
			*port = devices->items[i].port;
			break;
		}
	}

	if (!(*port)) {
		syslog(LOG_DEBUG,
		       "[DEBUG] could not find port by name (invalid argument)\n");
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	if (sp_open(*port, SP_MODE_READ_WRITE) != SP_OK) {
		syslog(LOG_ERR,
		       "[ERROR] sp_open failed on init_port_read_write \n");
		return UBUS_STATUS_CONNECTION_FAILED;
	}

	sp_set_baudrate(*port, 9600);
	sp_set_bits(*port, 8);
	sp_set_parity(*port, SP_PARITY_NONE);
	sp_set_stopbits(*port, 1);
	sp_set_flowcontrol(*port, SP_FLOWCONTROL_NONE);

	syslog(LOG_DEBUG,
	       "[DEBUG] Successfully found and opened port for r/w: %s\n",
	       name);
	return UBUS_STATUS_OK;
}


void free_devices(struct DeviceList *devices)
{
	if (devices == NULL)
		return;

	for (int i = 0; i < devices->size; i++) {
		sp_close(devices->items[i].port);
		sp_free_port(devices->items[i].port);
	}

	if (devices->items != NULL) {
		free(devices->items);
		devices->items = NULL;
	}

	if (devices != NULL) {
		free(devices);
		devices = NULL;
	}
}
