#include "net.h"
#include <stdio.h>
#include <sys/socket.h> //socket()、setsockopt、bind()、listen()、accept()
#include <netinet/in.h> //sockaddr_in、INADDR_LOOPBACK、htons()
#include <unistd.h> //POSIX 系统调用接口：read()、write()、close()
#include <errno.h> //全局错误码
#include <signal.h>

int main() {
	// 忽略 SIGPIPE：预防在正要 write 回写客户端时断联
	if(signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
		perror("signal");
		return 1;
	}

	int sockfd = net_listen(6380);

	if(sockfd == -1) {
		perror("net_listen");
		return 1;
	}

	int connfd = net_accept(sockfd);

	if(connfd == -1) {
		perror("net_accept");
		return 1;
	}

	// 6.循环读取客户端数据，再原样写回
	char buf[1024];

	while(1) {
		ssize_t n = read(connfd, buf, sizeof(buf));

		if(n > 0) {
			ssize_t sent = 0;

			while(sent < n) {
				ssize_t w = write(connfd, buf + sent, n - sent);

				if(w > 0) {
					sent += w;
				} else if(w == -1 && errno == EINTR) continue;
				else {
					if(errno == EPIPE) {
						fprintf(stderr, "客户端已断开，写回失败 (EPIPE)\n");
					}else{
						perror("write");
					}
					close(connfd);
					close(sockfd);
					return 1;
				}
			}
		}else if(n == 0) {
			close(connfd);
			break;
		}else {
			if(errno == EINTR) continue;

			perror("read");
			close(connfd);
			close(sockfd);
			return 1;
		}
	}

	close(sockfd);
	return 0;
}
