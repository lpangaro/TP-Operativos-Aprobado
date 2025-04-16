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
int PUERTO_MEMORIA;
int PUERTO_ESCUCHA_DISPATCH;
int PUERTO_ESCUCHA_INTERRUPT;
int PUERTO_ESCUCHA_IO;

// Para otras cositas 
char* ALGORITMO_CORTO_PLAZO;
char* ALGORITMO_INGRESO_A_READY;
int ALFA;
int TIEMPO_SUSPENSION;
char* LOG_LEVEL=;
#endif