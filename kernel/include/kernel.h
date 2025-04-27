#ifndef KERNEL_H_
#define KERNEL_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>
#include <pthread.h>
#include "cpu_kernel_dispatch.h"
#include "cpu_kernel_interrupt.h"
#include "io_kernel.h"
#include "memoria_kernel.h"

/* VARIABLES GLOBALES */
extern t_log* kernel_logger;
extern t_config* kernel_config;

// Para las conexiones //
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;

// Para otras cositas 
extern char* ALGORITMO_CORTO_PLAZO;
extern char* ALGORITMO_INGRESO_A_READY;
extern double ALFA;
extern int TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;


// File Descriptor de sockets
extern int socket_memoria;
extern int socket_cpu_dispatch;
extern int socket_cpu_interrupt;
extern int socket_kernel;
extern int socket_kernel_dispatch;
extern int socket_kernel_interrupt;
extern int socket_io;

// Control de encendido kernel
extern bool control_key;

// Diccionario de Dispositivos IO
extern t_dictionary* dispositivos_io_conectados;
extern t_dictionary* dispositivos_io_bloqueados;


#endif