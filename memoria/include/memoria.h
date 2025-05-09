#ifndef MEMORIA_H_
#define MEMORIA_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/utils.h>
#include <pthread.h>
#include "kernel_memoria.h"
#include "cpu_memoria.h"

/* VARIABLES GLOBALES */
extern t_log* memoria_logger;
extern t_config* memoria_config;


// Diccionario de CPUs
extern t_dictionary* dispositivos_cpu_conectados;

/* CONFIG */
// Conexiones
char* puerto_escucha(void);

// Para otras cositas
int tam_memoria(void);
int tam_pagina(void);
int entradas_por_tabla(void);
int cantidad_niveles(void);
int retardo_memoria(void);
char* path_swapfile(void);
int retardo_swap(void);
char* log_level(void);           
char* dump_path(void);
char* path_instrucciones(void);

/* File Descriptors */
extern int socket_server;
extern int socket_memoria; // Deprecado
extern int socket_cpu; // Deprecado
extern int socket_kernel; // Deprecado

/* FUNCIONES */
void inicializar_config(); 
void inicializar_logger();

void* handle_connection(void* arg);

// Gestión de Kernel
int manejar_operacion_kernel(op_code_t operacion, int client_socket);
void handle_handshake_kernel(void* buffer, int socket);
void handle_init_proceso(void* buffer, int socket);
void handle_suspender_proceso(void* buffer, int socket);
void handle_finalizar_proceso(void* buffer, int socket);
void handle_memory_dump(void* buffer, int socket);

// Gestión de CPU
int manejar_operacion_cpu(op_code_t operacion, int socket);
void handle_handshake_cpu(void* buffer, int socket);
void handle_solicitar_instruccion(void* buffer, int socket);
void handle_acceso_tabla_paginas(void* buffer, int socket);
void handle_leer_memoria(void* buffer, int socket);
void handle_escribir_memoria(void* buffer, int socket);
void handle_leer_pagina_completa(void* buffer, int socket);
void handle_escribir_pagina_completa(void* buffer, int socket);

void* escuchar_cpu_memoria();

#endif