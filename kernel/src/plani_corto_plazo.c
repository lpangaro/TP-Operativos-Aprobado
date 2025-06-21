#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <commons/string.h>


// Variable global temporal para utilizar la función de búsqueda de CPU libre
t_cpu* cpu_libre_temp = NULL;



/**
 * @brief Busca una CPU libre. Es una función a ser llamada con dictionary_iterator().
*/
 void buscar_cpu_libre(char* key, void* value) {
    t_cpu* cpu = (t_cpu*) value;
    if (cpu->pcb == NULL) {
        cpu_libre_temp = cpu;
    }
}


void planificador_corto_plazo(){
    t_pcb* pcb = NULL;
    
    // ----- 1. Verificar si hay procesos en READY esperando a poder ejecutar -----

    // 1.1 No hay procesos en la cola READY -> No hay nada que hacer, return
    if(queue_is_empty(cola_ready)){
        return;
    }

    // 1.2 Hay procesos en la cola READY -> Obtengo el próximo a ejecutar según algoritmo (FIFO o SJF/SRT)
    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0) {
        pcb = siguiente_exec_fifo();
    } else {
        pcb = siguiente_exec_sjf(); // Aplica para SJF y SRT
    }

    // ----- 2. Buscar CPU libre -----
    dictionary_iterator(cpus, buscar_cpu_libre); // Si hay CPU libre, se guarda en cpu_libre_temp

    // 2.1 Hay CPU libre
    if(cpu_libre_temp) {

        cambiar_estado(pcb, EXEC);
        pcb->tiempo_ejecutado = temporal_create();
        cpu_libre_temp->pcb = pcb; // Se cambia la referencia de la CPU actual al nuevo proceso a ejecutar

        t_buffer* buffer = crear_buffer();
        cargar_int_al_buffer(buffer, pcb->PID);
        cargar_int_al_buffer(buffer, pcb->PC);

        t_paquete* paquete = crear_paquete(K_CPU_EXEC_PROCESO, buffer);
        enviar_paquete(paquete, cpu_libre->socket_dispatch);

        return;
    } else {
        // 2.2 No hay CPU libre

        // 2.2.1. FIFO o SJF: Toca esperar
        if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0 || strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0){
            return;
        } else {

        // 2.2.2 SRT: Se desaloja

            // PROTOCOLO DE DESALOJO
            // 1. Necesito estimación de ráfaga de proceso a ejecutar (pcb->estimacion_actual)
            // 2. Necesito estimación de ráfaga restante de los procesos en ejecución
            
            int cpu_count = dictionary_size(cpus); // Cantidad de CPUs conectadas
            t_list* cpu_ids = dictionary_keys(cpus); // Retorna IDs de CPUs conectadas
            
            // Inicializo lista de ráfagas restantes
            int64_t rafaga_restante[cpu_count];
            for(int i=0; i<=cpu_count; i++){
                rafaga_restante[i] = 0;
            }

            for(int i=0; i<=cpu_count; i++){
                int cpu_id = list_get(cpu_ids, i);
                t_cpu* cpu = dictionary_get(cpus, cpu_id);

                rafaga_restante = cpu->pcb->estimacion_actual - cpu->pcb->tiempo_ejecutado; // En milisegundos
            }

            // Para cada pcb, obtengo la ráfaga restante de "siguiente_rafaga - tiempo_que_ejecutó" (ej. estimé 5, pasaron 3, le quedan 2. es el estimado)
        // 3. Comparo ráfagas y determino si la ráfaga de mayor duración es de un proceso ejecutando
            // 3.1. Es mayor:
                // Envío petición de desalojo a CPU (a través de socket Interrupt)
                // Espero respuesta de proceso desalojado
                // Envío t_paquete K_CPU_EXEC_PROCESO
            // 3.2. Es menor:
                // No desalojo. Toca esperar, return

        verificar_desalojo_srt(pcb);
        t_cpu cpu_a_desalojar = NULL; // WIP placeholder
        desalojar_proceso(cpu_a_desalojar, pcb); // Envía petición a CPU y aguarda respuesta de desalojo OK

        }

    }
}


t_pcb* siguiente_exec_fifo() {
    if (queue_is_empty(cola_ready)) {
        return NULL;
    }
    
    t_pcb* pcb = queue_pop(cola_ready);
    return pcb;
}


