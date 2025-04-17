#ifndef MEMORIA_H_
#define MEMORIA_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>

/* VARIABLES GLOBALES */
t_log* memoria_logger;
t_config* memoria_config;

// Para las conexiones //
char* PUERTO_ESCUCHA;

// Para otras cositas 
int TAM_MEMORIA;
int TAM_PAGINA;
int ENTRADAS_POR_TABLA;
int CANTIDAD_NIVELES;
int RETARDO_MEMORIA;
char* PATH_SWAPFILE;
int RETARDO_SWAP;
char* LOG_LEVEL;
char* DUMP_PATH;

// File Descriptor de sockets
int socket_memoria;
int socket_cpu;
int socket_kernel;

#endif