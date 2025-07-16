#ifndef LOGS_H_
#define LOGS_H_

#include <commons/log.h>
#include <pthread.h>
#include <kernel.h>

// Funciones thread-safe para logging
void safe_log_info(t_log* logger, const char* message, ...);
void safe_log_debug(t_log* logger, const char* message, ...);
void safe_log_error(t_log* logger, const char* message, ...);
void safe_log_warning(t_log* logger, const char* message, ...);

// Funciones específicas del kernel
void log_syscall_recibida(int pid, char* syscall);
void log_creacion_proceso(int pid);
void log_fin_proceso(int pid);
void log_cambio_estado(int pid, char* estado_anterior, char* estado_nuevo);
void log_desalojo(int pid, char* motivo);
void log_motivo_bloqueo(int pid, char* motivo);
void log_fin_io(int pid);
void log_metricas_estado(t_pcb* pcb);

#endif