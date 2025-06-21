#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <commons/string.h>


/**
 * @brief Inicializa el PCB del proceso, cambiar su estado a NEW (lo crea) y lo agrega a la cola NEW
 * @param pid Process ID
 * @param archivo El nombre del archivo que contiene el pseudocódigo
 * @param tamanio El tamaño en memoria que tendrá el proceso
*/
void crear_proceso(int pid, char* archivo, int tamanio) {
    // Inicializa PCB
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    
    nuevo_pcb->PID = pid;
    nuevo_pcb->PC = 0;
    nuevo_pcb->estimacion_actual = ESTIMACION_INICIAL;
    nuevo_pcb->archivo = strdup(archivo);
    nuevo_pcb->tamanio = tamanio;
    nuevo_pcb->rafaga = NULL;

    for (int i = 0; i < NUM_ESTADOS; i++) {
        nuevo_pcb->ME[i] = 0;
        nuevo_pcb->MT[i] = NULL;
    }

    // Inicializa estado como NEW
    nuevo_pcb->estado_actual = NEW;
    cambiar_estado(nuevo_pcb, NEW);

    // Agrega el proceso a la cola NEW
    queue_push(cola_new, nuevo_pcb);
}



// ===============================================
// PLANIFICADORES
// ===============================================

void planificador_largo_plazo(){
    t_pcb* pcb = NULL;

    if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
        pcb = siguiente_ready_fifo();
    } else if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
        pcb = siguiente_ready_pmcp();
    }

    if (pcb == NULL) {
        return;
    }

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
        queue_push(cola_ready, pcb);
        
        eliminar_buffer(buffer_resp);
    } else if (cod_op == M_K_RESPUESTA_ERROR) {
        t_buffer* buffer_resp = recibir_buffer(socket_memoria);
        char* mensaje_error = extraer_string_del_buffer(buffer_resp);
        
        log_error(kernel_logger, "Error al crear el proceso: %s", mensaje_error);
        
        // Si hay error, devolver el proceso a NEW
        queue_push(cola_new, pcb);

        free(mensaje_error);
        eliminar_buffer(buffer_resp);
    }

    planificador_corto_plazo();
}

t_pcb* siguiente_ready_fifo() {
    if (!queue_is_empty(cola_new)) {
        t_pcb* pcb = queue_pop(cola_new);
        return pcb;
    }
    return NULL;
}

t_pcb* siguiente_ready_pmcp() {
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
    
    // WIP primero debe comprobarse si hay procesos en ready.
        // si no hay, termina el plani de corto
        // si hay, preguntar por CPU libre.
        // si hay CPU libre, se manda proceso a ejecutar.
        // si no hay CPU libre y el algoritmo es SRT, "t_pcb* que_proceso_desalojar()"
        // una vez obtenido el proceso a desalojar, se envia peticion a la CPU para que desaloje
        // se espera respuesta de la CPU de que el proceso fue desalojado, y se manda proceso a ejecutar
        // si hay, hay decidir según algoritmo cuál debería ir a ejecutar.

    // 1. Verificar si hay procesos en READY esperando a poder ejecutar
        // 1.1 No hay procesos en la cola READY -> return
        // 1.2 Hay procesos en la cola READY -> continue
    // 2. Buscar CPU libre
        // 2.1 Hay CPU libre
            // Se llama a siguiente_exec() segun algoritmo (FIFO o SJF, porque SJF/SRT en este caso son lo mismo)
        // 2.2 No hay CPU libre
            // 2.2.1 FIFO o SJF
                // toca esperar, return
            // 2.2.2 SRT
                // Se llama a siguiente_exec_srt() para saber qué proceso de la cola READY va a ejecutar
                // Se llama a desalojar_proceso() (envía petición a la CPU )
                // process to exec


    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0) {
        pcb = siguiente_exec_fifo();
    } else if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0) {
        pcb = siguiente_exec_sjf();
    } else {
        log_error(kernel_logger, "Algoritmo de planificación no reconocido: %s", ALGORITMO_CORTO_PLAZO);
        return;
    }

    dictionary_iterator(cpus, buscar_cpu_libre);
    
    if (cpu_libre_temp == NULL) {
        if (strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
            if (verificar_desalojo_srt(pcb)) {
                log_info(kernel_logger, "## SRT: Desalojo iniciado, el scheduler será llamado cuando se libere la CPU");
                return;
            }
        }
        
        // Si no hay CPU libre y no se puede hacer desalojo, devolver el proceso a READY
        if (pcb != NULL) {
            log_info(kernel_logger, "No hay CPU libre disponible, proceso PID %d permanece en READY", pcb->PID);
            queue_push(cola_ready, pcb);
        }
        return;
    }
    
    if (pcb == NULL) {
        return; // No hay procesos en READY
    }

    // Ejecutar el proceso en la CPU libre
    cambiar_estado(pcb, EXEC);
    pcb->rafaga = temporal_create();
    cpu_libre->pcb = pcb;

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->PID);
    cargar_int_al_buffer(buffer, pcb->PC);

    t_paquete* paquete = crear_paquete(K_CPU_EXEC_PROCESO, buffer);    enviar_paquete(paquete, cpu_libre->socket_dispatch);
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


