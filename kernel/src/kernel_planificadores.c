#include "../include/kernel.h"
#include <commons/string.h>
#include <time.h>
#include <unistd.h>

extern int socket_memoria;
extern t_log* kernel_logger;
extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_susp_ready;
extern t_list* cola_susp_blocked;
extern t_dictionary* dispositivos_io_bloqueados;
extern t_list* cpus_libres;
extern t_list* cpus_ocupadas;
extern int proximo_pid;
extern char* ALGORITMO_CORTO_PLAZO;
extern double ALFA;

t_pcb* crear_pcb(int pid, char* archivo, int tamanio) {
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    nuevo_pcb->pid = pid;
    nuevo_pcb->pc = 0;
    nuevo_pcb->archivo = strdup(archivo);
    nuevo_pcb->tamanio = tamanio;
    nuevo_pcb->tiempo_llegada = time(NULL);
    nuevo_pcb->tiempo_ejecucion = 0;
    nuevo_pcb->estimacion_anterior = 10000; // Valor inicial de estimación (10 segundos)
    nuevo_pcb->estimacion_actual = 10000;   // Valor inicial de estimación (10 segundos)
    nuevo_pcb->estado_actual = NEW;
    nuevo_pcb->tabla_paginas = NULL;
    nuevo_pcb->recursos_asignados = 0;
    
    log_info(kernel_logger, "## (%d) Se crea el proceso - Estado: NEW", pid);
    return nuevo_pcb;
}

void agregar_a_new(t_pcb* pcb) {
    list_add(cola_new, pcb);
    log_info(kernel_logger, "## (%d) Proceso agregado a cola NEW", pcb->pid);
}

void planificador_largo_plazo() {
    bool control_key = true;
    while (control_key) {
        if (!list_is_empty(cola_new)) {
            t_pcb* pcb = list_first(cola_new);
            
            // Crear buffer para enviar a memoria
            t_buffer* buffer = crear_buffer();
            cargar_int_al_buffer(buffer, pcb->pid);
            cargar_string_al_buffer(buffer, pcb->archivo);
            cargar_int_al_buffer(buffer, pcb->tamanio);
            
            // Crear paquete y enviar
            t_paquete* paquete = crear_paquete(INICIAR_PROCESO, buffer);
            enviar_paquete(paquete, socket_memoria);
            eliminar_paquete(paquete);
            
            // Recibir respuesta
            int cod_op = recibir_operacion(socket_memoria);
            if (cod_op == OK) {
                // Extraer tabla de páginas
                t_buffer* respuesta_buffer = recibir_buffer(socket_memoria);
                void* tabla_paginas = extraer_void_del_buffer(respuesta_buffer); // Ajustar según formato
                
                // Actualizar PCB
                pcb = list_remove(cola_new, 0);
                pcb->tabla_paginas = tabla_paginas;
                pcb->estado_actual = READY;
                list_add(cola_ready, pcb);
                log_info(kernel_logger, "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
                
                eliminar_buffer(respuesta_buffer);
            } else {
                log_warning(kernel_logger, "Memoria rechazó la inicialización del PID: %d", pcb->pid);
                // En FIFO, se espera
            }
        }
        usleep(100000); // 100ms de espera
    }
}

void planificador_corto_plazo() {
    bool control_key = true;
    while (control_key) {
        // Verifica si hay procesos en READY y CPUs libres
        if (!list_is_empty(cola_ready) && !list_is_empty(cpus_libres)) {
            t_pcb* pcb = obtener_siguiente_ready();
            if (pcb != NULL) {
                despachar_a_cpu(pcb);
            }
        }
        
        // Verificar procesos suspendidos para posible reanudación
        verificar_procesos_suspendidos();
        
        usleep(100000); // 100ms de espera
    }
}

t_pcb* obtener_siguiente_ready() {
    if (list_is_empty(cola_ready)) {
        return NULL;
    }
    
    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0) {
        return siguiente_fifo();
    } else if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0) {
        return siguiente_sjf();
    } else {
        log_warning(kernel_logger, "Algoritmo de planificación no implementado, usando FIFO");
        return siguiente_fifo();
    }
}

t_pcb* siguiente_fifo() {
    // En FIFO, simplemente toma el primer elemento de la cola
    return list_remove(cola_ready, 0);
}

t_pcb* siguiente_sjf() {
    // En SJF, busca el proceso con menor tiempo estimado de ejecución
    if (list_is_empty(cola_ready)) {
        return NULL;
    }
    
    int indice_min = 0;
    t_pcb* pcb_min = list_get(cola_ready, 0);
    
    for (int i = 1; i < list_size(cola_ready); i++) {
        t_pcb* pcb_actual = list_get(cola_ready, i);
        if (pcb_actual->estimacion_actual < pcb_min->estimacion_actual) {
            pcb_min = pcb_actual;
            indice_min = i;
        }
    }
    
    return list_remove(cola_ready, indice_min);
}

