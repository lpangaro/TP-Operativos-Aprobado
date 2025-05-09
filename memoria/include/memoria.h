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
extern int socket_memoria;
extern int socket_cpu;
extern int socket_kernel;

/* FUNCIONES */
void inicializar_config(); 
void inicializar_logger();

void* escuchar_cpu_memoria();

#endif