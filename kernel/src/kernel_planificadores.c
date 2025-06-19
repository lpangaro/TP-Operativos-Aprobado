#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <commons/string.h>

// Mutex
pthread_mutex_t mutex_planificacion;
pthread_mutex_t mutex_proceso_en_ejecucion;

// Estructuras
t_pcb* proceso_en_ejecucion = NULL;

time_t obtener_timestamp_actual() {
    char* timestamp = temporal_get_string_time("%s");
    time_t t = (time_t)atoi(timestamp);
    free(timestamp);
    return t;
}

long obtener_timestamp_milisegundos() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void cambiar_estado_proceso(t_pcb* pcb, t_estado nuevo_estado) {
    // Calcular tiempo en el estado anterior si no es el primer cambio
    if (pcb->timestamp_entrada_estado_actual != 0) {
        long tiempo_actual = obtener_timestamp_milisegundos();
        long tiempo_en_estado = tiempo_actual - pcb->timestamp_entrada_estado_actual;
        pcb->MT[pcb->estado_actual] += tiempo_en_estado;
    }
    
    // Cambiar al nuevo estado
    t_estado estado_anterior = pcb->estado_actual;
    pcb->estado_actual = nuevo_estado;
    pcb->ME[nuevo_estado]++;
    pcb->timestamp_entrada_estado_actual = obtener_timestamp_milisegundos();
    
    // Log de transición de estado
    char* estado_nombres[] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSP_READY", "SUSP_BLOCKED", "EXIT"};
    log_info(kernel_logger, "## (%d) Pasa del estado %s al estado %s", 
             pcb->PID, estado_nombres[estado_anterior], estado_nombres[nuevo_estado]);
}

t_pcb* crear_pcb(char* archivo, int tamanio) {
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    
    nuevo_pcb->PID = proximo_pid++;
    nuevo_pcb->PC = 0;
    nuevo_pcb->archivo = strdup(archivo);
    nuevo_pcb->tamanio = tamanio;
    nuevo_pcb->estado_actual = NEW;
    nuevo_pcb->estimacion_actual = ESTIMACION_INICIAL; // Usar estimación inicial de config

    for (int i = 0; i < NUM_ESTADOS; i++) {
        nuevo_pcb->ME[i] = 0;
        nuevo_pcb->MT[i] = 0;
    }    // Inicializar timestamp al momento de creación
    nuevo_pcb->timestamp_entrada_estado_actual = obtener_timestamp_milisegundos();
    nuevo_pcb->ME[NEW] = 1;
    
    // Inicializar campos para SRT
    nuevo_pcb->tiempo_inicio_ejecucion = 0;
    nuevo_pcb->tiempo_ejecutado_actual = 0;

    log_info(kernel_logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo_pcb->PID);
    return nuevo_pcb;
}

void agregar_a_new(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);
}

t_pcb* siguiente_fifo() {
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* pcb = NULL;
    if (!queue_is_empty(cola_ready)) {
        pcb = queue_pop(cola_ready);
    }
    pthread_mutex_unlock(&mutex_cola_ready);
    return pcb;
}

t_pcb* siguiente_sjf() {
    pthread_mutex_lock(&mutex_cola_ready);
    
    if (queue_is_empty(cola_ready)) {
        pthread_mutex_unlock(&mutex_cola_ready);
        return NULL;
    }
    
    t_list* lista_ready = list_create();

    while (!queue_is_empty(cola_ready)) {
        list_add(lista_ready, queue_pop(cola_ready));
    }

    if (list_is_empty(lista_ready)) {
        pthread_mutex_unlock(&mutex_cola_ready);
        list_destroy(lista_ready);
        return NULL;
    }

    t_pcb* mejor = list_get(lista_ready, 0);
    for (int i = 1; i < list_size(lista_ready); i++) {
        t_pcb* candidato = list_get(lista_ready, i);
        if (candidato->estimacion_actual < mejor->estimacion_actual) {
            mejor = candidato;
        }
    }

    list_remove_element(lista_ready, mejor);
    for (int i = 0; i < list_size(lista_ready); i++) {
        t_pcb* resto = list_get(lista_ready, i);
        queue_push(cola_ready, resto);
    }

    list_destroy(lista_ready);
    pthread_mutex_unlock(&mutex_cola_ready);    return mejor;
}

t_pcb* siguiente_srt() {
    // SRT usa la misma lógica que SJF para seleccionar el proceso con menor estimación
    // La diferencia está en la verificación de desalojo que se hace en despachar_a_cpu()
    return siguiente_sjf();
}

