#ifndef RESP_H
#define RESP_H

#include <stddef.h>

#define R_SIMPLE 0
#define R_BULK 1
#define R_INT 2
#define R_NIL 3
#define R_ERROR 4

int resp_write(int fd, int type, const char *text);

int resp_parse_cmd(char *buf, size_t len, char **argv, int maxargs);

int resp_parse_cmd_len(char *buf, size_t len, char **argv, int maxargs, size_t *used);

const char *resp_error(void);

#endif
