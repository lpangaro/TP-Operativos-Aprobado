#include "../../include/kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <commons/string.h>



// ---------------------------------------- FUNCION PRINCIPAL -----------------------------------------

void planificador_largo_plazo(){
    t_pcb* pcb = NULL;

    // Notificar a memoria para reanudar el proceso (moverlo de SWAP a memoria principal)
    //Tengo que crear de nuevo la conexion con memoria porque es efimera
    int socket_memoria_largo_plazo = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria_largo_plazo == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return;
    }
    
    // Prioridad 1: Procesos en SUSP_READY (tienen prioridad sobre NEW)
    pthread_mutex_lock(&mutex_cola_susp_ready);
    if (!queue_is_empty(cola_susp_ready)) {
        pcb = queue_pop(cola_susp_ready);
        pthread_mutex_unlock(&mutex_cola_susp_ready);
        
        log_debug(kernel_logger, "Planificador Largo Plazo: Seleccionando proceso de SUSP_READY - PID: %d", pcb->PID);
        
        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pcb->PID);
        t_paquete* paquete = crear_paquete(K_M_REANUDAR_PROCESO, buffer);
        enviar_paquete(paquete, socket_memoria_largo_plazo);
        
        int cod_op = recibir_operacion(socket_memoria_largo_plazo);
        if (cod_op == M_K_PROCESO_REANUDADO) {

            t_buffer* buffer_rta = recibir_buffer(socket_memoria_largo_plazo);
            int se_pudo_reanudar = extraer_int_del_buffer(buffer_rta);
            eliminar_buffer(buffer_rta);

            if (se_pudo_reanudar == true) {
                log_debug(kernel_logger, "Proceso %d reanudado exitosamente desde SWAP", pcb->PID);
                
                // Reset memoria_llena flag when a process is successfully resumed
                memoria_llena = false;
                
                // Cambiar estado a READY y agregarlo a la cola READY
                cambiar_estado(pcb, READY);
                pthread_mutex_lock(&mutex_cola_ready);
                queue_push(cola_ready, pcb);
                pthread_mutex_unlock(&mutex_cola_ready);
            }
            else {
                log_error(kernel_logger, "Error al reanudar proceso %d desde SWAP", pcb->PID);
                // En caso de error, volver a encolar en SUSP_READY
                pthread_mutex_lock(&mutex_cola_susp_ready);
                queue_push(cola_susp_ready, pcb);
                pthread_mutex_unlock(&mutex_cola_susp_ready);
            }
            
            
        } else {
            log_error(kernel_logger, "Operacion No Esperada");

        }
        
        // Close the ephemeral connection
        close(socket_memoria_largo_plazo);
        return;
    } else {
        pthread_mutex_unlock(&mutex_cola_susp_ready);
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

    log_debug(kernel_logger, "Planificador Largo Plazo: Seleccionando proceso de NEW - PID: %d", pcb->PID);

    t_buffer* buffer = crear_buffer(); 
    cargar_string_al_buffer(buffer, pcb->archivo);
    //printf("\nNOMBRE DEL ARCHIVO: %s\n", pcb->archivo);

    cargar_int_al_buffer(buffer, pcb->tamanio);
    cargar_int_al_buffer(buffer, pcb->PID);

    log_debug(kernel_logger, "PLANI LARGO PLAZO: Quiero iniciar proceso %d con tamaño %d, le pregunto a Memoria si se puede", pcb->PID, pcb->tamanio);
    
    t_paquete* paquete = crear_paquete(K_M_INIT_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria_largo_plazo);

    int cod_op = recibir_operacion(socket_memoria_largo_plazo);
    if (cod_op == M_K_INIT_PROCESO_OK) {
        t_buffer* buffer_resp = recibir_buffer(socket_memoria_largo_plazo);
        log_debug(kernel_logger, "Memoria aceptó la creación del proceso");
        
        // Reset memoria_llena flag on successful process initialization
        memoria_llena = false;
        
        cambiar_estado(pcb, READY);
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        
        eliminar_buffer(buffer_resp);
    } else if (cod_op == M_K_RESPUESTA_ERROR) {
        t_buffer* buffer_resp = recibir_buffer(socket_memoria_largo_plazo);
        char* mensaje_error = extraer_string_del_buffer(buffer_resp);
        
        log_warning(kernel_logger, "No se puede crear el proceso: %s", mensaje_error);
        
        // Set memoria_llena flag when memory reports insufficient space
        memoria_llena = true;
        
        // Si hay error, devolver el proceso a NEW
        pthread_mutex_lock(&mutex_cola_new);
        queue_push(cola_new, pcb);
        pthread_mutex_unlock(&mutex_cola_new);

        free(mensaje_error);
        eliminar_buffer(buffer_resp);
    }
    
    // Close the ephemeral connection
    close(socket_memoria_largo_plazo);
}


// ---------------------------------------- FUNCIONES AUXILIARES -----------------------------------------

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