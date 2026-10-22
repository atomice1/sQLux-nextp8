/*
 * Windows-specific platform implementation for ESP8266 model
 *
 * Winsock initialization and cleanup, clock_gettime implementation
 *
 * Copyright (C) 2026 Chris January
 * GPL-3 with exception for sQLux linking
 */

#include "esp8266_platform.h"

#ifdef _WIN32

/* Winsock initialization state */
static int winsock_initialized = 0;

int esp8266_winsock_init(void) {
    if (winsock_initialized) {
        return 0;
    }

    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        return -1;
    }

    winsock_initialized = 1;
    return 0;
}

void esp8266_winsock_cleanup(void) {
    if (winsock_initialized) {
        WSACleanup();
        winsock_initialized = 0;
    }
}

#endif /* _WIN32 */
