#include "kernel_planificadores.h"
#include <commons/collections/queue.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include <commons/temporal.h>
#include <semaphore.h>

// Estructuras y variables externas
pthread_mutex_t mutex_planificacion;
pthread_mutex_t mutex_dispositivos_cpu_dispatch_conectados;
pthread_mutex_t mutex_proceso_en_ejecucion;

sem_t sem_multiprogramacion;
sem_t sem_new;
sem_t sem_ready;
sem_t sem_planificar_corto_plazo;

t_pcb* proceso_en_ejecucion = NULL;

// Función auxiliar para obtener el timestamp actual
static time_t obtener_timestamp_actual() {
    char* timestamp = temporal_get_string_time("%s");
    time_t t = (time_t)atoi(timestamp);
    free(timestamp);
    return t;
}

// Crea y planifica el primer proceso
void init_primer_proceso(char* nombre_archivo, char* size) {
    printf("Presione ENTER para crear y planificar el primer proceso...\n");
    getchar();
    
    int pid = 1;  // OJOTA! deberia ser siempre 1?
    int tamanio = atoi(size);
    t_pcb* pcb = crear_pcb(pid, nombre_archivo, tamanio);
    agregar_a_new(pcb);
    
    int response = init_proceso_memoria(pid, nombre_archivo, size); //tambien le mando el pid
    if (response < 0) {
        log_error(kernel_logger, "No se puede inicializar primer proceso");
        abort();
    }

}

// Petición a Memoria para inicializar un proceso.
// Retorna 1 si hay espacio en memoria, -1 en caso contrario.
int init_proceso_memoria(int pid, char* nombre_archivo, char* size) {
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return -1;
    }

    t_buffer* buffer = crear_buffer();
    cargar_string_al_buffer(buffer, nombre_archivo);
    cargar_string_al_buffer(buffer, size);
    cargar_int_al_buffer(buffer, pid);

    t_paquete* paquete = crear_paquete(K_M_INIT_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);

    int operacion = recibir_operacion(socket_memoria);

    switch (operacion) {
        case M_K_INIT_PROCESO_OK:
            log_info(kernel_logger, "Memoria aceptó la creación del proceso");
            mover_a_ready();
            despachar_a_cpu();
            return 1;

        case M_K_RESPUESTA_ERROR:
            log_warning(kernel_logger, "Memoria rechazó la creación del proceso");
            return -1;

        default:
            log_error(kernel_logger, "Respuesta inesperada de Memoria: %d", operacion);
            return -1;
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
    nuevo_pcb->MT[NEW] = obtener_timestamp_actual();

    log_info(kernel_logger, "## (%d) Se crea el proceso - Estado: NEW", pid);
    return nuevo_pcb;
}

// Agrega un proceso a la cola NEW
void agregar_a_new(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);

    pcb->ME[NEW]++;
    pcb->MT[NEW] = obtener_timestamp_actual();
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
        pcb->MT[EXEC] = obtener_timestamp_actual();
        pcb->ME[EXEC]++;
        pcb->estado_actual = EXEC;

        despachar_a_cpu();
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
void mover_a_ready() {
    pthread_mutex_lock(&mutex_cola_new);
    t_pcb* pcb = queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);

    if (pcb == NULL) {
        log_error(kernel_logger, "Error: cola NEW vacía al intentar mover a READY");
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);

    pcb->estado_actual = READY;
    pcb->ME[READY]++;
    pcb->MT[READY] = obtener_timestamp_actual();

    log_info(kernel_logger, "PID %d - Estado anterior: NEW - Estado actual: READY", pcb->PID);

    sem_post(&sem_ready);
    sem_post(&sem_planificar_corto_plazo);

}

// TODO: Despacha un PCB a una CPU libre 
void despachar_a_cpu() {
    if (queue_is_empty(cola_ready)) return; // Si no hay procesos listos, salimos

    // Verificamos si hay procesos listos para ejecutar en la cola READY
    t_pcb* pcb = queue_pop(cola_ready); // Usamos la cola 'cola_ready' para obtener un proceso listo para ejecutar
    
    if (dictionary_is_empty(dispositivos_cpu_dispatch_conectados)) return;

/*     // Buscamos una CPU libre (en el diccionario dispositivos_cpu_dispatch_conectados)
    int socket_libre = -1;
    void buscar_libre(char* key, void* value) {
        t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb == NULL) { // Si la CPU no tiene un proceso asignado
            socket_libre = atoi(key); // Usamos el socket (clave) como identificador de la CPU
        }
    }
    
    // Iteramos sobre las CPUs libres
    dictionary_iterator(dispositivos_cpu_dispatch_conectados, buscar_libre);

    if (socket_libre == -1) return; // Si no hay CPU libre, el proceso debe esperar */

    // Asignamos el proceso a la CPU libre
    //t_cpu* cpu_libre = dictionary_get(dispositivos_cpu_dispatch_conectados, 0); //por ahora vamos a el cpu 0

    //TODO: cuando conecto kernel a memoria y le doy enter, se conecta y llega hasta acá, si aun no levante ninguna instancia de CPU
    // el diccionario esta vacio y cuando se levanta CPU ya no se envia la peticion.
    
    int socket_libre = dictionary_get(dispositivos_cpu_dispatch_conectados, "0"); //por ahora vamos a el cpu 0
    //cpu_libre->pcb = pcb; // Asignamos el PCB a la CPU
    
    // Enviamos el proceso a la CPU para su ejecución
    log_debug(kernel_logger, "SOCKET LIBRE (al que le quiero enviar el pc y pid): %d\n", socket_libre);
    enviar_peticion_cpu(socket_libre, pcb->PID, pcb->PC);

    // Registramos el evento en el log
    log_debug(kernel_logger, "Se envió el proceso ( PID: %d ) a la CPU %d\n", pcb->PID, 0);
}


// Envía solo PID y PC a la CPU
void enviar_peticion_cpu(int socket, int PID, int PC) {
    // Crea un paquete con el PID que quieres enviar a la CPU
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, PID);
    cargar_int_al_buffer(buffer, PC);

    t_paquete* paquete = crear_paquete(K_CPU_EXEC_PROCESO, buffer);
    enviar_paquete(paquete, socket);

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
