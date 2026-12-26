#include "redis.h"
#include "net.h"
#include "resp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <errno.h>

int run_server(int port) {
	Dict *d = dict_create();
	if(d == NULL) {
		perror("dict_create");
		return 1;
	}

	int sockfd = net_listen(port);

	if(sockfd == -1) {
		perror("net_listen");
		return 1;
	}

	fprintf(stderr, "listening on %d\n", port);

	int epfd = epoll_create1(0);

	if(epfd == -1) {
		perror("epoll_create1");
		close(sockfd);
		dict_free(d);
		return 1;
	}

	struct epoll_event ev = {0};
	ev.events = EPOLLIN;
	ev.data.ptr = NULL;

	if(epoll_ctl(epfd, EPOLL_CTL_ADD, sockfd, &ev) == -1) {
		perror("epoll_ctl");
		close(epfd);
		close(sockfd);
		dict_free(d);
		return 1;
	}

	//记录事件的数组
	struct epoll_event events[64];

	while(1) {
		int n = epoll_wait(epfd, events, 64, -1);

		if(n == -1) {
			if(errno == EINTR) continue;
			perror("epoll_wait");
			close(epfd);
			close(sockfd);
			dict_free(d);
			return 1;
		}

		for (int i = 0; i < n; i++) {
			//监听事件
			if(events[i].data.ptr == NULL) {
				while(1) {
					int connfd = net_accept(sockfd);

					if(connfd == -1) {
						if(errno == EAGAIN || errno == EWOULDBLOCK) break;
						perror("net_accept");
						break;
					}

					Conn *c = conn_new(connfd);

					if(c == NULL) {
						perror("conn_new");
						close(connfd);
						continue;
					}

					struct epoll_event cev = {0};
					cev.events = EPOLLIN;
					cev.data.ptr = c;

					if(epoll_ctl(epfd, EPOLL_CTL_ADD, connfd, &cev) == -1) {
						perror("epoll_ctl");
						conn_free(c);
						continue;
					}
				}
			}

			//连接事件
			else {
				 Conn *c = events[i].data.ptr;
				 int fd = conn_fd(c);

				 int r = conn_recv(c);

				 if(r == -1 || r == 0) {
				 	conn_free(c);
					continue;
				 }

				 if(r == -2) continue;

				 if(r > 0) {
				 	int closed = 0;
					char *args[32];

					while(1) {
						int argc = conn_next_cmd(c, args, 32);
						if(argc == -2) break;
						if (argc == -1) {
							const char *msg = resp_error();
							if (msg[0] == '\0') resp_write(fd, R_ERROR, "ERR Protocol error: too big");
							else resp_write(fd, R_ERROR, msg);
							closed = 1;
							break;
						}
						char out[4096];
						int rtype;

						int rc = cmd_exec(d, argc, args, out, sizeof out, &rtype);

						int wrc;

						if (rc == CMD_ERR_OUTFULL) wrc = resp_write(fd, R_ERROR, "ERR output too long");
						else wrc = resp_write(fd, rtype, out);

						if (wrc == -1) {
						       closed = 1;
						       break;
						}
						conn_consume(c);
					}
					if(closed) conn_free(c);
				 }
			}
		}
	}
}

int run_stdio(){
	char line[1024];
	Dict *d = dict_create();

	if(d == NULL) {
		perror("dict_create");
		return 1;
	}

	while(fgets(line, sizeof line, stdin) != NULL) {
		size_t pos = strcspn(line, "\n");  //在line中找到换行符的下标,如果没有找到(本循环下通常由于缓存区大小限制)返回字节数(与 strlen 一样)
		size_t len = strlen(line);  

		line[pos] = '\0';  //将换行符改为'\0'

		if(pos == len && !feof(stdin) && !ferror(stdin)) {  //没有读到换行符，行超长开始下一次循环

			/* 内循环读这一个超长行，直到读到结尾
			然后直接丢到这一行，进入下一个外循环 */
			while(fgets(line, sizeof line, stdin)) {
				pos = strcspn(line, "\n");
				len = strlen(line);
				if(pos == len && !feof(stdin) && !ferror(stdin)) continue;
				else break;
			}

			continue;
		}

		if(line[0] == '\0') continue; //行为空，进入下一循环

		int argc = 0;
		char *argv[16];
		char *p = line;  //p 指向 line 的第一个字符

		while (*p != '\0' && argc < 16) {
			if(*p == ' ' || *p == '\t') {
				p++;
				continue;
			}

			//保存当前单词首字符的地址，但该改单词会从存的字符地址一直读到结尾的'\0' 
			argv[argc++] = p;

			while (*p !='\0' && *p != ' ' && *p != '\t') {
				p++;
			}

			//因此需要在单词的后面加上一个'\0'来框定一个词
			if(*p != '\0') {
				*p = '\0';
				p++;
			}
		}

		if(argc == 0) continue;

		char out[4096];

		int rtype;

		if(cmd_exec(d, argc, argv, out, sizeof out, &rtype) == CMD_ERR_OUTFULL) printf("ERR output too long\n");
		else printf("%s\n", out);
	}

	dict_free(d);

	return 0;
}

int main(int argc, char **argv) {
        // 忽略 SIGPIPE：预防在正要 write 回写客户端时断联
        if(signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
                perror("signal");
                return 1;
        }

	int stdio_mode = 0;
	int port;

	if (argc == 1) {
		port = 6380;
	}else if(argc == 2 && strcmp(argv[1], "--stdio") == 0) stdio_mode = 1;
	else if(argc == 3 && strcmp(argv[1], "--port") == 0) {
		int n = 0;
		size_t pos = 0;
		int digits = 0;

		while(pos < strlen(argv[2]) && argv[2][pos] >= '0' && argv[2][pos] <= '9') {
			int digit = argv[2][pos] - '0';

			if(n > 65535) {
				fprintf(stderr, "usage: redis-lite [--port N]\n");
				return 2;
			}

			n = n * 10 + digit;
			digits++;
			pos++;
		}

		if(digits == 0 || argv[2][pos] != '\0' || n == 0 || n > 65535) {
			fprintf(stderr, "usage: redis-lite [--port N]\n");
			return 2;
		}

		port = n;
	}else{
		fprintf(stderr, "usage: redis-lite [--port N]\n");
		return 2;
	}

	if (stdio_mode) {
		if(run_stdio() != 0) return 1;

	}
	else {
		if(run_server(port) != 0) return 1;
	}
	return 0;
}
