#ifndef KERNEL_MEMORIA_H_
#define KERNEL_MEMORIA_H_

#include <memoria.h>
#include <swap.h>

#include <utils/utils.h>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/temporal.h>
#include <sys/stat.h>
#include <sys/types.h>

void atender_kernel_memoria();


// Gestión de Kernel
int manejar_operacion_kernel(op_code_t operacion, int client_socket);

void handle_init_proceso(int socket);
void handle_suspender_proceso(int socket);
void handle_reanudar_proceso(int socket);
void handle_finalizar_proceso(int socket);
void handle_memory_dump(int socket);


#endif