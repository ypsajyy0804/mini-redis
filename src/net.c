#include "net.h"
#include <sys/socket.h>  //通信端口相关
#include <netinet/in.h>  //bind, IPv4 结构体相关
#include <errno.h>  //全局错误码
#include <unistd.h> //close()

int net_listen(int port) {
	//1.创建
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);

	if(sockfd == -1) {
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

	//连接
	while(1) {
		connfd = accept(listen_fd, NULL, NULL);

		if(connfd == -1) {
			if(errno == EINTR) continue;
			return -1;
		}
		break;
	}
	return connfd;
}
