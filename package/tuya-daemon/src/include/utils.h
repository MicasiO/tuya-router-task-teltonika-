#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/socket.h>


struct Arguments {
	char *dev_id;
	char *dev_secret;
	char *prod_id;
	bool is_daemon;
};

void die(const char *msg);

char *ip_to_str(const struct sockaddr *sa);

bool str_is_empty(const char *str);

void print_usage();

struct Arguments parse_arguments(int argc, char **argv);

#endif
