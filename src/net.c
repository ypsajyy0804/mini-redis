#include "net.h"
#include "resp.h"
#include <stdlib.h>
#include <sys/socket.h>  //通信端口相关
#include <netinet/in.h>  //bind, IPv4 结构体相关
#include <errno.h>  //全局错误码
#include <unistd.h> //close()
#include <fcntl.h>
#include <string.h>

static int set_nonblock(int fd) {
	int flag = fcntl(fd, F_GETFL);

	if(flag == -1) return -1;

	if(fcntl(fd, F_SETFL, flag | O_NONBLOCK) == -1) return -1;

	return 0;
}

int net_listen(int port) {
	//1.创建
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);

	if(sockfd == -1) {
		return -1;
	}

	if(set_nonblock(sockfd) == -1) {
		close(sockfd);
		return -1;
	}

	//2.设置
	int opt = 1;
	if(setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
		close(sockfd);
		return -1;
	}

	//3.绑定
	struct sockaddr_in addr = {0};

	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  //回环 ip 地址

	if(bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
		close(sockfd);
		return -1;
	}

	//4.监听
	if(listen(sockfd, 5) == -1) {
		close(sockfd);
		return -1;
	}

	return sockfd;
}

int net_accept(int listen_fd) {
	int connfd;

	//5.连接
	while(1) {
		connfd = accept(listen_fd, NULL, NULL);

		if(connfd == -1) {
			if(errno == EINTR) continue;
			return -1;
		}
		break;
	}

	if(set_nonblock(connfd) == -1) {
		close(connfd);
		return -1;
	}

	return connfd;
}

typedef struct Conn {
	int fd;
	char buf[8192];
	size_t len;  //从 fd 中读进 buf 的字节数
	//最近一次成功解析的命令占的字节数
	size_t cmd_len;
} Conn;

int conn_fd(const Conn *c) {
	return c->fd;
}

Conn *conn_new(int fd) {
	Conn *c = malloc(sizeof(Conn));
	if (c == NULL) return NULL;

	c->fd = fd;

	c->len = 0; //buf 中存在的字节

	c->cmd_len = 0;

	return c;
}

void conn_free(Conn *c) {
	close(c->fd);
	free(c);
}

//搬运工——从fd里搬运出命令，传给 resp_parse_cmd 进行 resp 解析
int conn_read_cmd(Conn *c, char **argv, int maxargs) {
	while(1) {
		int rc = resp_parse_cmd(c->buf, c->len, argv, maxargs);

		if(rc > 0) {
			c->len = 0;
			return rc;
		}

		if(rc == -1) return -1;

		/* 以下是 rc=-2，即 resp_parse_cmd 拿到的命令不完整的情况
		这通常是由于 read() 函数最多读取参数的限制，导致需要循环读取多次 */
		if(c->len == 8192) return -1;

		//往 buf 写数据，已经写了len个字节就往后接
		ssize_t n = read(c->fd, c->buf + c->len, 8192 - c->len); 

		if (n == -1) {
			if (errno == EINTR) continue; //被信号打断
			return 0; //连接已废,按对端下线处理
		}

		if (n == 0) return 0; //对端正常关闭

		c->len += (size_t)n;
	}
}

int conn_recv(Conn *c){
	if(c->len == 8192) return -2;

	while(1) {
		ssize_t n = read(c->fd, c->buf + c->len, 8192 - c->len);

		if(n == -1) {
			if(errno == EINTR) continue;
			if(errno == EAGAIN || errno == EWOULDBLOCK) return -2;
			return -1;
		}

		if(n == 0) return 0;

		if(n > 0) {
			c->len += (size_t)n;
			return (int)n;
		}
	}
}

int conn_next_cmd(Conn *c, char **argv, int maxargs) {
	size_t used = 0;
	int rc = resp_parse_cmd_len(c->buf, c->len, argv, maxargs, &used);

	if(rc > 0) {
		c->cmd_len = used;
		return rc;
	}

	if(rc == -1) return -1;

	//以下是 rc == -2 的情况
	if(c->len == 8192) return -1;
	return -2;
}

void conn_consume(Conn *c) {
	size_t remain = c->len - c->cmd_len;
	memmove(c->buf, c->buf + c->cmd_len, remain);
	c->len = remain;
	c->cmd_len = 0;
}
