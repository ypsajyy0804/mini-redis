#include "redis.h"
#include <stdio.h>

int main() {
	Dict *d = dict_create();	
	int argc = 3;
	char *argv[3];
	argv[0] = "SET";
	argv[1] = "a";
	argv[2] = "1";

	char out1[8];
	printf("%d %s\n", cmd_exec(d, argc, argv, out1, sizeof out1), out1);

	char out2[3];
	printf("%d %s\n", cmd_exec(d, argc, argv, out2, sizeof out2), out2);

	char out3[2];
	printf("%d %s\n", cmd_exec(d, argc, argv, out3, sizeof out3), out3);

	dict_free(d);

	return 0;
}
