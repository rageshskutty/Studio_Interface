/* Minimal portable UDP + timing layer (POSIX / Winsock). */
#ifndef PC_NET_H
#define PC_NET_H
#include <stdint.h>
#include <stddef.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock_t;
#define SOCK_BAD INVALID_SOCKET
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
typedef int sock_t;
#define SOCK_BAD (-1)
#endif

int    net_init(void);
sock_t net_udp_bind(uint16_t port);                         /* 0 = any port */
int    net_set_timeout_ms(sock_t s, int ms);
int    net_set_nonblocking(sock_t s);
int    net_sendto(sock_t s, const void *buf, size_t len, const struct sockaddr_in *to);
int    net_recvfrom(sock_t s, void *buf, size_t cap, struct sockaddr_in *from); /* <0 timeout/error */
int    net_addr(struct sockaddr_in *a, const char *ip, uint16_t port);
void   net_close(sock_t s);
uint64_t now_us(void);
void   sleep_until_us(uint64_t t);
void   raise_thread_priority(void);   /* MMCSS "Pro Audio" on Windows, SCHED_FIFO if allowed on Linux */
#endif
