#ifndef KERNEL_H_
#define KERNEL_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>


/* VARIABLES GLOBALES */
t_log* kernel_logger;
t_config* kernel_config;

// Para las conexiones //
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* PUERTO_ESCUCHA_DISPATCH;
char* PUERTO_ESCUCHA_INTERRUPT;
char* PUERTO_ESCUCHA_IO;

// Para otras cositas 
char* ALGORITMO_CORTO_PLAZO;
char* ALGORITMO_INGRESO_A_READY;
int ALFA;
int TIEMPO_SUSPENSION;
char* LOG_LEVEL;


// File Descriptor de sockets
int socket_memoria;
int socket_cpu_dispatch;
int socket_cpu_interrupt;
int socket_kernel;
int socket_kernel_dispatch;
int socket_kernel_interrupt;
int socket_io;


#endif