t_pcb* obtener_siguiente_ready() {
    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0)
        return siguiente_fifo();
    else if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0)
        return siguiente_sjf();
    else if (strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0)
        return siguiente_srt(); // SRT usa su propia función
    else {
        log_error(kernel_logger, "Algoritmo de planificación no reconocido: %s", ALGORITMO_CORTO_PLAZO);
        return NULL;
    }
}

void mover_a_ready() {
    // Esta función se llama cuando un proceso se puede mover de NEW a READY
    // Ahora usa el planificador de largo plazo
    planificador_largo_plazo();
}


void despachar_a_cpu() {
    t_pcb* pcb = obtener_siguiente_ready();
    if (pcb == NULL) {
        return; // No hay procesos en READY
    }
    
    // NO verificar desalojo aquí - ya se hizo cuando el proceso llegó a READY
    // SJF sin desalojo nunca hace preemption
    // SRT con desalojo solo hace preemption cuando llega un nuevo proceso a READY

    int socket_libre = -1;
    t_cpu* cpu_libre = NULL;

    void buscar_cpu_libre(char* key, void* value) {
        t_cpu* cpu = (t_cpu*) value;
        if (cpu->pcb == NULL && socket_libre == -1) {
            socket_libre = cpu->socket_dispatch;
            cpu_libre = cpu;
        }
    }

    pthread_mutex_lock(&mutex_cpus);
    dictionary_iterator(cpus, buscar_cpu_libre);
    pthread_mutex_unlock(&mutex_cpus);    if (socket_libre == -1 || cpu_libre == NULL) {
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        return;    }    cpu_libre->pcb = pcb;

    cambiar_estado_proceso(pcb, EXEC);
    
    // Registrar tiempo de inicio de ejecución para SRT
    pcb->tiempo_inicio_ejecucion = obtener_timestamp_milisegundos();
    pcb->tiempo_ejecutado_actual = 0;

    proceso_en_ejecucion = pcb;

    enviar_peticion_cpu(socket_libre, pcb->PID, pcb->PC);
}

void enviar_peticion_cpu(int socket, int PID, int PC) {
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, PID);
    cargar_int_al_buffer(buffer, PC);

    t_paquete* paquete = crear_paquete(K_CPU_EXEC_PROCESO, buffer);
    enviar_paquete(paquete, socket);
}

void actualizar_estimacion(t_pcb* pcb, int tiempo_real) {
    double anterior = pcb->estimacion_actual;
    pcb->estimacion_actual = ALFA * tiempo_real + (1 - ALFA) * anterior;
}

void manejar_fin_burst_cpu(t_pcb* pcb, int tiempo_ejecutado) {
    if (pcb == NULL) {
        log_error(kernel_logger, "PCB nulo en manejar_fin_burst_cpu");
        return;
    }
}

void cargar_double_al_buffer(t_buffer* un_buffer, double valor) {
    agregar_a_buffer(un_buffer, &valor, sizeof(double));
}

void cargar_time_t_al_buffer(t_buffer* un_buffer, time_t tiempo) {
    agregar_a_buffer(un_buffer, &tiempo, sizeof(time_t));
}

// ==================== PLANIFICADOR DE LARGO PLAZO ====================

void planificador_largo_plazo() {
    // Esta función será llamada cuando hay procesos esperando en NEW
    // y cuando se libera memoria
    intentar_mover_procesos_a_ready();
}

