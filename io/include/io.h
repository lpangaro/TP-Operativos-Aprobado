#ifndef IO_H_
#define IO_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>

/* VARIABLES GLOBALES */
t_log* io_logger;
t_config* io_config;

// Para las conexiones //
char* IP_KERNEL;
char* PUERTO_KERNEL;

// Para otras cositas 
char* LOG_LEVEL;

// File Descriptor de sockets
int socket_kernel;

#endif