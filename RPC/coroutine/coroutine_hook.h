#ifndef COROUNTNE_COROUTINE_HOOK_H
#define COROUNTNE_COROUTINE_HOOK_H

#include<unistd.h>
#include<sys/socket.h>
#include<sys/types.h>

using read_func_ptr_t = ssize_t(*)(int fd, void *buf, size_t cnt);

using write_func_ptr_t = ssize_t(*)(int fd, const void *buf, size_t cnt);

using connect_func_ptr_t = int(*)(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

using accept_func_ptr_t = int(*)(int sockfd, struct sockaddr *addr, socklen_t *addrlen);

using socket_func_ptr_t = int(*)(int domain, int type, int protocol);

using sleep_func_ptr_t = int(*)(unsigned int seconds);

namespace tinyrpc
{

int accept_hook(int sockfd, struct sockaddr *addr, socklen_t *addrlen);

ssize_t read_hook(int fd, void *buf, size_t cnt);

ssize_t write_hook(int fd, const void *buf, size_t cnt);

int connect_hook(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

unsigned int sleep_hook(unsigned int seconds);

void set_hook(bool);

}

#endif