#ifndef KERNEL_PLANIFICADORES_H_
#define KERNEL_PLANIFICADORES_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/utils.h>

void enviar_peticion_io(int socket_io_cliente, int pid, int tiempo);
void atender_fin_io(char* dispositivo);
void syscall_io(char* dispositivo, int tiempo, t_pcb* pcb);
void atender_desconexion_io(int socket_io);
char* obtener_nombre_dispositivo_por_socket(int socket_io);
void ejecutar_siguiente(char* nombre_dispositivo);
void simular_llamada_syscall_io(int cpu_id, char* nombre_dispositivo);


#endif