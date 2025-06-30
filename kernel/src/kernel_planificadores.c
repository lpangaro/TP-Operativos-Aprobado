#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <commons/string.h>

// ===============================================
// HILOS DE PLANIFICADORES
// ===============================================

void* hilo_planificador_largo_plazo(void* arg) {
    log_info(kernel_logger, "Planificador de largo plazo iniciado en hilo separado");
    
    while (planificador_activo) {
        // Verificar si hay procesos en SUSP_READY (prioridad 1) o NEW (prioridad 2)
        bool hay_procesos_susp_ready = !queue_is_empty(cola_susp_ready);
        
        pthread_mutex_lock(&mutex_cola_new);
        bool hay_procesos_new = !queue_is_empty(cola_new);
        pthread_mutex_unlock(&mutex_cola_new);
        
        if (hay_procesos_susp_ready || hay_procesos_new) {
            planificador_largo_plazo();
            // Continuar inmediatamente si quedan más procesos
            continue;
        }
        
        // Solo esperar cuando no hay procesos para planificar
        usleep(50000); // 50ms - espera mínima para no sobrecargar CPU
    }
    
    log_info(kernel_logger, "Planificador de largo plazo terminado");
    return NULL;
}

void* hilo_planificador_corto_plazo(void* arg) {
    log_info(kernel_logger, "Planificador de corto plazo iniciado en hilo separado");
    
    while (planificador_activo) {
        pthread_mutex_lock(&mutex_cola_ready);
        bool hay_procesos_ready = !queue_is_empty(cola_ready);
        pthread_mutex_unlock(&mutex_cola_ready);
        
        if (hay_procesos_ready) {
            // Verificar si hay CPUs libres o si el algoritmo permite desalojo
            pthread_mutex_lock(&mutex_cpus);
            bool hay_cpus_libres = false;
            
            void verificar_cpu_libre(char* key, void* value) {
                t_cpu* cpu = (t_cpu*) value;
                if (cpu->pcb == NULL) {
                    hay_cpus_libres = true;
                }
            }
            
            dictionary_iterator(cpus, verificar_cpu_libre);
            pthread_mutex_unlock(&mutex_cpus);
            
            // Solo ejecutar planificador si hay CPUs libres O si es SRT (que permite desalojo)
            if (hay_cpus_libres || strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
                planificador_corto_plazo();
                // Pausa más corta si hay trabajo productivo
                usleep(25000); // 25ms
            } else {
                // Si hay procesos en READY pero no hay CPUs libres y no se puede desalojar,
                // esperar más tiempo
                usleep(100000); // 100ms
            }
        } else {
            // Pausa más larga si no hay trabajo
            usleep(200000); // 200ms
        }
    }
    
    log_info(kernel_logger, "Planificador de corto plazo terminado");
    return NULL;
}

void iniciar_planificadores() {
    planificador_activo = true;
    
    if (pthread_create(&hilo_plp, NULL, hilo_planificador_largo_plazo, NULL) != 0) {
        log_error(kernel_logger, "Error al crear hilo del planificador de largo plazo");
        planificador_activo = false;
        return;
    }
    
    if (pthread_create(&hilo_pcp, NULL, hilo_planificador_corto_plazo, NULL) != 0) {
        log_error(kernel_logger, "Error al crear hilo del planificador de corto plazo");
        planificador_activo = false;
        pthread_cancel(hilo_plp);
        return;
    }
    
    log_info(kernel_logger, "Planificadores iniciados en hilos separados");
}

void detener_planificadores() {
    if (planificador_activo) {
        planificador_activo = false;
        
        pthread_join(hilo_plp, NULL);
        pthread_join(hilo_pcp, NULL);
        
        log_info(kernel_logger, "Planificadores detenidos");
    }
}

// ===============================================
// PLANIFICADORES ORIGINALES
// ===============================================


