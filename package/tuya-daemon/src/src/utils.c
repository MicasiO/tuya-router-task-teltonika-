#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <string.h>
#include <getopt.h>
#include <sys/syslog.h>
#include <unistd.h>

void die(const char *msg)
{
	perror(msg);
	exit(EXIT_FAILURE);
}


bool str_is_empty(const char *str)
{
	if (str == NULL || str[0] == '\0') {
		return true;
	}

	for (int i = 0; str[i] != '\0'; i++) {
		if (!isspace((unsigned char)str[i])) {
			return false;
		}
	}
	return true;
}


char *ip_to_str(const struct sockaddr *sa)
{
	char *res = NULL;
	switch (sa->sa_family) {
	case AF_INET:
		res = calloc(INET_ADDRSTRLEN + 1, sizeof(char));
		if (res == NULL) {
			syslog(LOG_ERR,
			       "[ERROR] calloc call failed on ip_to_str: %s",
			       strerror(errno));
			return NULL;
		}

		inet_ntop(AF_INET, &(((struct sockaddr_in *)sa)->sin_addr), res,
			  INET_ADDRSTRLEN);
		res[INET_ADDRSTRLEN] = '\0';
		break;

	case AF_INET6:
		res = calloc(INET6_ADDRSTRLEN + 1, sizeof(char));
		if (res == NULL) {
			syslog(LOG_ERR,
			       "[ERROR] calloc call failed on ip_to_str: %s",
			       strerror(errno));
			return NULL;
		}
		inet_ntop(AF_INET6, &(((struct sockaddr_in6 *)sa)->sin6_addr),
			  res, INET6_ADDRSTRLEN);

		res[INET6_ADDRSTRLEN] = '\0';
		break;

	default:
		break;
	}

	return res;
}

struct Arguments parse_arguments(int argc, char **argv)
{
	struct Arguments arguments = {0};

	arguments.dev_id = NULL;
	arguments.dev_secret = NULL;
	arguments.prod_id = NULL;
	arguments.is_daemon = false;

	static struct option long_options[] = {
		{"device_id", required_argument, 0, 'd'},
		{"device_secret", required_argument, 0, 's'},
		{"product_id", required_argument, 0, 'p'},
		{"daemon", no_argument, 0, 'D'},
		{NULL, 0, NULL, 0}};

	int long_index = 0;

	int opt = 0;
	while ((opt = getopt_long(argc, argv, "d:s:p:D", long_options,
				  &long_index))
	       != -1) {

		switch (opt) {
		case 'd':
			arguments.dev_id = optarg;
			break;
		case 's':
			arguments.dev_secret = optarg;
			break;
		case 'p':
			arguments.prod_id = optarg;
			break;
		case 'D':
			arguments.is_daemon = true;
			break;
		default:
			print_usage();
			exit(EXIT_FAILURE);
		}
	}

	if (!arguments.dev_id || !arguments.prod_id || !arguments.dev_secret) {
		print_usage();
		exit(EXIT_FAILURE);
	}

	if (str_is_empty(arguments.dev_id) || str_is_empty(arguments.dev_secret)
	    || str_is_empty(arguments.prod_id)) {
		print_usage();
		exit(EXIT_FAILURE);
	}


	return arguments;
}

void print_usage()
{
	printf("Usage: tuya-cloud-daemon [OPTIONS]\n");
	printf("Options:\n");
	printf("\t -D, --daemon\t				Run as a daemon\n");
	printf("\t -d [ID], --device_id [ID]\t		provide device id\n");
	printf("\t -s [SECRET], --device_secret [SECRET]\t	provide device secret\n");
	printf("\t -p [ID], --product_id [ID]\t		provide product id\n");
}
