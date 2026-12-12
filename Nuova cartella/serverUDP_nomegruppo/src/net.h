/* Differenze tra Windows e Linux/macOS, tutte qui */
#ifndef NET_H
#define NET_H

#ifdef _WIN32
  #ifndef _WIN32_WINNT
  #define _WIN32_WINNT 0x0600
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef int socklen_t;
#else
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <netdb.h>
  #include <unistd.h>
  #define closesocket close
#endif

#define DIM 1024

#endif
