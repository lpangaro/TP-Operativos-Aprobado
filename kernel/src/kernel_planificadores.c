#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <semaphore.h>

// Estructuras y variables externas
pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_planificacion;
pthread_mutex_t mutex_cpus_libres;
pthread_mutex_t mutex_proceso_en_ejecucion;

sem_t sem_multiprogramacion;
sem_t sem_new;
sem_t sem_ready;
sem_t sem_planificar_corto_plazo;

t_pcb* proceso_en_ejecucion = NULL;

// Crea y planifica el primer proceso
void init_primer_proceso(char* nombre_archivo, char* size) {
    printf("Presione ENTER para crear y planificar el primer proceso...\n");
    getchar();

    int tamanio = atoi(size);
    t_pcb* pcb = crear_pcb(PID, nombre_archivo, tamanio);
    agregar_a_new(pcb);

    int response = init_proceso_memoria(nombre_archivo, size);
    if (response < 0) {
        log_error(kernel_logger, "No se puede inicializar primer proceso");
        abort();
    }
}

// Crea un PCB nuevo
t_pcb* crear_pcb(int pid, char* archivo, int tamanio) {
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    if (!nuevo_pcb) {
        log_error(kernel_logger, "No se pudo asignar memoria para el PCB del proceso %d", pid);
        return NULL;
    }

    nuevo_pcb->PID = pid;
    nuevo_pcb->PC = 0;
    nuevo_pcb->archivo = strdup(archivo);
    nuevo_pcb->estado_actual = NEW;
    nuevo_pcb->estimacion_actual = 0;

    for (int i = 0; i < NUM_ESTADOS; i++) {
        nuevo_pcb->ME[i] = 0;
        nuevo_pcb->MT[i] = 0;
    }

    nuevo_pcb->ME[NEW] = 1;
    nuevo_pcb->MT[NEW] = time(NULL);

    log_info(kernel_logger, "## (%d) Se crea el proceso - Estado: NEW", pid);
    return nuevo_pcb;
}

// Agrega un proceso a la cola NEW
void agregar_a_new(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);

    pcb->ME[NEW]++;
    pcb->MT[NEW] = time(NULL);
    log_info(kernel_logger, "## (%d) Proceso agregado a cola NEW", pcb->PID);
}

// Selecciona el siguiente proceso con FIFO
t_pcb* siguiente_fifo() {
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* pcb = queue_pop(cola_ready);
    pthread_mutex_unlock(&mutex_cola_ready);
    return pcb;
}

// Selecciona el siguiente proceso con SJF
t_pcb* siguiente_sjf() {
    pthread_mutex_lock(&mutex_cola_ready);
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
    pthread_mutex_unlock(&mutex_cola_ready);

    return mejor;
}

// Devuelve el próximo proceso según el algoritmo configurado
t_pcb* obtener_siguiente_ready() {
    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0)
        return siguiente_fifo();
    else if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0)
        return siguiente_sjf();
    else {
        log_error(kernel_logger, "Algoritmo de planificación no reconocido: %s", ALGORITMO_CORTO_PLAZO);
        return NULL;
    }
}

// Planificador de corto plazo
void planificador_corto_plazo() {
    while (1) {
        sem_wait(&sem_planificar_corto_plazo);

        t_pcb* pcb = obtener_siguiente_ready();
        if (!pcb) continue;

        log_info(kernel_logger, "PID %d - Estado anterior: READY - Estado actual: EXEC", pcb->PID);
        pcb->MT[EXEC] = time(NULL);
        pcb->ME[EXEC]++;
        pcb->estado_actual = EXEC;

        despachar_a_cpu(pcb);
    }
}

// Planificador de largo plazo
void planificador_largo_plazo() {
    while (1) {
        pthread_mutex_lock(&mutex_cola_new);
        bool hay_procesos = !queue_is_empty(cola_new);
        pthread_mutex_unlock(&mutex_cola_new);

        if (hay_procesos) {
            pthread_mutex_lock(&mutex_cola_new);
            t_pcb* pcb = queue_pop(cola_new);
            pthread_mutex_unlock(&mutex_cola_new);

            if (pcb)
                sem_post(&sem_new);
        }
        sleep(1);
    }
}