void intentar_mover_procesos_a_ready() {
    // Primero verificar procesos SUSP_READY (tienen prioridad)
    pthread_mutex_lock(&mutex_cola_ready);
    bool hay_susp_ready = !queue_is_empty(cola_susp_ready);
    pthread_mutex_unlock(&mutex_cola_ready);      while (hay_susp_ready) {
        pthread_mutex_lock(&mutex_cola_ready);
        if (!queue_is_empty(cola_susp_ready)) {
            t_pcb* pcb = queue_pop(cola_susp_ready);
            pthread_mutex_unlock(&mutex_cola_ready);
            
            // Usar la función que verifica SRT
            agregar_a_ready_y_verificar_srt(pcb);
            
            pthread_mutex_lock(&mutex_cola_ready);
        }
        hay_susp_ready = !queue_is_empty(cola_susp_ready);
        pthread_mutex_unlock(&mutex_cola_ready);
    }
    
    // Luego verificar procesos NEW solo si SUSP_READY está vacía
    pthread_mutex_lock(&mutex_cola_new);
    bool hay_procesos_new = !queue_is_empty(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);
    
    while (hay_procesos_new) {
        t_pcb* pcb_a_mover = NULL;
        
        if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
            pcb_a_mover = obtener_siguiente_new_fifo();
        } else if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
            pcb_a_mover = obtener_siguiente_new_pmcp();
        }
        
        if (pcb_a_mover == NULL) {
            break; // No hay más procesos que se puedan mover
        }
        
        // Intentar inicializar en memoria
        socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
        if (socket_memoria == -1) {
            log_error(kernel_logger, "Fallo al conectar con Memoria");
            // Reinsertar el proceso en NEW
            pthread_mutex_lock(&mutex_cola_new);
            queue_push(cola_new, pcb_a_mover);
            pthread_mutex_unlock(&mutex_cola_new);
            break;
        }
          t_buffer* buffer = crear_buffer();
        cargar_string_al_buffer(buffer, pcb_a_mover->archivo);
        cargar_int_al_buffer(buffer, pcb_a_mover->tamanio); // Usar tamaño del PCB
        cargar_int_al_buffer(buffer, pcb_a_mover->PID);
        
        t_paquete* paquete = crear_paquete(K_M_INIT_PROCESO, buffer);
        enviar_paquete(paquete, socket_memoria);
        
        int cod_op = recibir_operacion(socket_memoria);          if (cod_op == M_K_INIT_PROCESO_OK) {
            // Éxito: mover a READY
            agregar_a_ready_y_verificar_srt(pcb_a_mover);
            
            // Verificar si hay más procesos
            pthread_mutex_lock(&mutex_cola_new);
            hay_procesos_new = !queue_is_empty(cola_new);
            pthread_mutex_unlock(&mutex_cola_new);
        } else {
            // Error: no hay memoria, reinsertar en NEW
            pthread_mutex_lock(&mutex_cola_new);
            queue_push(cola_new, pcb_a_mover);
            pthread_mutex_unlock(&mutex_cola_new);
            break;
        }
        
        liberar_conexion(socket_memoria);
    }
}

t_pcb* obtener_siguiente_new_fifo() {
    pthread_mutex_lock(&mutex_cola_new);
    t_pcb* pcb = NULL;
    if (!queue_is_empty(cola_new)) {
        pcb = queue_pop(cola_new);
    }
    pthread_mutex_unlock(&mutex_cola_new);
    return pcb;
}

t_pcb* obtener_siguiente_new_pmcp() {
    pthread_mutex_lock(&mutex_cola_new);
    
    if (queue_is_empty(cola_new)) {
        pthread_mutex_unlock(&mutex_cola_new);
        return NULL;
    }
    
    // Convertir cola a lista para poder ordenar
    t_list* lista_new = list_create();
    while (!queue_is_empty(cola_new)) {
        list_add(lista_new, queue_pop(cola_new));
    }
    
    // Encontrar el proceso más chico (por tamaño)
    t_pcb* mas_chico = list_get(lista_new, 0);
    for (int i = 1; i < list_size(lista_new); i++) {
        t_pcb* candidato = list_get(lista_new, i);
        // Usar el tamaño real del proceso
        if (candidato->tamanio < mas_chico->tamanio) {
            mas_chico = candidato;
        }
    }
    
    // Remover el más chico y devolver el resto a la cola
    list_remove_element(lista_new, mas_chico);
    for (int i = 0; i < list_size(lista_new); i++) {
        queue_push(cola_new, list_get(lista_new, i));
    }
    
    list_destroy(lista_new);
    pthread_mutex_unlock(&mutex_cola_new);
    
    return mas_chico;
}

// ==================== SRT (SHORTEST REMAINING TIME) ====================

// Función auxiliar para agregar un proceso a READY y verificar preemption en SRT
void agregar_a_ready_y_verificar_srt(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);
    
    cambiar_estado_proceso(pcb, READY);
    
    // Solo verificar desalojo si es SRT
    if (strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
        verificar_desalojo_srt(pcb);
    }
}

