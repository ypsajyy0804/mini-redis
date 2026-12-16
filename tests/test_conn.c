#include "net.h"
#include "resp.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define CHECK(cond)\
	do{\
		checks++;\
		if(!(cond)) {\
			printf("%s:%d 失败: %s\n", __FILE__, __LINE__, #cond);\
			failed++;\
		}\
	}while(0)

static int checks = 0, failed = 0;

int main() {
	int fds[2];

	//一次连接
	if(pipe(fds) == -1) {
		failed++;
		printf("%d checks, %d failed\n", checks, failed);
		return 0;
	}

	char buf1[1024] = "*3\r\n$3\r\nSET\r\n$1\r\na\r\n$1\r\n1\r\n";
	write(fds[1], buf1, 27);
	close(fds[1]);
	Conn *c1 = conn_new(fds[0]);
	CHECK(c1 != NULL);

	char *argv1[4];

	CHECK(conn_read_cmd(c1, argv1, 4) == 3);

	CHECK(strcmp(argv1[0], "SET") == 0 && strcmp(argv1[1], "a") == 0 && strcmp(argv1[2], "1") == 0);

	CHECK(conn_read_cmd(c1, argv1, 4) == 0);

	conn_free(c1);

	//二次连接
	if(pipe(fds) == -1) {
		failed++;
		printf("%d checks, %d failed", checks, failed);
		return 0;
	}

	close(fds[1]);
	Conn *c2 = conn_new(fds[0]);

	char *argv2[4];

	CHECK(conn_read_cmd(c2, argv2, 4) == 0);

	conn_free(c2);

	//三次连接
	if(pipe(fds) == -1) {
		failed++;
		printf("%d checks, %d failed", checks, failed);
		return 0;
	}

	char buf2[1024] = "HELLO\r\n";
	write(fds[1], buf2, 7);
	close(fds[1]);
	Conn *c3 = conn_new(fds[0]);

	char *argv3[4];

	CHECK(conn_read_cmd(c3, argv3, 4) == -1 && strcmp(resp_error(), "ERR Protocol error: expected '*'") == 0);

	conn_free(c3);

	//四次连接
	if(pipe(fds) == -1) {
                failed++;
                printf("%d checks, %d failed", checks, failed);
                return 0;
        }

	char buf3[8192] = {0};
	size_t p = 0;

	/* 拼一个 8192 个字节的命令 */
	memcpy(buf3 + p, "*4\r\n", 4);
	p += 4;
	
	for (int i = 0; i < 3; i++) {
		memcpy(buf3 + p, "$2048\r\n", 7);
		p += 7;
		for (int j = 0; j < 2048; j++) buf3[p++] = 'a';
		memcpy(buf3 + p, "\r\n", 2);
		p += 2;
	}

	memcpy(buf3 + p, "$2048\r\n", 7);
	p += 7;
	for (int j = 0; j < 2010; j++) buf3[p++] = 'a';

	//把这 8192 个字符全部写进管道
	size_t sent = 0;
	while (sent < p) {
		ssize_t w = write(fds[1], buf3 + sent, p - sent);
		if (w <= 0) { perror("write"); break; }
		sent += (size_t)w;
	}
	close(fds[1]);

	Conn *c4 = conn_new(fds[0]);

	char *argv4[4];

	CHECK(conn_read_cmd(c4, argv4, 4) == -1 && strcmp(resp_error(), "\0") == 0);

	conn_free(c4);

	printf("%d checks, %d failed\n", checks, failed);
	return 0;
}
