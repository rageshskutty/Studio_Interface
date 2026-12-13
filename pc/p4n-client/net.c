#include "net.h"
#include <string.h>
#ifdef _WIN32
#include <avrt.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "avrt.lib")
#pragma comment(lib, "winmm.lib")
int net_init(void) { WSADATA w; timeBeginPeriod(1); return WSAStartup(MAKEWORD(2, 2), &w); }
void net_close(sock_t s) { closesocket(s); }
int net_set_nonblocking(sock_t s) { u_long on = 1; return ioctlsocket(s, FIONBIO, &on); }
int net_set_timeout_ms(sock_t s, int ms) { DWORD t = (DWORD)ms; return setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&t, sizeof t); }
uint64_t now_us(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (uint64_t)(c.QuadPart * 1000000.0 / f.QuadPart); }
void sleep_until_us(uint64_t t) { for (;;) { uint64_t n = now_us(); if (n >= t) return; if (t - n > 2000) Sleep(1); } }
void raise_thread_priority(void) { DWORD idx = 0; AvSetMmThreadCharacteristicsA("Pro Audio", &idx); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL); }
#else
#include <sched.h>
#include <fcntl.h>
#include <errno.h>
int net_init(void) { return 0; }
void net_close(sock_t s) { close(s); }
int net_set_nonblocking(sock_t s) { return fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK); }
int net_set_timeout_ms(sock_t s, int ms) { struct timeval tv = { ms / 1000, (ms % 1000) * 1000 }; return setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); }
uint64_t now_us(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u; }
void sleep_until_us(uint64_t t)
{
    struct timespec ts = { (time_t)(t / 1000000u), (long)(t % 1000000u) * 1000 };
    while (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) == EINTR) { }
}
void raise_thread_priority(void) { struct sched_param p = { .sched_priority = 80 }; sched_setscheduler(0, SCHED_FIFO, &p); }
#endif

sock_t net_udp_bind(uint16_t port)
{
    sock_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCK_BAD) return s;
    int rb = 1 << 20;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char *)&rb, sizeof rb);
    struct sockaddr_in a; memset(&a, 0, sizeof a);
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (struct sockaddr *)&a, sizeof a) != 0) { net_close(s); return SOCK_BAD; }
    return s;
}
int net_sendto(sock_t s, const void *buf, size_t len, const struct sockaddr_in *to)
{ return (int)sendto(s, (const char *)buf, (int)len, 0, (const struct sockaddr *)to, sizeof *to); }
int net_recvfrom(sock_t s, void *buf, size_t cap, struct sockaddr_in *from)
{ socklen_t l = sizeof *from; return (int)recvfrom(s, (char *)buf, (int)cap, 0, (struct sockaddr *)from, &l); }
int net_addr(struct sockaddr_in *a, const char *ip, uint16_t port)
{
    memset(a, 0, sizeof *a); a->sin_family = AF_INET; a->sin_port = htons(port);
    return inet_pton(AF_INET, ip, &a->sin_addr) == 1 ? 0 : -1;
}