t_pcb* siguiente_exec_sjf() {
    if (queue_is_empty(cola_ready)) {
        return NULL;
    }
    log_debug(kernel_logger, "## SJF: Cola READY tiene %d procesos", queue_size(cola_ready));
    
    // Convertir cola a lista para usar list_get_minimum
    t_list* lista_ready = list_create();
    while (!queue_is_empty(cola_ready)) {
        t_pcb* proceso = queue_pop(cola_ready);
        log_debug(kernel_logger, "## SJF: Proceso PID %d con estimación %ld en READY", 
                 proceso->PID, proceso->estimacion_actual);
        list_add(lista_ready, proceso);
    }
    
    // Encontrar el proceso con menor estimación usando la función de la biblioteca
    t_pcb* proceso_menor_estimacion = (t_pcb*)list_get_minimum(lista_ready, comparar_estimacion_procesos);
    
    log_info(kernel_logger, "## SJF: Seleccionado PID %d con estimación %ld", 
             proceso_menor_estimacion->PID, proceso_menor_estimacion->estimacion_actual);
    
    // Remover el proceso seleccionado de la lista
    list_remove_element(lista_ready, proceso_menor_estimacion);
    
    // Restaurar el resto de procesos a la cola READY
    while (!list_is_empty(lista_ready)) {
        queue_push(cola_ready, list_remove(lista_ready, 0));
    }
    
    list_destroy(lista_ready);    return proceso_menor_estimacion;
}



// Funciones SRT (Shortest Remaining Time) para desalojo
bool verificar_desalojo_srt(t_pcb* nuevo_proceso) {
    if (nuevo_proceso == NULL) {
        return false;
    }
    
    // Buscar la CPU con el proceso que tiene mayor tiempo restante
    t_cpu* cpu_desalojar = encontrar_cpu_con_mayor_tiempo_restante();
    
    if (cpu_desalojar == NULL || cpu_desalojar->pcb == NULL) {
        return false; // No hay CPUs ocupadas para desalojar
    }
    
    int tiempo_restante_actual = calcular_tiempo_restante(cpu_desalojar->pcb);
    
    // Si el nuevo proceso tiene menor estimación que el tiempo restante del proceso actual
    if (nuevo_proceso->estimacion_actual < tiempo_restante_actual) {
        log_info(kernel_logger, "## SRT: Desalojando PID %d (tiempo restante: %d) por PID %d (estimación: %ld)", 
                 cpu_desalojar->pcb->PID, tiempo_restante_actual, 
                 nuevo_proceso->PID, nuevo_proceso->estimacion_actual);
        
        desalojar_proceso(cpu_desalojar, nuevo_proceso);
        return true;
    }
    
    return false;
}

t_cpu* encontrar_cpu_con_mayor_tiempo_restante() {
    t_cpu* cpu_mayor_tiempo = NULL;
    int mayor_tiempo_restante = -1;
    
    void buscar_mayor_tiempo(char* key, void* value) {
        t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL) {
            int tiempo_restante = calcular_tiempo_restante(cpu->pcb);
            if (tiempo_restante > mayor_tiempo_restante) {
                mayor_tiempo_restante = tiempo_restante;
                cpu_mayor_tiempo = cpu;
            }
        }
    }
    
    dictionary_iterator(cpus, buscar_mayor_tiempo);
    return cpu_mayor_tiempo;
}

int calcular_tiempo_restante(t_pcb* pcb) {
    if (pcb == NULL || pcb->tiempo_ejecutado == NULL) {
        return 0;
    }
    
    int64_t tiempo_ejecutado = temporal_gettime(pcb->tiempo_ejecutado);
    int64_t tiempo_restante = pcb->estimacion_actual - tiempo_ejecutado;
    
    return (tiempo_restante > 0) ? (int)tiempo_restante : 0;
}

void desalojar_proceso(t_cpu* cpu_a_desalojar, t_pcb* nuevo_proceso) {
 
    t_pcb* proceso_desalojado = cpu_a_desalojar->pcb;
    
    log_info(kernel_logger, "## SRT: Enviando interrupción a CPU para desalojar PID %d", 
             proceso_desalojado->PID);
    
    // Enviar interrupción a la CPU
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, 1); // Señal de interrupción
    
    t_paquete* paquete = crear_paquete(K_CPU_INTERRUPT_PROCESO, buffer);
    enviar_paquete(paquete, cpu_a_desalojar->socket_interrupt);

    // Cambiar el estado del proceso desalojado a READY
    cambiar_estado(proceso_desalojado, READY);
    
    // Actualizar la estimación del proceso desalojado
    actualizar_estimacion(proceso_desalojado);
    
    // Encolar el proceso desalojado de nuevo en READY
    queue_push(cola_ready, proceso_desalojado);
    
    // Asignar el nuevo proceso a la CPU
    cpu_a_desalojar->pcb = nuevo_proceso;
    
    // Cambiar el estado del nuevo proceso a EXEC
    cambiar_estado(nuevo_proceso, EXEC);
    
    // Iniciar la rafaga del nuevo proceso
    nuevo_proceso->rafaga = temporal_create();

    log_info(kernel_logger, "## SRT: Proceso PID %d en EXEC, reemplazando a PID %d", 
             nuevo_proceso->PID, proceso_desalojado->PID);
    
}
