#include "redis.h"
#include <stdio.h>
#include <string.h>

static int checks = 0, failed = 0;

void check(Dict* d, char *out, size_t outcap, int argc, char **argv, const int want_num, const char *want_str) {
	int result = cmd_exec(d, argc, argv, out, outcap);
	
	if(want_num == 4 && result == 4) {
		checks++;
		return;
	}

	if(want_num != 4 && result == want_num && strcmp(out, want_str) == 0) {
		checks++;
		return;
	}

	if(result != want_num) {
		for(int i = 0; i < argc; i++) printf("%s ", argv[i]);

		printf("期望返回值 %d, 实际返回值 %d, 返回值不正确\n", want_num, result);
	}

	if(want_num != 4 && strcmp(out, want_str) != 0) {
		for(int i = 0; i < argc; i++) printf("%s ", argv[i]);
	
		printf("期望返回内容 %s, 实际返回内容 %s, 返回内容不正确\n", want_str, out);
	}

	failed++;
}

int main() {
	Dict *d = dict_create();
	char out[128];

	int want_num;
	char want_str[128];

	int argc1 = 3;	
	char *argv1[16] = {"SET", "a", "1"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "OK");
	check(d, out, sizeof out, argc1, argv1, want_num, want_str);

	int argc2 = 3;
	char *argv2[16] = {"SET", "a", "2"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "OK");
	check(d, out, sizeof out, argc2, argv2, want_num, want_str);

	int argc3 = 2;
	char *argv3[16] = {"SET", "a"};
	want_num = CMD_ERR_ARGS;
	snprintf(want_str, sizeof want_str, "ERR wrong number of arguments for 'set' command");
	check(d, out, sizeof out, argc3, argv3, want_num, want_str);

	int argc4 = 2;
	char *argv4[16] = {"GET", "a"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "2");
	check(d, out, sizeof out, argc4, argv4, want_num, want_str);

	int argc5 = 2;
	char *argv5[16] = {"GET", "b"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "(nil)");
	check(d, out, sizeof out, argc5, argv5, want_num, want_str);

	int argc6 = 1;
	char *argv6[16] = {"GET"};
	want_num = CMD_ERR_ARGS;
	snprintf(want_str, sizeof want_str, "ERR wrong number of arguments for 'get' command");
	check(d, out, sizeof out, argc6, argv6, want_num, want_str);

        int argc10 = 2;
        char *argv10[16] = {"EXISTS","a"};
        want_num = CMD_OK;
        snprintf(want_str, sizeof want_str, "1");
        check(d, out, sizeof out, argc10, argv10, want_num, want_str);

	int argc7 = 2;
	char *argv7[16] = {"DEL", "a"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "1");
	check(d, out, sizeof out, argc7, argv7, want_num, want_str);

	int argc8 = 2;
	char *argv8[16] = {"DEL", "b"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "0");
	check(d, out, sizeof out, argc8, argv8, want_num, want_str);

	int argc9 = 1;
	char *argv9[16] = {"DEL"};
	want_num = CMD_ERR_ARGS;
	snprintf(want_str, sizeof want_str, "ERR wrong number of arguments for 'del' command");
	check(d, out, sizeof out, argc9, argv9, want_num, want_str);

	int argc11 = 2;
	char *argv11[16] = {"EXISTS", "a"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "0");
	check(d, out, sizeof out, argc11, argv11, want_num, want_str);

	int argc12 = 1;
	char *argv12[16] = {"EXISTS"};
	want_num = CMD_ERR_ARGS;
	snprintf(want_str, sizeof want_str, "ERR wrong number of arguments for 'exists' command");
	check(d, out, sizeof out, argc12, argv12, want_num, want_str);

	int argc13 = 1;
	char *argv13[16] = {"FOO"};
	want_num = CMD_ERR_UNKNOWN;
	snprintf(want_str, sizeof want_str, "ERR unknown command 'FOO'");
	check(d, out, sizeof out, argc13, argv13, want_num, want_str);

	int argc14 = 3;
	char *argv14[16] = {"FOO", "a", "b"};
	want_num = CMD_ERR_UNKNOWN;
	snprintf(want_str, sizeof want_str, "ERR unknown command 'FOO'");
	check(d, out, sizeof out, argc14, argv14, want_num, want_str);

	int argc15 = 3;
	char *argv15[16] = {"set", "a", "3"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "OK");
	check(d, out, sizeof out, argc15, argv15, want_num, want_str);


	int argc16 = 3;
	char *argv16[16] = {"SeT", "a", "4"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "OK");
	check(d, out, sizeof out, argc16, argv16, want_num, want_str);

	char argc17 = 2;
	char *argv17[16] = {"get", "a"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "4");
	check(d, out, sizeof out, argc17, argv17, want_num, want_str);

	char out2[3];
	int argc18 = 3;
	char *argv18[16] = {"SET", "a", "5"};
	want_num = CMD_OK;
	snprintf(want_str, sizeof want_str, "OK");
	check(d, out2, sizeof out2, argc18, argv18, want_num, want_str);

	char out3[2];
	int argc19 = 3;
	char *argv19[16] = {"SET", "a", "6"};
	want_num = CMD_ERR_OUTFULL;
	snprintf(want_str, sizeof want_str, "无");
	check(d, out3, sizeof out3, argc19, argv19, want_num, want_str);


	printf("%d checks, %d failed\n", checks, failed);


	dict_free(d);

	return failed;
}