// Ciclo de vida de un proceso (pasa de NEW a READY)
void* ciclo_de_vida_de_pcb(void* arg) {
    t_pcb* pcb = (t_pcb*) arg;

    log_info(kernel_logger, "PID %d - Estado inicial: NEW", pcb->PID);
    pcb->MT[NEW] = time(NULL);
    pcb->ME[NEW]++;

    sem_wait(&sem_multiprogramacion);

    if (!init_proceso_memoria(pcb->archivo, "0")) {
        log_error(kernel_logger, "PID %d - Falló la inicialización en memoria", pcb->PID);
        free(pcb);
        return NULL;
    }

    sem_wait(&sem_new);

    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);

    log_info(kernel_logger, "PID %d - Estado anterior: NEW - Estado actual: READY", pcb->PID);
    pcb->MT[READY] = time(NULL);
    pcb->ME[READY]++;

    sem_post(&sem_ready);
    sem_post(&sem_planificar_corto_plazo);

    return NULL;
}

// Despacha un PCB a una CPU libre
void despachar_a_cpu() {
    // Verificamos si hay procesos listos para ejecutar en la cola READY
    t_pcb* pcb = queue_pop(cola_ready); // Usamos la cola 'cola_ready' para obtener un proceso listo para ejecutar

    if (pcb == NULL) return; // Si no hay procesos listos, salimos

    // Buscamos una CPU libre (en el diccionario cpus_libres)
    int socket_libre = -1;
    void buscar_libre(char* key, void* value) {
        t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb == NULL) { // Si la CPU no tiene un proceso asignado
            socket_libre = atoi(key); // Usamos el socket (clave) como identificador de la CPU
        }
    }
    
    // Iteramos sobre las CPUs libres
    dictionary_iterator(cpus_libres, buscar_libre);

    if (socket_libre == -1) return; // Si no hay CPU libre, el proceso debe esperar

    // Asignamos el proceso a la CPU libre
    t_cpu* cpu_libre = dictionary_get(cpus_libres, string_itoa(socket_libre));
    cpu_libre->pcb = pcb; // Asignamos el PCB a la CPU

    // Enviamos el proceso a la CPU para su ejecución
    enviar_peticion_cpu(socket_libre, pcb);

    // Registramos el evento en el log
    log_info(kernel_logger, "Se envió el proceso %d a la CPU %d", pcb->PID, socket_libre);
}


// Serializa un PCB para enviarlo por red
t_buffer* serializar_pcb(t_pcb* pcb) {
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->PID);
    cargar_int_al_buffer(buffer, pcb->PC);
    cargar_string_al_buffer(buffer, pcb->archivo);
    cargar_int_al_buffer(buffer, pcb->estado_actual);
    cargar_double_al_buffer(buffer, pcb->estimacion_actual);

    for (int i = 0; i < NUM_ESTADOS; i++) {
        cargar_int_al_buffer(buffer, pcb->ME[i]);
        cargar_time_t_al_buffer(buffer, pcb->MT[i]);
    }

    return buffer;
}

// Envía solo PID y PC a la CPU
void enviar_peticion_cpu(int socket, int pid) {
    // Crea un paquete con el PID que quieres enviar a la CPU
    t_buffer* buffer = crear_buffer();
    agregar_a_buffer(buffer, &pid, sizeof(int));

    t_paquete* paquete = crear_paquete(K_CPU_EXEC_PROCESO, buffer);
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);
}

// Actualiza la estimación de ráfaga para SJF
void actualizar_estimacion(t_pcb* pcb, int tiempo_real) {
    double anterior = pcb->estimacion_actual;
    pcb->estimacion_actual = ALFA * tiempo_real + (1 - ALFA) * anterior;
    log_info(kernel_logger, "PID %d - Estimación actualizada: %.2f → %.2f", pcb->PID, anterior, pcb->estimacion_actual);
}

// Maneja la syscall INIT_PROCESS
void manejar_syscall_init_proc(int pid, char* archivo, int tamanio) {
    t_pcb* nuevo_pcb = crear_pcb(pid, archivo, tamanio);
    agregar_a_new(nuevo_pcb);
}

// Finaliza un proceso y libera sus recursos
void finalizar_proceso(t_pcb* pcb) {
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pcb->PID);

    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_RESPUESTA_OK) {
        pcb->estado_actual = EXIT_P;
        log_info(kernel_logger, "## (%d) - Finaliza el proceso", pcb->PID);
        free(pcb->archivo);
        free(pcb);
    } else {
        log_error(kernel_logger, "## (%d) Fallo al finalizar proceso", pcb->PID);
    }
}

void cargar_double_al_buffer(t_buffer* un_buffer, double valor) {
    agregar_a_buffer(un_buffer, &valor, sizeof(double));
}

void cargar_time_t_al_buffer(t_buffer* un_buffer, time_t tiempo) {
    agregar_a_buffer(un_buffer, &tiempo, sizeof(time_t));
}