// ===============================================
// FUNCIONES SRT (SHORTEST REMAINING TIME)
// ===============================================






/*
Cuando ingresa un proceso a READY, con algoritmo SRT, quiero:
- Saber si hay al menos una CPU libre
- Si hay una libre, manda a ejecutar ahí. Si no, se activa protocolo DESALOJO SRT
- Saber la próxima ráfaga de CPU del proceso que acaba de ingresar a READY
- Saber, para cada CPU, la ráfaga restante de CPU de cada proceso en ejecución
- Loop? para cada CPU. Si la ráfaga del proceso ingresante es mayor, pregunto a la siguiente CPU.
- Si no encuentra ninguna CPU que esté ejecutando un proceso al que le quede menos ráfaga que la que acaba de ingresar, no se desaloja a nadie.
- Si encuentra un proceso para desalojar (ráfaga de CPU del proceso ejecutando > ráfaga de CPU del proceso ingresante), se envía petición a CPU de desalojo.
- Se espera respuesta de CPU de proceso desalojado, y se envía petición de ejecución de proceso (supongo que ya existe una syscall así)

*/


t_pcb* siguiente_exec_srt() {
    if (queue_is_empty(cola_ready)) {
        return NULL;
    }

    log_debug(kernel_logger, "## SRT: Cola READY tiene %d procesos", queue_size(cola_ready));

    // Convertir cola a lista temporal para buscar el menor
    t_list* lista_ready = list_create();
    while (!queue_is_empty(cola_ready)) {
        t_pcb* proceso = queue_pop(cola_ready);
        log_debug(kernel_logger, "## SRT: Proceso PID %d con estimación %ld en READY", 
                 proceso->PID, proceso->estimacion_actual);
        list_add(lista_ready, proceso);
    }

    // Encontrar el proceso con menor estimación de la cola
    t_pcb* proceso_menor_estimacion = (t_pcb*)list_get_minimum(lista_ready, comparar_estimacion_procesos);

    log_info(kernel_logger, "## SRT: Candidato PID %d con estimación %ld", 
             proceso_menor_estimacion->PID, proceso_menor_estimacion->estimacion_actual);

    // Evaluar si hay algún proceso en ejecución con mayor tiempo restante
    int cpu_id_a_desalojar = -1;
    int64_t tiempo_candidato = proceso_menor_estimacion->estimacion_actual;

    for (int i = 0; i < cantidad_cpus; i++) {
        t_cpu* cpu = cpus_en_uso[i];
        if (cpu->proceso_en_ejecucion != NULL) {
            t_pcb* p_actual = cpu->proceso_en_ejecucion;
            int64_t tiempo_ejecutado = temporal_gettime(p_actual->tiempo_en_ejecucion);
            int64_t tiempo_restante = p_actual->estimacion_actual - tiempo_ejecutado;

            log_debug(kernel_logger, "## SRT: CPU %d ejecutando PID %d con tiempo restante %ld", 
                      cpu->id, p_actual->PID, tiempo_restante);

            if (tiempo_restante > tiempo_candidato) {
                cpu_id_a_desalojar = cpu->id;
                break;  // Desaloja el primero que tenga más tiempo restante
            }
        }
    }

    // Restaurar los procesos a la cola READY excepto el candidato
    list_remove_element(lista_ready, proceso_menor_estimacion);
    while (!list_is_empty(lista_ready)) {
        queue_push(cola_ready, list_remove(lista_ready, 0));
    }
    list_destroy(lista_ready);

    if (cpu_id_a_desalojar != -1) {
        log_info(kernel_logger, "## SRT: Desalojo solicitado al CPU %d", cpu_id_a_desalojar);
        avisar_cpu_desalojo(cpu_id_a_desalojar);
        return NULL;  // No se planifica nada aún, se espera el desalojo
    }

    return proceso_menor_estimacion;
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
    if (pcb == NULL || pcb->rafaga == NULL) {
        return 0;
    }
    
    int64_t tiempo_ejecutado = temporal_gettime(pcb->rafaga);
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

void actualizar_estimacion(t_pcb* pcb) {
    int64_t rafaga_actual = temporal_gettime(pcb->rafaga);
    
    // Calcular nueva estimación usando aritmética de punto flotante
    double nueva_estimacion = ALFA * (double)rafaga_actual + (1.0 - ALFA) * (double)pcb->estimacion_actual;
    pcb->estimacion_actual = (int64_t)nueva_estimacion;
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
        log_info(kernel_logger, "## (%d) Pasa del estado %s al estado %s", 
                 pcb->PID, estado_nombres[estado_anterior], estado_nombres[nuevo_estado]);
    } else {
        log_info(kernel_logger, "## (%d) Inicializado en estado %s", 
                 pcb->PID, estado_nombres[nuevo_estado]);    }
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

