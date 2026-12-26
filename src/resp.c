#include "resp.h"
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <limits.h>

static int write_all(int fd, const char *p, size_t n) {
	while(n > 0) {
		ssize_t sent = write(fd, p, n);

		if(sent == -1) {
			if(errno == EINTR) continue;

			return -1;
		}

		if(sent == 0) return -1;

		p += sent;
		n -= (size_t)sent;
	}

	return 0;
}

static const char *last_error = "";

int resp_write(int fd, int type, const char *text){
	if(type == R_SIMPLE) {
		if(write_all(fd, "+", 1) != 0) return -1;
		if(write_all(fd, text, strlen(text)) != 0) return -1;
		if(write_all(fd, "\r\n", 2) != 0) return -1;
		return 0;
	}

	if(type == R_BULK) {
		char header[64];

		int len = snprintf(header, sizeof header, "$%zu\r\n", strlen(text));
		if((size_t)len >= sizeof header) return -1;

		if(write_all(fd, header, (size_t)len) != 0) return -1;
		if(write_all(fd, text, strlen(text)) != 0) return -1;
		if(write_all(fd, "\r\n", 2) != 0) return -1;
		return 0;
	}

	if(type == R_INT) {
		if(write_all(fd, ":", 1) != 0) return -1;
		if(write_all(fd, text, strlen(text)) != 0) return -1;
		if(write_all(fd, "\r\n", 2) != 0) return -1;
		return 0;
	}

	if(type == R_NIL) {
		if(write_all(fd, "$-1\r\n", 5) != 0) return -1;
		return 0;
	}

	if(type == R_ERROR) {
		if(write_all(fd, "-", 1) != 0) return -1;
		if(write_all(fd, text, strlen(text)) != 0) return -1;
		if(write_all(fd, "\r\n", 2) != 0) return -1;
		return 0;
	}

	return -1;
}

const char *resp_error(void){
        return last_error;
}

int resp_parse_cmd_len(char *buf, size_t len, char **argv, int maxargs, size_t *used){
	size_t pos = 0;  // 放在 buf 上的游标
	int n = 0;  // 命令中的参数个数

	last_error = "";

	// 1.缓冲区为空
	if(len == 0) return -2;

	// 2.检查数组标记*
	if(buf[pos] != '*') {
		last_error = "ERR Protocol error: expected '*'";
		return -1;
	}

	pos = 1;

	// 3. 解析数组元素数量
	int digits = 0; // 用于标识进入几次循环/命令中参数数量的位数

	while(pos < len && buf[pos] >= '0' && buf[pos] <= '9') {
		int digit = buf[pos] - '0';

		//判断超出整型范围标准写法
		if(n > (INT_MAX - digit) / 10) {
			last_error = "ERR Protocol error: invalid multibulk length";
			return -1;
		}

		n = n * 10 + digit;
		digits++;
		pos++;
	}

	if(pos == len) return -2; //'*'后面全是数字的情况

	//'*'后面没有数字的情况&&出现非目标字符(除数字、CRLF 外的字符)的情况
	if(digits == 0 || buf[pos] != '\r') {
		last_error = "ERR Protocol error: invalid multibulk length";
		return -1;
	}

	// 4.检查数组头的 CRLF
	if(pos + 1 == len) return -2;

	if(buf[pos + 1] != '\n') {
		last_error = "ERR Protocol error: expected CRLF";
		return -1;
	}

	pos += 2;

	// 5.检查参数数量
	if(n == 0 || n > maxargs) {
		last_error = "ERR Protocol error: invalid multibulk length";
		return -1;
	}

	size_t cut[32]; //用于记录需要改成 \0 的位置
	// 6.逐个解析 Bulk String
	for(int i = 0; i < n; i++) {
		
		// 6.1 检查是否还有数据
		if(pos == len) return -2;

		// 6.2 检查 $
		if(buf[pos] != '$') {
			last_error = "ERR Protocol error: expected '$'";
			return -1;
		}

		pos++;

		// 6.3 解析 Bluk String 长度
		size_t k = 0;
		digits = 0;

		while(pos < len && buf[pos] >= '0' && buf[pos] <= '9') {
			int digit = buf[pos] - '0';
			
			if((int)k > (2048 - digit) / 10) {
				last_error = "ERR Protocol error: invalid bulk length";
				return -1;
			}

			k = k * 10 + (size_t)digit;
			digits++;
			pos++;
		}

		if(pos == len) return -2;

		if(digits == 0 || buf[pos] != '\r') {
			last_error = "ERR Protocol error: invalid bulk length";
			return -1;
		}

		// 6.4 检查长度头的 CRLF
		if(pos + 1 == len) return -2;

		if(buf[pos + 1] != '\n') {
			last_error = "ERR Protocol error: expected CRLF";
			return -1;
		}

		pos += 2;

		// 6.5 检查内容和结尾 CRLF 是否完整
		if(len - pos < k + 2) return -2;

		// 6.6 检查内容后面的 CRLF
		if(buf[pos + k] != '\r' || buf[pos + k + 1] != '\n') {
			last_error = "ERR Protocol error: expected CRLF";
			return -1;
		}

		// 6.7 就地切词
		argv[i] = buf + pos;
		cut[i] = pos + k;

		pos += k + 2;
	}

	for (int i = 0; i < n; i++) {
		buf[cut[i]] = '\0';
	}

	if(used != NULL) *used = pos;

	// 7.全部解析成功
	return n;
}

int resp_parse_cmd(char *buf, size_t len, char **argv, int maxargs) {
	size_t used;
	return resp_parse_cmd_len(buf, len, argv, maxargs, &used);
}
