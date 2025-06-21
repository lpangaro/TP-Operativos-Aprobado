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
#include "logs.h"

// Creación y gestión de PCB
void crear_proceso(int pid, char* archivo, int tamanio);
void cambiar_estado(t_pcb* pcb, t_estado nuevo_estado);

// Planificadores
void planificador_largo_plazo();
void planificador_corto_plazo();

// Hilos de planificadores
void* hilo_planificador_largo_plazo(void* arg);
void* hilo_planificador_corto_plazo(void* arg);
void iniciar_planificadores();
void detener_planificadores();

// Planificador de largo plazo - algoritmos de ingreso a READY
t_pcb* siguiente_ready_fifo();
t_pcb* siguiente_ready_pmcp();
void* comparar_tamaño_procesos(void* proceso1, void* proceso2);
void* comparar_estimacion_procesos(void* proceso1, void* proceso2);

// Algoritmos de selección de procesos
t_pcb* siguiente_exec_fifo();
t_pcb* siguiente_exec_sjf();
void actualizar_estimacion(t_pcb* pcb);

// SJF con Desalojo (SRT)
bool verificar_desalojo_srt(t_pcb* nuevo_proceso);
t_cpu* encontrar_cpu_con_mayor_tiempo_restante();
int calcular_tiempo_restante(t_pcb* pcb);
void desalojar_proceso(t_cpu* cpu_a_desalojar, t_pcb* nuevo_proceso);

// Funciones auxiliares SRT
t_pcb* obtener_mejor_proceso_ready();

// Funciones para mostrar métricas
void mostrar_metricas_proceso(t_pcb* pcb);



#endif // KERNEL_PLANIFICADORES_H_
