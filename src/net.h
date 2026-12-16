#ifndef NET_H
#define NET_H

int net_listen(int port);

int net_accept(int listen_fd);

typedef struct Conn Conn;

Conn *conn_new(int fd);

void conn_free(Conn *c);

int conn_read_cmd(Conn *c, char **argv, int maxargs);

#endif
