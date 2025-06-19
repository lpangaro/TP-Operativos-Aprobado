#ifndef KERNEL_PLANIFICADORES_H_
#define KERNEL_PLANIFICADORES_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utils/utils.h>
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <unistd.h>
#include <pthread.h>

// Archivos locales
#include "io_kernel.h"
#include "kernel.h"

// Creación y gestión de PCB
t_pcb* crear_pcb(char* archivo, int tamanio);
void agregar_a_new(t_pcb* pcb);

// Planificadores
void planificador_largo_plazo();
void planificador_corto_plazo();

// Algoritmos de selección de procesos
t_pcb* obtener_siguiente_ready();
t_pcb* siguiente_fifo();
t_pcb* siguiente_sjf();
t_pcb* siguiente_srt();
void actualizar_estimacion(t_pcb* pcb, int tiempo_real);
void manejar_fin_burst_cpu(t_pcb* pcb, int tiempo_ejecutado);

// Ejecución
void despachar_a_cpu();
void mover_a_ready(void);
void agregar_a_ready_y_verificar_srt(t_pcb* pcb);
void verificar_desalojo_srt(t_pcb* nuevo_proceso);
void enviar_interrupcion_cpu(int socket_interrupt);

// Planificador de largo plazo
void planificador_largo_plazo();
void intentar_mover_procesos_a_ready();
t_pcb* obtener_siguiente_new_fifo();
t_pcb* obtener_siguiente_new_pmcp();
void* hilo_planificador_largo_plazo(void* arg);
void iniciar_planificador_largo_plazo();
void detener_planificador_largo_plazo();

// Syscalls y finalización
void manejar_syscall_init_proc(int pid, char* archivo, int tamanio);
void finalizar_proceso(t_pcb* pcb);
void loguear_metricas_proceso(t_pcb* pcb);

// Gestión de tiempo y estado
time_t obtener_timestamp_actual();
long obtener_timestamp_milisegundos();
void cambiar_estado_proceso(t_pcb* pcb, t_estado nuevo_estado);

// Otros
void enviar_peticion_cpu(int socket, int PID, int PC);


#endif // KERNEL_PLANIFICADORES_H_
