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
void crear_proceso(char* archivo, int tamanio);
void cambiar_estado(t_pcb* pcb, t_estado nuevo_estado);

// Planificadores
void planificador_largo_plazo();
void planificador_corto_plazo();

// Planificador de largo plazo - algoritmos de ingreso a READY
t_pcb* siguiente_ready_fifo();
t_pcb* siguiente_ready_pmcp();
void intentar_mover_proceso_a_ready(t_pcb* pcb);
t_pcb* obtener_proceso_mas_chico();
void* comparar_tamaño_procesos(void* proceso1, void* proceso2);
void* comparar_estimacion_procesos(void* proceso1, void* proceso2);

// Algoritmos de selección de procesos
t_pcb* obtener_siguiente_ready();
t_pcb* siguiente_fifo();
t_pcb* siguiente_sjf();
t_pcb* siguiente_exec_fifo();
t_pcb* siguiente_exec_sjf();
void actualizar_estimacion(t_pcb* pcb);

// SJF con Desalojo (SRT)
bool verificar_desalojo_srt_peek();
bool verificar_desalojo_srt(t_pcb* nuevo_proceso);
t_cpu* encontrar_cpu_con_mayor_tiempo_restante();
int calcular_tiempo_restante(t_pcb* pcb);
void desalojar_proceso(t_cpu* cpu_a_desalojar, t_pcb* nuevo_proceso);

// Verificación periódica SRT
void verificar_desalojo_periodico_srt();
t_pcb* obtener_mejor_proceso_ready();
void remover_proceso_de_ready(t_pcb* proceso_a_remover);

// Ejecución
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
