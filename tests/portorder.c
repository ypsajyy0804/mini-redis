#include <stdio.h>
#include <arpa/inet.h> //声明 htons 等网络字节序转换函数

int main() {
	printf("%d %d\n", 6380, htons(6380));
}
