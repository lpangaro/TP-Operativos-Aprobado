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
int PUERTO_MEMORIA;
char* IP_KERNEL;
int PUERTO_KERNEL_DISPATCH;
int PUERTO_KERNEL_INTERRUPT;

// Para otras cositas 
int ENTRADAS_TLB;
char* REEMPLAZO_TLB;
int ENTRADAS_CACHE;
char* REEMPLAZO_CACHE;
int RETARDO_CACHE;
char* LOG_LEVEL;



#endif