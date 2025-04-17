#ifndef CPU_H_
#define CPU_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>

/* VARIABLES GLOBALES */
t_log* cpu_logger;
t_config* cpu_config;

// Para las conexiones //
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_KERNEL_DISPATCH;
char* PUERTO_KERNEL_INTERRUPT;

// Para otras cositas 
int ENTRADAS_TLB;
char* REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char* REEMPLAZO_CACHE;
int RETARDO_CACHE;
char* LOG_LEVEL;

// File Descriptor de sockets
int socket_cpu;
int socket_memoria;
int socket_kernel_dispatch;
int socket_kernel_interrupt;

#endif