void actualizar_estimacion(t_pcb* pcb, int tiempo_real) {
    // Fórmula: estimacion_actual = alfa * tiempo_real + (1 - alfa) * estimacion_anterior
    pcb->estimacion_anterior = pcb->estimacion_actual;
    pcb->estimacion_actual = ALFA * tiempo_real + (1 - ALFA) * pcb->estimacion_anterior;
    log_info(kernel_logger, "## (%d) Estimación actualizada: %d", pcb->pid, pcb->estimacion_actual);
}

void despachar_a_cpu(t_pcb* pcb) {
    if (!list_is_empty(cpus_libres)) {
        int socket_cpu = (intptr_t)list_remove(cpus_libres, 0);
        pcb->estado_actual = EXEC;
        log_info(kernel_logger, "## (%d) Pasa del estado READY al estado EXEC", pcb->pid);
        
        // Crear buffer para enviar a CPU
        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pcb->pid);
        cargar_int_al_buffer(buffer, pcb->pc);
        // Agregar información de tabla de páginas si es necesario
        if (pcb->tabla_paginas != NULL) {
            cargar_void_al_buffer(buffer, pcb->tabla_paginas, sizeof(void*));
        }
        
        // Crear paquete y enviar
        t_paquete* paquete = crear_paquete(EJECUTAR_PROCESO, buffer);
        enviar_paquete(paquete, socket_cpu);
        eliminar_paquete(paquete);
        
        list_add(cpus_ocupadas, pcb);
    } else {
        list_add(cola_ready, pcb); // Si no hay CPU libre, vuelve a READY
    }
}

void manejar_syscall_init_proc(int pid, char* archivo, int tamanio) {
    t_pcb* nuevo_pcb = crear_pcb(pid, archivo, tamanio);
    agregar_a_new(nuevo_pcb);
}

void manejar_syscall_io(int pid, char* dispositivo, int tiempo) {
    t_pcb* proceso = NULL;
    for (int i = 0; i < list_size(cpus_ocupadas); i++) {
        t_pcb* p = list_get(cpus_ocupadas, i);
        if (p->pid == pid) {
            proceso = list_remove(cpus_ocupadas, i);
            break;
        }
    }
    if (proceso == NULL) {
        log_warning(kernel_logger, "Proceso %d no encontrado para syscall IO.", pid);
        return;
    }

    if (existe_dispositivo_io(dispositivo)) {
        log_info(kernel_logger, "## (%d) - Bloqueado por IO: %s", pid, dispositivo);
        proceso->estado_actual = BLOCKED;
        bloquear_proceso_por_io(proceso, dispositivo);

        int socket_io_cliente = (intptr_t)dictionary_get(dispositivos_io_conectados, dispositivo);
        
        // Enviar petición IO usando buffer y paquete
        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pid);
        cargar_int_al_buffer(buffer, tiempo);
        
        t_paquete* paquete = crear_paquete(IO_PEDIDO, buffer);
        enviar_paquete(paquete, socket_io_cliente);
        eliminar_paquete(paquete);
        
        // Intentar despachar otro proceso
        if (!list_is_empty(cola_ready) && !list_is_empty(cpus_libres)) {
            t_pcb* siguiente_pcb = obtener_siguiente_ready();
            if (siguiente_pcb != NULL) {
                despachar_a_cpu(siguiente_pcb);
            }
        }
    } else {
        log_error(kernel_logger, "## (%d) - Intento de IO en dispositivo inexistente: %s", pid, dispositivo);
        // Esto podría llevar a EXIT
        finalizar_proceso(proceso);
    }
}

bool existe_dispositivo_io(char* dispositivo) {
    return dictionary_has_key(dispositivos_io_conectados, dispositivo);
}

void bloquear_proceso_por_io(t_pcb* pcb, char* dispositivo) {
    t_list* cola_bloqueados = dictionary_get(dispositivos_io_bloqueados, dispositivo);
    if (cola_bloqueados == NULL) {
        cola_bloqueados = list_create();
        dictionary_put(dispositivos_io_bloqueados, dispositivo, cola_bloqueados);
    }
    list_add(cola_bloqueados, pcb);
    
    // Iniciar contador para verificar suspensión
    // Podrías usar otro hilo para esto, o una cola de tiempos
    log_info(kernel_logger, "## (%d) Iniciando contador para posible suspensión", pcb->pid);
}

