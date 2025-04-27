#ifndef CPU_H_
#define CPU_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/hello.h>
#include <utils/utils.h>
#include <pthread.h>
#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include "memoria_cpu.h"

/* VARIABLES GLOBALES */
extern t_log* cpu_logger;
extern t_config* cpu_config;

// Conexiones
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_KERNEL;
extern char* PUERTO_KERNEL_DISPATCH;
extern char* PUERTO_KERNEL_INTERRUPT;

// extern char* cpu_id;

// Configuraciones
extern int ENTRADAS_TLB;
extern char* REEMPLAZO_TLB;
extern int ENTRADAS_CACHE;
extern char* REEMPLAZO_CACHE;
extern int RETARDO_CACHE;
extern char* LOG_LEVEL;

// File Descriptors
extern int socket_cpu;
extern int socket_memoria;
extern int socket_kernel_dispatch;
extern int socket_kernel_interrupt;

// Control de encendido cpu
extern bool control_key;


void leer_config();
void inicializar_config();
void inicializar_logs();
void cerrar_cpu();
void conexiones(char* cpu_id);
void atender_memoria();
void atender_kernel();
void conectar_memoria();
void conectar_kernel(char* cpu_id); 


#endif