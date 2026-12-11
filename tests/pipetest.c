#include <stdio.h>
#include <stddef.h>
#include <unistd.h>

int main() {
	int fds[2];
	if(pipe(fds) == -1) {
		perror("pipe");
		return 1;
	}

	if(write(fds[1], "adc\r\n", 5) == -1) {
		perror("write");
		return 1;
	}

	char buf[1024];

	int n = read(fds[0], buf, 64);

	if(n == -1) {
		perror("read");
		return 1;
	}

	printf("%d\n", n);
	fflush(stdout);

	write(1, buf, n); //文件描述符 1: 输出
	
	close(fds[0]);
	close(fds[1]);

	return 0;
}