void planificador_largo_plazo(){
    t_pcb* pcb = NULL;

    // Prioridad 1: Procesos en SUSP_READY (tienen prioridad sobre NEW)
    if (!queue_is_empty(cola_susp_ready)) {
        pcb = queue_pop(cola_susp_ready);
        log_info(kernel_logger, "## Planificador Largo Plazo: Seleccionando proceso de SUSP_READY - PID: %d", pcb->PID);
        
        // Notificar a memoria para reanudar el proceso (moverlo de SWAP a memoria principal)
        //Tengo que crear de nuevo la conexion con memoria porque es efimera
        int socket_memoria2 = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        if (socket_memoria2 == -1) {
            log_error(kernel_logger, "Fallo al conectar con Memoria");
            return;
        }
        
        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pcb->PID);
        t_paquete* paquete = crear_paquete(K_M_REANUDAR_PROCESO, buffer);
        enviar_paquete(paquete, socket_memoria2);
        
        int cod_op = recibir_operacion(socket_memoria2);
        printf("\n op code: %d\n", cod_op);
        if (cod_op == M_K_PROCESO_REANUDADO) {

            t_buffer* buffer_rta = recibir_buffer(socket_memoria2);
            int se_pudo_reanudar = extraer_int_del_buffer(buffer_rta);
            printf("\nSe pudo reanudar VALOR: %d\n", se_pudo_reanudar);
            eliminar_buffer(buffer_rta);

            if (se_pudo_reanudar == true) {
                log_info(kernel_logger, "## Proceso %d reanudado exitosamente desde SWAP", pcb->PID);
                
                // Cambiar estado a READY y agregarlo a la cola READY
                cambiar_estado(pcb, READY);
                pthread_mutex_lock(&mutex_cola_ready);
                queue_push(cola_ready, pcb);
                pthread_mutex_unlock(&mutex_cola_ready);
                
                // IMPORTANTE: Activar inmediatamente el planificador de corto plazo
                // para que el proceso sea ejecutado sin delay
                log_info(kernel_logger, "## Activando planificador de corto plazo para proceso reanudado PID: %d", pcb->PID);
                planificador_corto_plazo();
            }
            else {
                log_error(kernel_logger, "Error al reanudar proceso %d desde SWAP", pcb->PID);
                // En caso de error, volver a encolar en SUSP_READY
                queue_push(cola_susp_ready, pcb);
            }
            
            
        } else {
            log_error(kernel_logger, "Operacion No Esperada");

        }
        return;
    }

    // Prioridad 2: Procesos nuevos en NEW (solo si no hay procesos en SUSP_READY)
    pthread_mutex_lock(&mutex_cola_new);
    if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
        pcb = siguiente_ready_fifo();
    } else if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
        pcb = siguiente_ready_pmcp();
    }
    pthread_mutex_unlock(&mutex_cola_new);

    if (pcb == NULL) {
        return;
    }

    log_info(kernel_logger, "## Planificador Largo Plazo: Seleccionando proceso de NEW - PID: %d", pcb->PID);

    t_buffer* buffer = crear_buffer();
    cargar_string_al_buffer(buffer, pcb->archivo);
    cargar_int_al_buffer(buffer, pcb->tamanio);
    cargar_int_al_buffer(buffer, pcb->PID);
    
    t_paquete* paquete = crear_paquete(K_M_INIT_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_INIT_PROCESO_OK) {
        t_buffer* buffer_resp = recibir_buffer(socket_memoria);
        log_info(kernel_logger, "Memoria aceptó la creación del proceso");
        
        cambiar_estado(pcb, READY);
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        
        eliminar_buffer(buffer_resp);
    } else if (cod_op == M_K_RESPUESTA_ERROR) {
        t_buffer* buffer_resp = recibir_buffer(socket_memoria);
        char* mensaje_error = extraer_string_del_buffer(buffer_resp);
        
        log_error(kernel_logger, "Error al crear el proceso: %s", mensaje_error);
        
        // Si hay error, devolver el proceso a NEW
        pthread_mutex_lock(&mutex_cola_new);
        queue_push(cola_new, pcb);
        pthread_mutex_unlock(&mutex_cola_new);

        free(mensaje_error);
        eliminar_buffer(buffer_resp);
    }
}


t_pcb* siguiente_ready_fifo() {
    // Nota: esta función debe ser llamada cuando ya se tiene el mutex de cola_new
    if (!queue_is_empty(cola_new)) {
        t_pcb* pcb = queue_pop(cola_new);
        return pcb;
    }
    return NULL;
}


