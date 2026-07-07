#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/syslog.h>
#include <time.h>
#include <unistd.h>
#include "daemon.h"
#include "messenger.h"
#include "system_data.h"
#include "tuya_error_code.h"
#include "tuyalink_core.h"
#include "utils.h"

#define LOGNAME "CLOUD DAEMON"
#define SEND_INTERVAL 5

volatile __sig_atomic_t running = 1;

void signal_handler()
{
	running = 0;
}

int main(int argc, char **argv)
{
	// signal setup
	struct sigaction act;
	bzero(&act, sizeof(act));

	act.sa_handler = signal_handler;

	if (sigaction(SIGINT, &act, NULL) == -1) {
		die("sigaction");
	}
	if (sigaction(SIGTERM, &act, NULL) == -1) {
		die("sigaction");
	}
	if (sigaction(SIGQUIT, &act, NULL) == -1) {
		die("sigaction");
	}


	struct Arguments arguments = parse_arguments(argc, argv);

	openlog(LOGNAME, LOG_PID, LOG_USER);
	if (arguments.is_daemon) {
		int ret = become_daemon(0);
		if (ret) {
			syslog(LOG_ERR, "[ERROR] Error becoming daemon");
			closelog();
			return EXIT_FAILURE;
		}
	}

	syslog(LOG_DEBUG, "[DEBUG] Starting cloud daemon");

	tuya_mqtt_context_t client;
	int init_ret = init_device(&arguments, &client);
	if (init_ret != 0) {
		char *exit_msg = calloc(72, sizeof(char));

		switch (init_ret) {
		case OPRT_LINK_CORE_MQTT_CONNECT_ERROR:
			strcpy(exit_msg,
			       "[ERROR] Failed to initiate connection (tuya_mqtt_connect)");
			break;
		case OPRT_COM_ERROR:
			strcpy(exit_msg,
			       "[ERROR] Failed to initiate connection (tuya_mqtt_init)");
			break;
		default:
			strcpy(exit_msg,
			       "[ERROR] Failed to initiate connection");
			break;
		}

		syslog(LOG_ERR, "%s (error code: %d)", exit_msg, init_ret);
		fprintf(stderr, "%s (error code: %d)\n", exit_msg, init_ret);

		free(exit_msg);

		closelog();
		tuya_mqtt_disconnect(&client);
		tuya_mqtt_deinit(&client);
		return EXIT_FAILURE;
	}

	time_t last_sent = 0;

	while (running) {
		tuya_mqtt_loop(&client);

		time_t current_time = time(NULL);

		if (current_time - last_sent >= SEND_INTERVAL) {
			syslog(LOG_INFO,
			       "[INFO] Sending system information to cloud");

			float cpu = get_cpu_usage();
			struct SysStats *sys_stats = get_sys_stats();

			struct NetStats *net_stats = get_net_stats();

			send_report(&client, net_stats, sys_stats, cpu,
				    arguments.dev_id);

			free_net_stats(net_stats);
			free_sys_stats(sys_stats);

			last_sent = current_time;
		}
	}

	tuya_mqtt_disconnect(&client);
	tuya_mqtt_deinit(&client);

	closelog();

	return EXIT_SUCCESS;
}
