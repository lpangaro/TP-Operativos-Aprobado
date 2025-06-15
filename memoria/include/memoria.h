#ifndef MEMORIA_H_
#define MEMORIA_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <utils/utils.h>
#include <pthread.h>

#include "kernel_memoria.h"
#include "cpu_memoria.h"
#include "paginacion.h"
#include "logs.h"
#include "instrucciones.h"

typedef struct {
    t_list* lista_instrucciones;
    int tamanio;
} t_info_p;

/* VARIABLES GLOBALES */
extern t_log* memoria_logger;
extern t_config* memoria_config;
extern t_dictionary* procesos;
extern t_dictionary* METRICAS;

/* File Descriptors */
extern int socket_server;

/* FUNCIONES */

void inicializar_config(); 
void inicializar_logger();
t_metricas* inicializar_metricas();

char* puerto_escucha();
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

void* handle_connection(void* arg);
void aplicar_retardo_memoria(int operacion);
void actualizar_metrica(int pid, int metrica, int valor);


// Gestión de CPU

int manejar_operacion_cpu(op_code_t operacion, int socket);
void handle_handshake_cpu(int socket);
void handle_solicitar_instruccion(int socket);
void handle_acceso_tabla_paginas(int socket);
void handle_leer_memoria(int socket);
void handle_escribir_memoria(int socket);
void handle_leer_pagina_completa(int socket);
void handle_escribir_pagina_completa(int socket);



#endif