void verificar_desalojo_srt(t_pcb* nuevo_proceso) {
    if (strcmp(ALGORITMO_CORTO_PLAZO, "SRT") != 0) {
        return; // Solo aplicar en SRT
    }
    
    // Buscar si hay algún proceso en ejecución con tiempo restante mayor
    t_cpu* cpu_a_desalojar = NULL;
    t_pcb* pcb_en_ejecucion = NULL;
    double tiempo_restante_proceso_ejecutando = 0.0;
    
    void buscar_proceso_a_desalojar(char* key, void* value) {
        t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL) {
            pcb_en_ejecucion = cpu->pcb;
            
            // Calcular tiempo restante del proceso en ejecución
            if (pcb_en_ejecucion->tiempo_inicio_ejecucion > 0) {
                long tiempo_actual = obtener_timestamp_milisegundos();
                int tiempo_ejecutado_actual = (int)(tiempo_actual - pcb_en_ejecucion->tiempo_inicio_ejecucion);
                tiempo_restante_proceso_ejecutando = pcb_en_ejecucion->estimacion_actual - tiempo_ejecutado_actual;            } else {
                tiempo_restante_proceso_ejecutando = pcb_en_ejecucion->estimacion_actual;
            }
            
            // Si el nuevo proceso tiene menor tiempo estimado que el tiempo restante del actual
            if (nuevo_proceso->estimacion_actual < tiempo_restante_proceso_ejecutando) {
                cpu_a_desalojar = cpu;
            }
        }
    }
    
    pthread_mutex_lock(&mutex_cpus);
    dictionary_iterator(cpus, buscar_proceso_a_desalojar);
    pthread_mutex_unlock(&mutex_cpus);
      if (cpu_a_desalojar != NULL) {
        // Desalojar el proceso
        t_pcb* pcb_desalojado = cpu_a_desalojar->pcb;
        log_info(kernel_logger, "## (%d) - Desalojado por algoritmo SRT", pcb_desalojado->PID);
        
        // Calcular tiempo ejecutado del proceso desalojado y actualizar su estimación
        if (pcb_desalojado->tiempo_inicio_ejecucion > 0) {
            long tiempo_actual = obtener_timestamp_milisegundos();
            int tiempo_ejecutado = (int)(tiempo_actual - pcb_desalojado->tiempo_inicio_ejecucion);
            if (tiempo_ejecutado > 0) {
                // Actualizar estimación con el tiempo parcial ejecutado
                double nueva_estimacion = pcb_desalojado->estimacion_actual - tiempo_ejecutado;
                if (nueva_estimacion > 0) {
                    pcb_desalojado->estimacion_actual = nueva_estimacion;
                }
            }
        }
        
        // Enviar interrupción
        enviar_interrupcion_cpu(cpu_a_desalojar->socket_interrupt);
        
        // Mover el proceso desalojado de vuelta a READY
        cambiar_estado_proceso(pcb_desalojado, READY);
        
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb_desalojado);
        pthread_mutex_unlock(&mutex_cola_ready);
          cpu_a_desalojar->pcb = NULL;
    }
}

void enviar_interrupcion_cpu(int socket_interrupt) {
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, 1); // Indicador de interrupción
    
    t_paquete* paquete = crear_paquete(K_CPU_INTERRUPT_PROCESO, buffer);
    enviar_paquete(paquete, socket_interrupt);
    
    log_info(kernel_logger, "## Llega interrupción al puerto Interrupt");
}

// ==================== MÉTRICAS Y LOGS ====================

void loguear_metricas_proceso(t_pcb* pcb) {
    // Calcular tiempo final en el estado actual antes de mostrar métricas
    if (pcb->timestamp_entrada_estado_actual != 0) {
        long tiempo_actual = obtener_timestamp_milisegundos();
        long tiempo_en_estado = tiempo_actual - pcb->timestamp_entrada_estado_actual;
        pcb->MT[pcb->estado_actual] += tiempo_en_estado;
    }
    
    char* estado_nombres[] = {"NEW", "READY", "EXEC", "BLOCKED", "SUSP_READY", "SUSP_BLOCKED", "EXIT"};
    
    // Usar commons/string.h para construcción de strings
    char* metricas_str = string_new();
    string_append_with_format(&metricas_str, "## (%d) - Métricas de estado: ", pcb->PID);
    
    for (int i = 0; i < NUM_ESTADOS; i++) {
        if (i > 0) {
            string_append(&metricas_str, ", ");
        }
        string_append_with_format(&metricas_str, "%s (%d) (%ldms)", 
                                 estado_nombres[i], pcb->ME[i], pcb->MT[i]);
    }
    
    log_info(kernel_logger, "%s", metricas_str);
    free(metricas_str);
}

// ==================== HILO PLANIFICADOR DE LARGO PLAZO ====================

void* hilo_planificador_largo_plazo(void* arg) {
    while (planificador_activo) {
        // Verificar si hay procesos en NEW esperando
        pthread_mutex_lock(&mutex_cola_new);
        bool hay_procesos_new = !queue_is_empty(cola_new);
        pthread_mutex_unlock(&mutex_cola_new);
        
        if (hay_procesos_new) {
            planificador_largo_plazo();
            despachar_a_cpu();
        }
        
        // Esperar un poco antes de verificar nuevamente
        usleep(100000); // 100ms
    }
    return NULL;
}

void iniciar_planificador_largo_plazo() {
    planificador_activo = true;
    pthread_create(&hilo_plp, NULL, hilo_planificador_largo_plazo, NULL);
}

void detener_planificador_largo_plazo() {
    planificador_activo = false;
    pthread_join(hilo_plp, NULL);
}
