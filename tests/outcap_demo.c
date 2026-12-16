#include "redis.h"
#include <stdio.h>

int main() {
	Dict *d = dict_create();	
	int argc = 3;
	char *argv[3];

	argv[0] = "SET";
	argv[1] = "a";
	argv[2] = "1";

	int rtype;

	char out1[8];
	printf("%d %s\n", cmd_exec(d, argc, argv, out1, sizeof out1, &rtype), out1);

	char out2[3];
	printf("%d %s\n", cmd_exec(d, argc, argv, out2, sizeof out2, &rtype), out2);

	char out3[2];
	printf("%d %s\n", cmd_exec(d, argc, argv, out3, sizeof out3, &rtype), out3);

	dict_free(d);

	return 0;
}