t_pcb* siguiente_ready_pmcp() {
    // Nota: esta función debe ser llamada cuando ya se tiene el mutex de cola_new
    if (queue_is_empty(cola_new)) {
        return NULL;
    }
    
    // Convertir cola a lista para usar list_get_minimum
    t_list* lista_new = list_create();
    while (!queue_is_empty(cola_new)) {
        list_add(lista_new, queue_pop(cola_new));
    }
    
    // Encontrar el proceso más chico usando la función de la biblioteca
    t_pcb* proceso_mas_chico = (t_pcb*)list_get_minimum(lista_new, comparar_tamaño_procesos);
    
    // Remover el proceso más chico de la lista
    list_remove_element(lista_new, proceso_mas_chico);
    
    // Restaurar el resto de procesos a la cola NEW
    while (!list_is_empty(lista_new)) {
        queue_push(cola_new, list_remove(lista_new, 0));
    }
    
    list_destroy(lista_new);
    return proceso_mas_chico;
}



// ===============================================
// FUNCIONES DE GESTIÓN DE ESTIMACIÓN
// ===============================================

// Función para obtener el mejor proceso de READY sin extraerlo
t_pcb* obtener_mejor_proceso_ready() {
    if (queue_is_empty(cola_ready)) {
        return NULL;
    }
    
    // Convertir cola a lista para usar list_get_minimum sin modificar la cola
    t_list* lista_ready = list_create();
    t_queue* temp_queue = queue_create();
    
    // Copiar todos los procesos a lista temporal
    while (!queue_is_empty(cola_ready)) {
        t_pcb* proceso = queue_pop(cola_ready);
        list_add(lista_ready, proceso);
        queue_push(temp_queue, proceso); // También guardar para restaurar
    }
    
    // Encontrar el proceso con menor estimación
    t_pcb* mejor_proceso = (t_pcb*)list_get_minimum(lista_ready, comparar_estimacion_procesos);
    
    // Restaurar la cola READY
    while (!queue_is_empty(temp_queue)) {
        queue_push(cola_ready, queue_pop(temp_queue));
    }
    
    // Limpiar estructuras temporales
    list_destroy(lista_ready);
    queue_destroy(temp_queue);
    
    return mejor_proceso;
}

// ==================== PLANIFICADOR DE MEDIANO PLAZO ====================

void planificador_mediano_plazo(t_pcb* pcb) {
    // Crear estructura de datos para pasar al hilo
    t_datos_suspension* datos = malloc(sizeof(t_datos_suspension));
    datos->pid = pcb->PID;
    datos->tiempo_suspension = TIEMPO_SUSPENSION;
    
    log_info(kernel_logger, "Creando hilo de suspensión para el proceso %d", pcb->PID);
    
    // Crear hilo que manejará la suspensión de este proceso específico
    pthread_t hilo_suspension;
    if (pthread_create(&hilo_suspension, NULL, hilo_suspension_proceso, (void*)datos) != 0) {
        log_error(kernel_logger, "Error al crear hilo de suspensión para PID %d", pcb->PID);
        free(datos);
        return;
    }
    
    // Detach el hilo para que se auto-libere cuando termine
    pthread_detach(hilo_suspension);
}

