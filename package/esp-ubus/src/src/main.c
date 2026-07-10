#include <libserialport.h>
#include <libubox/blob.h>
#include <libubox/blobmsg.h>
#include <libubox/uloop.h>
#include <libubox/utils.h>
#include <stdio.h>
#include <stdlib.h>
#include <libubus.h>
#include <libubox/blobmsg_json.h>
#include <sys/types.h>
#include <sys/syslog.h>
#include <signal.h>

#include "types.h"

#define LOGNAME "ESP UBUS"

int main(void)
{
	openlog(LOGNAME, LOG_PID, LOG_USER);

	uloop_init();
	struct ubus_context *ctx = ubus_connect(NULL);
	if (ctx == NULL) {
		fprintf(stderr, "Failed to connect to ubus\n");
		return EXIT_FAILURE;
	}

	ubus_add_uloop(ctx);

	ubus_add_object(ctx, &devices_object);

	// routes sigquit to sigint, since ubus library already handles sigint
	struct sigaction act;
	if (sigaction(SIGINT, NULL, &act) == -1) {
		perror("Failed to get SIGINT");
		ubus_free(ctx);
		return EXIT_FAILURE;
	}

	if (sigaction(SIGQUIT, &act, NULL) == -1) {
		perror("Failed to route SIGQUIT");
		ubus_free(ctx);
		return EXIT_FAILURE;
	}

	uloop_run();

	ubus_free(ctx);
	uloop_done();

	syslog(LOG_INFO, "[INFO] Exiting esp-ubus...");
	closelog();

	return EXIT_SUCCESS;
}
