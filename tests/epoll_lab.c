#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>

int main() {
	int fds[2];
	char buf[8];

	if(pipe(fds) == -1) {
		perror("pipe");
		return 1;
	}

	//获取当前文件状态标志
	int flags = fcntl(fds[0], F_GETFL);

	//设置为非阻塞
	if(flags == -1 || fcntl(fds[0], F_SETFL, flags | O_NONBLOCK) == -1) {
		perror("fcntl");
		return 1;
	}

	//1.创建 epoll 实例，类型为文件描述符
	int ep = epoll_create1(0);

	if(ep == -1) {
		perror("epoll_createl");
		return -1;
	}

	//2.注册fds[0]/登记监听 socket
	struct epoll_event ev = {0};
	ev.events = EPOLLIN;
	ev.data.fd = fds[0];
	int rc = epoll_ctl(ep, EPOLL_CTL_ADD, fds[0], &ev);

	if(rc == -1) {
		perror("epoll_ctl");
		return 1;
	}

	errno = 0;
	ssize_t n = read(fds[0], buf, 8);

	printf("read empty: %zd errno=%d EAGAIN=%d\n", n, errno, EAGAIN);

	//往管道里写字节
	write(fds[1], "abc", 3);

	//epoll_wait 输出缓冲区，单次最多接收 4 个就绪事件
	struct epoll_event out[4];

	//本次就绪的事件数量
	int k = epoll_wait(ep, out, 4, 1000);

	/* 第一个就绪事件 out[0] 是否包含可读事件（EPOLLIN）
	内核带回的 data.fd 是否等于你预期的 fds[0] */
	printf("epoll_wait: %d event=%d fd_match=%d\n", k, (out[0].events & EPOLLIN) !=0, out[0].data.fd == fds[0]);

	n = read(fds[0], buf, 8);
	printf("read: %zd %.*s\n", n, (int)n, buf);

	write(fds[1], "de", 2);

	k = epoll_wait(ep, out, 3, 1000);
	printf("epoll_wait 2: %d event=%d\n", k, (out[0].events & EPOLLIN) != 0);

	n = read(fds[0], buf, 8);
	printf("read 2: %zd %.*s\n", n, (int)n, buf);

	close(fds[1]);

	k = epoll_wait(ep, out, 3, 1000);
	printf("epoll_wait 3: %d event=%d hup=%d\n", k, (out[0].events & EPOLLIN) != 0, (out[0].events & EPOLLHUP) != 0);

	n = read(fds[0], buf, 8);
	printf("read 3: %zd\n", n);

	printf("epoll_ctl del: %d\n", epoll_ctl(ep, EPOLL_CTL_DEL, fds[0], NULL));

	close(fds[0]);
	close(ep);

	return 0;
}