void* hilo_suspension_proceso(void* arg) {
    t_datos_suspension* datos = (t_datos_suspension*)arg;
    int pid = datos->pid;
    int tiempo_suspension = datos->tiempo_suspension;
    
    log_info(kernel_logger, "Hilo de suspensión iniciado para proceso %d - esperando %d ms", 
             pid, tiempo_suspension);
    
    // Esperar el tiempo de suspensión (sin espera activa)
    usleep(tiempo_suspension * 1000);
    
    log_info(kernel_logger, "Tiempo de suspensión cumplido para proceso %d - verificando estado", pid);
    
    // Verificar si el proceso sigue bloqueado usando mutex para thread safety
    pthread_mutex_lock(&mutex_lista_blocked);
    t_pcb* pcb = buscar_proceso_en_blocked(pid);
    
    if (pcb != NULL) {
        // El proceso sigue bloqueado -> suspenderlo
        log_info(kernel_logger, "El proceso %d se suspende por exceso de tiempo bloqueado", pid);
        
        // Remover de lista_blocked
        int posicion = posicionDeProcesoEnLista(lista_blocked, pid);
        if (posicion != -1) {
            list_remove(lista_blocked, posicion);
        }
        pthread_mutex_unlock(&mutex_lista_blocked);
        
        // Agregar a lista_susp_blocked
        pthread_mutex_lock(&mutex_lista_susp_blocked);
        list_add(lista_susp_blocked, pcb);
        pthread_mutex_unlock(&mutex_lista_susp_blocked);
        
        // Cambiar estado del proceso
        cambiar_estado(pcb, SUSP_BLOCKED);
        
        // Notificar a memoria para suspender el proceso
        avisoParaMemoria(pcb->PID);
        // log_info(kernel_logger, "Suspensión del proceso %d confirmada por memoria", pcb->PID);
        
        // Activar planificador de largo plazo para potencialmente admitir nuevos procesos
        planificador_largo_plazo();
        
    } else {
        // El proceso ya no está bloqueado (fue desbloqueado antes del tiempo límite)
        pthread_mutex_unlock(&mutex_lista_blocked);
        log_info(kernel_logger, "Proceso %d ya fue desbloqueado antes del tiempo límite - hilo terminando", pid);
    }
    
    // Liberar memoria de los datos
    free(datos);
    
    log_info(kernel_logger, "Hilo de suspensión para proceso %d terminado", pid);
    return NULL;
}

t_pcb* buscar_proceso_en_blocked(int pid) {
    // NOTA: Esta función debe ser llamada CON el mutex de lista_blocked ya tomado
    for (int i = 0; i < list_size(lista_blocked); i++) {
        t_pcb* pcb = list_get(lista_blocked, i);
        if (pcb->PID == pid) {
            return pcb;
        }
    }
    return NULL;
}

int posicionDeProcesoEnLista (t_list* lista, int id) {
    int i;
    t_pcb* pcb;
    for (i=0; i<list_size(lista); i++) {
        pcb = list_get(lista,i);
        if (pcb->PID==id) return i;
    }
    return -1;
}


void agregar_a_susp_ready(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_lista_susp_blocked);
    int posicion = posicionDeProcesoEnLista(lista_susp_blocked, pcb->PID);
    if (posicion != -1) {
        list_remove(lista_susp_blocked, posicion);
    }
    pthread_mutex_unlock(&mutex_lista_susp_blocked);
    
    queue_push(cola_susp_ready, pcb);
    cambiar_estado(pcb, SUSP_READY);
    
    // log_info(kernel_logger, "## Proceso %d pasó de SUSP_BLOCKED a SUSP_READY - activando planificador de largo plazo", pcb->PID);
    
    // Activar planificador de largo plazo inmediatamente para que el proceso pueda pasar a READY
    // ya que SUSP_READY tiene prioridad sobre NEW
    planificador_largo_plazo();
}


void avisoParaMemoria (int numeroProceso) {
    //Tengo que crear de nuevo la conexion con memoria porque es efimera
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return;
    }
    
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, numeroProceso);
    t_paquete* paquete = crear_paquete(K_M_SUSPENDER_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_PROCESO_SUSPENDIDO) { 
        t_buffer* buffer_rta = recibir_buffer(socket_memoria);
        int respuesta = extraer_int_del_buffer(buffer_rta);
        eliminar_buffer(buffer_rta);
        
        if (respuesta == OK) {
            log_info(kernel_logger, "Memoria confirmó suspensión del proceso %d", numeroProceso);
        }
        else {
            log_error(kernel_logger, "Error al suspender proceso %d en memoria", numeroProceso);
        }
    } else {
        log_error(kernel_logger, "Operacion No Esperada");
    }
}

void actualizar_estimacion(t_pcb* pcb) {
    int64_t rafaga_actual = temporal_gettime(pcb->tiempo_ejecutado_cpu); // En milisegundos
    
    // Calcular nueva estimación usando aritmética de punto flotante
    double nueva_estimacion = ALFA * (double)rafaga_actual + (1.0 - ALFA) * (double)pcb->estimacion_actual;
    pcb->estimacion_actual = (int64_t)nueva_estimacion;

    log_debug(kernel_logger, "## PID: %d - Actualizando estimación -> %ld ms",
              pcb->PID, (int64_t)nueva_estimacion);
}


