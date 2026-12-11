#include "resp.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int checks = 0, failed = 0;

static void print_escaped(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\r')      printf("\\r");
        else if (c == '\n') printf("\\n");
        else if (c == '\0') printf("\\0");
        else if (c == '\t') printf("\\t");
        else if (c == '\\') printf("\\\\");
        else if (c >= 32 && c < 127) printf("%c", c);
        else                printf("\\x%02x", c);
    }
}

typedef struct {
	const char *input;
	int want;
	const char *err;
	const char *argv[4];
} ParseCase;

void check_parse(ParseCase *cases) {
	char buf[128];
	char *argv[4] = {0};

	size_t len = strlen(cases->input);

	memcpy(buf, cases->input, len + 1);

	int result = resp_parse_cmd(buf, len, argv, 4);

	if(cases->want == -2 && result == -2) {
		checks++;

		return;
	}

	int str_eq = 1;
	if(result == cases->want && cases->want > 0){
	for(int i = 0; i < cases->want; i++) {
			const char *a = argv[i];
			const char *b = cases->argv[i];

			if(a == NULL || b == NULL || strcmp(a, b) != 0) {
				str_eq = 0;
				break;
			}
		}
	}else {
		if(cases->want != -2 && strcmp(cases->err, resp_error()) != 0) str_eq = 0;
	}

	if(cases->want != -2 && cases->want == result && str_eq == 1) {
		checks++;
		return;
	}

	failed++;
}

void check_write(int type, char *text, char *want_str) {
	char buf[1024];
        int fds[2];

        if(pipe(fds) == -1) {
                perror("pipe");
                return;
        }

	if(resp_write(fds[1], type, text) != 0) {
		failed++;
		perror("resp_write");
		close(fds[0]);
		close(fds[1]);
		return;
	}

	ssize_t n = read(fds[0], buf, 64);

	if(n == -1) {
		failed++;
		perror("read");
	}
	else if(n == (ssize_t)strlen(want_str) && memcmp(buf, want_str, strlen(want_str)) == 0) checks++;
	else {
		failed++;
		printf("服务器发送的 resp 与预期 resp 不一致\n预期：\n");
		print_escaped(want_str, strlen(want_str));
		printf("\n实际：\n");
		print_escaped(buf, (size_t)n);
		printf("\n");
	}

	close(fds[0]);
	close(fds[1]);
}

int main() {
	ParseCase cases = {0};

	char *buf[14];
	buf[0] = "*3\r\n$3\r\nSET\r\n$1\r\na\r\n$1\r\n1\r\n";
	buf[1] = "*1\r\n$3\r\nFOO\r\n";
	buf[2] = "*3\r\n$3\r\nSET\r\n$1\r\na\r\n";
	buf[3] = "*";
	buf[4] = "*3\r";
	buf[5] = "HELLO\r\n";
	buf[6] = "*abc\r\n";
	buf[7] = "*0\r\n";
	buf[8] = "*33\r\n";
	buf[9] = "*1\r\nSET\r\n";
	buf[10] = "*1\r\n$abc\r\n";
	buf[11] = "*1\r\n$2049\r\n";
	buf[12] = "*1\r\n$3\r\nabcXY";
	buf[13] = "*1\r\n$3\r\nab";

	int num[14];
	num[0] = 3;
	num[1] = 1;
	num[2] = -2;
	num[3] = -2;
	num[4] = -2;
	num[5] = -1;
	num[6] = -1;
	num[7] = -1;
	num[8] = -1;
	num[9] = -1;
	num[10] = -1;
	num[11] = -1;
	num[12] = -1;
	num[13] = -2;

	char *error[14];
	error[0] = NULL;
	error[1] = NULL;
	error[2] = NULL;
	error[3] = NULL;
	error[4] = NULL;
	error[5] = "ERR Protocol error: expected '*'";
	error[6] = "ERR Protocol error: invalid multibulk length";
	error[7] = "ERR Protocol error: invalid multibulk length";
	error[8] = "ERR Protocol error: invalid multibulk length";
	error[9] = "ERR Protocol error: expected '$'";
	error[10] = "ERR Protocol error: invalid bulk length";
	error[11] = "ERR Protocol error: invalid bulk length";
	error[12] = "ERR Protocol error: expected CRLF";
	error[13] = NULL;

	char *arg_table[14][4] = {
		{"SET", "a", "1", NULL},
		{"FOO", NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},		
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL},
		{NULL, NULL, NULL, NULL}
	};

	for(int i = 0; i < 14; i++) {
		cases.input = buf[i];

		cases.want = num[i];

		cases.err = error[i];

		for(int j = 0; j < 4; j++) {
			cases.argv[j] = (char *)arg_table[i][j];
		}

		check_parse(&cases);
	}

	int type[6];
	type[0] = R_SIMPLE;
	type[1] = R_BULK;
	type[2] = R_BULK;
	type[3] = R_INT;
	type[4] = R_NIL;
	type[5] = R_ERROR;

	char *text[6];
	text[0] = "OK";
	text[1] = "abc";
	text[2] = "";
	text[3] = "1";
	text[4] = NULL;
	text[5] = "ERR unknown command 'FOO'";

	char *want_str[6];
	want_str[0] = "+OK\r\n";
	want_str[1] = "$3\r\nabc\r\n";
	want_str[2] = "$0\r\n\r\n";
	want_str[3] = ":1\r\n";
	want_str[4] = "$-1\r\n";
	want_str[5] = "-ERR unknown command 'FOO'\r\n";

	for(int i = 0; i < 6; i++) {
		check_write(type[i], text[i], want_str[i]);
	}

	printf("%d checks, %d failed\n", checks, failed);

}
