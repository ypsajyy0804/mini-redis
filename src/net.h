#ifndef NET_H
#define NET_H

int net_listen(int port);

int net_accept(int listen_fd);

typedef struct Conn Conn;

Conn *conn_new(int fd);

void conn_free(Conn *c);

int conn_read_cmd(Conn *c, char **argv, int maxargs);

int conn_fd(const Conn *c);

int conn_recv(Conn *c);

int conn_next_cmd(Conn *c, char **argv, int maxargs);

void conn_consume(Conn *c);

#endif