// ===============================================
// FUNCIONES DE MÉTRICAS Y LOGS
// ===============================================

// Función para mostrar métricas de un proceso al finalizar
void mostrar_metricas_proceso(t_pcb* pcb) {
    if (pcb == NULL) {
        log_error(kernel_logger, "Error: PCB nulo en mostrar_metricas_proceso");
        return;
    }
    
    log_info(kernel_logger, "## PID: %d - Métricas del proceso", pcb->PID);
    
    // Mostrar métricas de entradas a cada estado
    char* estado_nombres[] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSP_READY", "SUSP_BLOCKED", "EXIT"};
    for (int i = 0; i < NUM_ESTADOS; i++) {
        if (pcb->ME[i] > 0) {
            log_info(kernel_logger, "  Estado %s: %d entradas", estado_nombres[i], pcb->ME[i]);
        }
    }
    
    // Mostrar tiempos en cada estado (si están disponibles)
    for (int i = 0; i < NUM_ESTADOS; i++) {
        if (pcb->MT[i] != NULL) {
            int64_t tiempo = temporal_gettime(pcb->MT[i]);
            if (tiempo > 0) {
                log_info(kernel_logger, "  Tiempo en %s: %ld ms", estado_nombres[i], tiempo);
            }
        }    }
}

void cambiar_estado(t_pcb* pcb, t_estado nuevo_estado) {
    if (pcb == NULL) {
        log_error(kernel_logger, "Error: PCB nulo en cambiar_estado");
        return;
    }

    // Validar que el nuevo estado esté en rango válido
    if (nuevo_estado < 0 || nuevo_estado >= NUM_ESTADOS) {
        log_error(kernel_logger, "Error: Estado inválido %d para PID %d", nuevo_estado, pcb->PID);
        return;
    }

    // Obtener el estado anterior
    t_estado estado_anterior = pcb->estado_actual;
    
    // Solo hacer el cambio si es necesario
    if (estado_anterior == nuevo_estado) {
        return;
    }
    
    // Validar que el estado anterior esté en rango válido
    if (estado_anterior >= 0 && estado_anterior < NUM_ESTADOS) {
        // Detener el cronómetro del estado anterior (si existe)
        if (pcb->MT[estado_anterior] != NULL) {
            temporal_stop(pcb->MT[estado_anterior]);
        }
    }
    
    // Actualizar el estado actual del PCB
    pcb->estado_actual = nuevo_estado;
    
    // Incrementar el contador de entradas al nuevo estado
    pcb->ME[nuevo_estado]++;
    
    // Crear/reanudar cronómetro para el nuevo estado
    if (pcb->MT[nuevo_estado] == NULL) {
        pcb->MT[nuevo_estado] = temporal_create();
    } else {
        temporal_resume(pcb->MT[nuevo_estado]);
    }
    
    // Log de transición de estado
    char* estado_nombres[] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSP_READY", "SUSP_BLOCKED", "EXIT_P"};
    if (estado_anterior >= 0 && estado_anterior < NUM_ESTADOS) {
        log_cambio_estado(pcb->PID, estado_nombres[estado_anterior], estado_nombres[nuevo_estado]);
    }
}

// ===============================================
// FUNCIONES AUXILIARES DE PLANIFICACIÓN
// ===============================================

// Función comparadora para encontrar el proceso con menor tamaño
void* comparar_tamaño_procesos(void* proceso1, void* proceso2) {
    t_pcb* pcb1 = (t_pcb*)proceso1;
    t_pcb* pcb2 = (t_pcb*)proceso2;
    
    // Retorna el proceso con menor tamaño
    return (pcb1->tamanio <= pcb2->tamanio) ? proceso1 : proceso2;
}

// Función comparadora para encontrar el proceso con menor estimación
void* comparar_estimacion_procesos(void* proceso1, void* proceso2) {
    t_pcb* pcb1 = (t_pcb*)proceso1;
    t_pcb* pcb2 = (t_pcb*)proceso2;
    
    // Retorna el proceso con menor estimación
    return (pcb1->estimacion_actual <= pcb2->estimacion_actual) ? proceso1 : proceso2;
}