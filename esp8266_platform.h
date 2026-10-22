/*
 * Platform abstraction layer for ESP8266 model
 *
 * Provides cross-platform wrappers for networking and I/O
 *
 * Copyright (C) 2026 Chris January
 * GPL-3 with exception for sQLux linking
 */

#ifndef ESP8266_PLATFORM_H
#define ESP8266_PLATFORM_H

#ifdef __WIN32__
    /* Windows includes */
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #include <io.h>
    #include <fcntl.h>
    #include <signal.h>
    #include <conio.h>
    #include <unistd.h>
    #include <time.h>
    #include <pthread_time.h>

    /* Winsock types and constants */
    typedef struct pollfd pollfd;
    /* Don't redefine POLLIN if already defined by winsock2.h */
    #ifndef POLLIN
        #define POLLIN 0x01
    #endif
    #define close closesocket
    #define poll WSAPoll

    /* POSIX compatibility macros */
    #define STDIN_FILENO 0
    #define STDOUT_FILENO 1
    #define STDERR_FILENO 2

    /* Function wrappers */
    static inline int esp8266_set_nonblocking(int fd) {
        u_long mode = 1;
        return ioctlsocket(fd, FIONBIO, &mode);
    }

    static inline int esp8266_getch(void) {
        return _getch();
    }

    static inline int esp8266_kbhit(void) {
        return _kbhit();
    }

    #define ESP8266_SLEEP(ms) Sleep(ms)

    /* Socket initialization/cleanup */
    int esp8266_winsock_init(void);
    void esp8266_winsock_cleanup(void);

#else
    /* Unix/Linux includes */
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>
    #include <poll.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>

    /* POSIX compatibility */
    #define esp8266_set_nonblocking(fd) fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK)
    #define esp8266_getch() getchar()
    #define esp8266_kbhit() 0  /* kbhit not available on Unix, poll instead */
    #define ESP8266_SLEEP(ms) usleep((ms) * 1000)

    /* No Winsock init/cleanup needed */
    #define esp8266_winsock_init() 0
    #define esp8266_winsock_cleanup() ((void)0)
#endif

#endif /* ESP8266_PLATFORM_H */
