#ifndef SIP_COMMON_H
#define SIP_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#ifdef _WIN32
  #ifndef _WIN32_WINNT
    #define _WIN32_WINNT 0x0601
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <process.h>
  typedef SOCKET socket_t;
  typedef int socklen_t;
  #define CLOSE_SOCKET closesocket
  #define GET_PID _getpid
#else
  #include <unistd.h>
  #include <arpa/inet.h>
  #include <sys/socket.h>
  #include <sys/time.h>
  typedef int socket_t;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR (-1)
  #define CLOSE_SOCKET close
  #define GET_PID getpid
#endif

#define SIP_PORT 5060
#define CLIENT_PORT 5070
#define BUF_SIZE 4096
#define TIMEOUT_SECONDS 5

static inline int sip_startup(void) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Erro ao inicializar Winsock.\n");
        return -1;
    }
#endif
    return 0;
}

static inline void sip_cleanup(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

static inline void sleep_seconds(int seconds) {
#ifdef _WIN32
    Sleep((DWORD)seconds * 1000);
#else
    sleep((unsigned int)seconds);
#endif
}

static inline int configure_receive_timeout(socket_t sock, int seconds) {
#ifdef _WIN32
    DWORD timeout = (DWORD)seconds * 1000;
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
#else
    struct timeval tv;
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    return setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

static inline void print_socket_error(const char *operation) {
#ifdef _WIN32
    fprintf(stderr, "%s falhou. Codigo Winsock: %d\n", operation, WSAGetLastError());
#else
    perror(operation);
#endif
}

static inline void get_localhost_ip(char *out, size_t out_size) {
    snprintf(out, out_size, "127.0.0.1");
}

static inline void trim_line(char *value) {
    if (!value) return;
    size_t len = strlen(value);
    while (len > 0 && (value[len - 1] == '\r' || value[len - 1] == '\n' || value[len - 1] == ' ' || value[len - 1] == '\t')) {
        value[len - 1] = '\0';
        len--;
    }
}

static inline int extract_header_value(const char *message, const char *header, char *out, size_t out_size) {
    const char *pos = strstr(message, header);
    if (!pos) {
        return 0;
    }

    pos += strlen(header);
    while (*pos == ' ' || *pos == '\t') {
        pos++;
    }

    const char *end = strstr(pos, "\r\n");
    if (!end) {
        return 0;
    }

    size_t len = (size_t)(end - pos);
    if (len >= out_size) {
        len = out_size - 1;
    }

    memcpy(out, pos, len);
    out[len] = '\0';
    trim_line(out);
    return 1;
}

static inline int extract_status_code(const char *response) {
    if (strncmp(response, "SIP/2.0 ", 8) != 0) {
        return -1;
    }
    return atoi(response + 8);
}

static inline void separator(const char *title) {
    printf("\n============================================================\n");
    printf("%s\n", title);
    printf("============================================================\n");
}

#endif
