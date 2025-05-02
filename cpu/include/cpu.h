#ifndef CPU_H_
#define CPU_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/utils.h>
#include <pthread.h>
#include "kernel_cpu.h"
#include "memoria_cpu.h"


/* VARIABLES GLOBALES */
extern t_log* cpu_logger;
extern t_config* cpu_config;

// File Descriptors
extern int socket_cpu;
extern int socket_memoria;
extern int socket_kernel_dispatch;
extern int socket_kernel_interrupt;

/* CONFIG */
// Conexiones
char* puerto_memoria();
char* ip_memoria();
char* puerto_kernel_dispatch();
char* puerto_kernel_interrupt();
char* ip_kernel();

char* entradas_tlb();
char* reemplazo_tlb();
char* entradas_cache();
char* reemplazo_cache();
char* retardo_cache();
char* log_level();


/**
* @enum t_operacion
* @brief Representa las operaciones posibles de una instrucción.
*/
typedef enum { //FALTAN LAS SYSCALL: IO, EXIT, DUMP_MEMORY, INIT_PROC
    NOOP,
    WRITE,
    READ,
    GOTO
} t_operacion;

/**
* @struct t_instruccion
* @brief Representa una instrucción con su operación y parámetros.
* @var t_instruccion::operacion
* Operación de la instrucción (NOOP, WRITE, READ, etc.).
* @var t_instruccion::cantidad_parametros
* Cantidad de parámetros de la instrucción.
* @var t_instruccion::parametros
* Array de parámetros de la instrucción.
*/
typedef struct {
    t_operacion operacion;
    int cantidad_parametros;
    char **parametros;
} t_instruccion;


// Control de encendido cpu
extern bool control_key;

/* FUNCIONES */
void leer_config();
void inicializar_config();
void inicializar_logs();
void cerrar_cpu();
void conexiones(char* cpu_id);
void atender_memoria();
void atender_kernel();
void conectar_memoria();
void conectar_kernel(char* cpu_id); 

t_instruccion* fetch(int pid, int pc);
bool decode(t_instruccion* instruccion);
t_instruccion* solicitar_instruccion_a_memoria(int pc, int pid);
t_instruccion* deserializar_instruccion_solicitada(t_buffer* buffer);

#endif