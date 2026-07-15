#ifndef UTILS_H
#define UTILS_H

/*
 * Cross-platform socket and threading abstraction
 * Supports Windows (Winsock) and POSIX (Linux/macOS)
 */

#ifdef _WIN32
    /* Windows */
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <process.h>

    typedef SOCKET socket_t;
    typedef HANDLE thread_t;
    typedef CRITICAL_SECTION mutex_t;
    typedef HANDLE event_t;

    #define CLOSE_SOCKET closesocket
    #define INVALID_SOCK INVALID_SOCKET
    #define SOCKET_ERROR_RET SOCKET_ERROR
    #define THREAD_FUNC unsigned __stdcall
    #define THREAD_RETURN return 0

    /* Initialize Winsock - call once at startup */
    static inline int platform_init(void) {
        WSADATA wsa;
        return WSAStartup(MAKEWORD(2, 2), &wsa);
    }

    /* Cleanup Winsock - call at exit */
    static inline void platform_cleanup(void) {
        WSACleanup();
    }

    /* Get last socket error */
    static inline int socket_last_error(void) {
        return WSAGetLastError();
    }

    /* Create a thread */
    static inline int thread_create(thread_t *t, void *func, void *arg) {
        *t = (thread_t)_beginthreadex(NULL, 0, (func), arg, 0, NULL);
        return (*t != 0) ? 0 : -1;
    }

    /* Join a thread */
    static inline int thread_join(thread_t t) {
        WaitForSingleObject(t, INFINITE);
        CloseHandle(t);
        return 0;
    }

    /* Initialize mutex */
    static inline int mutex_init(mutex_t *m) {
        InitializeCriticalSection(m);
        return 0;
    }

    /* Lock mutex */
    static inline void mutex_lock(mutex_t *m) {
        EnterCriticalSection(m);
    }

    /* Unlock mutex */
    static inline void mutex_unlock(mutex_t *m) {
        LeaveCriticalSection(m);
    }

    /* Destroy mutex */
    static inline void mutex_destroy(mutex_t *m) {
        DeleteCriticalSection(m);
    }

#else
    /* POSIX (Linux, macOS) */
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <pthread.h>
    #include <errno.h>
    #include <netdb.h>

    typedef int socket_t;
    typedef pthread_t thread_t;
    typedef pthread_mutex_t mutex_t;

    #define CLOSE_SOCKET close
    #define INVALID_SOCK (-1)
    #define SOCKET_ERROR_RET (-1)
    #define THREAD_FUNC void*
    #define THREAD_RETURN return NULL

    /* Initialize platform - no-op on POSIX */
    static inline int platform_init(void) {
        return 0;
    }

    /* Cleanup platform - no-op on POSIX */
    static inline void platform_cleanup(void) {
    }

    /* Get last socket error */
    static inline int socket_last_error(void) {
        return errno;
    }

    /* Create a thread */
    static inline int thread_create(thread_t *t, void *(*func)(void*), void *arg) {
        return pthread_create(t, NULL, func, arg);
    }

    /* Join a thread */
    static inline int thread_join(thread_t t) {
        return pthread_join(t, NULL);
    }

    /* Initialize mutex */
    static inline int mutex_init(mutex_t *m) {
        return pthread_mutex_init(m, NULL);
    }

    /* Lock mutex */
    static inline void mutex_lock(mutex_t *m) {
        pthread_mutex_lock(m);
    }

    /* Unlock mutex */
    static inline void mutex_unlock(mutex_t *m) {
        pthread_mutex_unlock(m);
    }

    /* Destroy mutex */
    static inline void mutex_destroy(mutex_t *m) {
        pthread_mutex_destroy(m);
    }

#endif

/* Utility functions */
void print_timestamp(char *buf, size_t bufsize);
void print_colored(const char *color, const char *fmt, ...);

/* Color codes */
#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_WHITE   "\033[37m"

#endif /* UTILS_H */
