#ifndef SYSCALLS_H_
#define SYSCALLS_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/utils.h>
#include <time.h>

// Logger
extern t_log* kernel_logger;

// Configuración de conexión
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;

// Declaraciones de funciones auxiliares
extern time_t obtener_timestamp_actual();
extern void loguear_metricas_proceso(t_pcb* pcb);
extern void planificador_largo_plazo();

void syscall_init_proc(int pid, char* archivo, int tamanio);
void syscall_exit(int pid);
void syscall_dump_memory(int pid);
void syscall_error(int pid);


//-----------------Entrada Salida---------------------
void enviar_peticion_io(int socket_io_cliente, int pid, int tiempo);
void atender_fin_io(int socket);
void syscall_io(char* dispositivo, int tiempo, int pid, int pc);
void atender_desconexion_io(int socket_io);
void ejecutar_siguiente(char* nombre_io);
void simular_llamada_syscall_io(int cpu_id, char* nombre_dispositivo);
void recibir_io(char* nombre_io, int socket);

// Funciones de estado y logging
void cambiar_estado(t_pcb* pcb, t_estado nuevo_estado);
char* estado_to_string(t_estado estado);
void log_creacion_proceso(int pid);

// Funciones de estimación
void actualizar_estimacion(t_pcb* pcb);

// Funciones de memoria
void liberar_pcb(t_pcb* pcb);
void liberar_pcb_io(t_pcb_io* pcb_io);

// Funciones de consulta IO
t_list* obtener_dispositivos_conectados();
t_list* obtener_procesos_ejecutando_io(char* nombre_io);
t_list* obtener_procesos_esperando_io(char* nombre_io);
t_estadisticas_io* obtener_estadisticas_io();

#endif
