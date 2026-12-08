#ifndef NET_H
#define NET_H

int net_listen(int port);
int net_accept(int listen_fd);

#endif
