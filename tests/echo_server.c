#include <stdio.h>
#include <sys/socket.h> //socket()、setsockopt、bind()、listen()、accept()
#include <netinet/in.h> //sockaddr_in、INADDR_LOOPBACK、htons()
#include <unistd.h> //
#include <errno.h> //全局错误码
#include <signal.h>

int main() {
	// 忽略 SIGPIPE：预防在正要 write 回写客户端时断联
	if(signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
		perror("signal");
		return 1;
	}

	// 1.创建 TCP socket，获得文件描述符 sockfd
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);  //参数分别为地址族，通信方式，具体协议

	if(sockfd == -1) {
		perror("socket");
		return 1;
	}

	// 2.设置SO_REUSEADDR: 地址复用，允许地址在满足条件时快速重新绑定，重启时不用担心端口被之前的连接状态影响
	int opt = 1;  //表示开启

	//SOL_SOCKET: 表示设置的是 socket 层级的选项
	if(setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
		close(sockfd);
		perror("setsockopt");
		return 1;
	}

	// 3.邦 IP 与端口
	struct sockaddr_in addr = {0}; //创建专门用来描述 IPV4 地址的结构体

	addr.sin_family = AF_INET; //地址类型 IPv4
	addr.sin_port = htons(6380); //16 位端口号
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); //32 位 IP 地址

	//对 addr(IPv4 专用地址结构) 强制类型转换成 struct sockaddr *(通用地址结构)
	if(bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
		close(sockfd);
		perror("bind");
		return 1;
	}

	// 4.让 socket 开始监听客户端连接
	// 第二个参数 5 是 backlog，表示内核等待服务器接受的连接请求队列长度提示值
	if(listen(sockfd, 5) == -1) {
		close(sockfd);
		perror("listen");
		return 1;
	}

	// 5.接受一个客户端连接
	int connfd;

	while (1) {
		connfd = accept(sockfd, NULL, NULL);

		if(connfd >= 0) break;

		// EINTR: 系统调用在阻塞等待时，被信号（Signal）打断了；errno: 全局错误码
		if (errno == EINTR) continue;

		perror("accept");
		close(sockfd);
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