void suspender_proceso(t_pcb* pcb) {
    // Solicitar a memoria que suspenda el proceso
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->pid);
    
    t_paquete* paquete = crear_paquete(SUSPENDER_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);
    
    // Recibir confirmación
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == OK) {
        if (pcb->estado_actual == BLOCKED) {
            pcb->estado_actual = SUSP_BLOCKED;
            log_info(kernel_logger, "## (%d) Pasa del estado BLOCKED al estado SUSP_BLOCKED", pcb->pid);
            
            // Buscar en qué cola de bloqueados está y moverlo
            char* dispositivo_encontrado = NULL;
            void _buscar_en_bloqueados(char* dispositivo, t_list* cola) {
                for (int i = 0; i < list_size(cola); i++) {
                    t_pcb* proc = list_get(cola, i);
                    if (proc->pid == pcb->pid) {
                        list_remove(cola, i);
                        dispositivo_encontrado = dispositivo;
                        break;
                    }
                }
            }
            dictionary_iterator(dispositivos_io_bloqueados, (void*)_buscar_en_bloqueados);
            
            // Agregar a cola de suspendidos bloqueados
            list_add(cola_susp_blocked, pcb);
        } else if (pcb->estado_actual == READY) {
            pcb->estado_actual = SUSP_READY;
            log_info(kernel_logger, "## (%d) Pasa del estado READY al estado SUSP_READY", pcb->pid);
            
            // Buscar en cola ready y moverlo
            for (int i = 0; i < list_size(cola_ready); i++) {
                t_pcb* proc = list_get(cola_ready, i);
                if (proc->pid == pcb->pid) {
                    list_remove(cola_ready, i);
                    break;
                }
            }
            
            // Agregar a cola de suspendidos ready
            list_add(cola_susp_ready, pcb);
        }
    } else {
        log_error(kernel_logger, "## (%d) Fallo al suspender proceso", pcb->pid);
    }
}

void reanudar_proceso(t_pcb* pcb) {
    // Solicitar a memoria que reanude el proceso
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->pid);
    
    t_paquete* paquete = crear_paquete(REANUDAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);
    
    // Recibir confirmación
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == OK) {
        if (pcb->estado_actual == SUSP_BLOCKED) {
            pcb->estado_actual = BLOCKED;
            log_info(kernel_logger, "## (%d) Pasa del estado SUSP_BLOCKED al estado BLOCKED", pcb->pid);
            
            // Buscar en la cola de suspendidos bloqueados y moverlo
            for (int i = 0; i < list_size(cola_susp_blocked); i++) {
                t_pcb* proc = list_get(cola_susp_blocked, i);
                if (proc->pid == pcb->pid) {
                    list_remove(cola_susp_blocked, i);
                    break;
                }
            }
            
            // Volver a ponerlo en la cola de IO correspondiente
            bloquear_proceso_por_io(pcb, "dispositivo"); // Necesitas saber a qué dispositivo vuelve
        } else if (pcb->estado_actual == SUSP_READY) {
            pcb->estado_actual = READY;
            log_info(kernel_logger, "## (%d) Pasa del estado SUSP_READY al estado READY", pcb->pid);
            
            // Buscar en cola suspendidos ready y moverlo
            for (int i = 0; i < list_size(cola_susp_ready); i++) {
                t_pcb* proc = list_get(cola_susp_ready, i);
                if (proc->pid == pcb->pid) {
                    list_remove(cola_susp_ready, i);
                    break;
                }
            }
            
            // Agregar a cola ready
            list_add(cola_ready, pcb);
        }
    } else {
        log_error(kernel_logger, "## (%d) Fallo al reanudar proceso", pcb->pid);
    }
}

void verificar_procesos_suspendidos() {
    // Implementar lógica para revisar si se necesita suspender o reanudar procesos
    // Esto puede incluir revisión de tiempos de bloqueo, etc.
}

void finalizar_proceso(t_pcb* pcb) {
    // Informar a memoria
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->pid);
    
    t_paquete* paquete = crear_paquete(FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);
    
    // Recibir confirmación
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == OK) {
        pcb->estado_actual = EXIT;
        log_info(kernel_logger, "## (%d) - Finaliza el proceso", pcb->pid);
        
        // Liberar memoria
        free(pcb->archivo);
        free(pcb);
        
        // Intentar inicializar un nuevo proceso desde NEW
        intentar_inicializar_proceso();
    } else {
        log_error(kernel_logger, "## (%d) Fallo al finalizar proceso", pcb->pid);
    }
}

void intentar_inicializar_proceso() {
    if (!list_is_empty(cola_new)) {
        t_pcb* pcb = list_first(cola_new);
        
        // Crear buffer para enviar a memoria
        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pcb->pid);
        cargar_string_al_buffer(buffer, pcb->archivo);
        cargar_int_al_buffer(buffer, pcb->tamanio);
        
        // Crear paquete y enviar
        t_paquete* paquete = crear_paquete(INICIAR_PROCESO, buffer);
        enviar_paquete(paquete, socket_memoria);
        eliminar_paquete(paquete);
        
        // Recibir respuesta
        int cod_op = recibir_operacion(socket_memoria);
        if (cod_op == OK) {
            // Extraer tabla de páginas
            t_buffer* respuesta_buffer = recibir_buffer(socket_memoria);
            void* tabla_paginas = extraer_void_del_buffer(respuesta_buffer); // Ajustar según formato
            
            // Actualizar PCB
            pcb = list_remove(cola_new, 0);
            pcb->tabla_paginas = tabla_paginas;
            pcb->estado_actual = READY;
            list_add(cola_ready, pcb);
            log_info(kernel_logger, "## (%d) Pasa del estado NEW al estado READY", pcb->pid);
            
            eliminar_buffer(respuesta_buffer);
        }
    }
}
