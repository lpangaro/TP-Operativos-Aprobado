#include "../include/kernel.h"
#include "../include/syscalls.h"
#include "../include/kernel_planificadores.h"



// ---------------------------------------- SYSCALL INIT PROC ----------------------------------------

void syscall_init_proc(int pid, char* archivo, int tamanio){
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    
    if (socket_memoria == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return;
    }

    // WIP falta una espera activa para poder iniciar el proceso?
        // o en realidad nunca se debería "llegar" a esta funcion syscall_init_proc si hay procesos en la cola de suspended ready
        // creo que este if es una validación que debería hacerse previo a la llamada de la syscall. pendiente revisar
    if(queue_is_empty(cola_susp_ready)){ 
        crear_proceso(proximo_pid++, archivo, tamanio);
        if(pid != 0) log_creacion_proceso(pid);
        // El planificador de largo plazo se ejecuta automaticamente en su hilo
    }
}


/**
 * @brief Inicializa el PCB del proceso, cambiar su estado a NEW (lo crea) y lo agrega a la cola NEW
 * @param pid Process ID
 * @param archivo El nombre del archivo que contiene el pseudocódigo
 * @param tamanio El tamaño en memoria que tendrá el proceso
*/

void cambiar_estado(t_pcb* pcb, t_estado nuevo_estado) {
    t_estado estado_anterior = pcb->estado_actual;
    
    // Finalizar tiempo en estado anterior
    if (pcb->MT[estado_anterior] != NULL) {
        gettimeofday(pcb->MT[estado_anterior], NULL);
        
        // Calcular tiempo transcurrido en microsegundos
        struct timeval inicio, fin;
        inicio = *(pcb->MI[estado_anterior]);
        fin = *(pcb->MT[estado_anterior]);
        
        long tiempo_transcurrido = (fin.tv_sec - inicio.tv_sec) * 1000000 + 
                                 (fin.tv_usec - inicio.tv_usec);
        pcb->ME[estado_anterior] += tiempo_transcurrido;
    }

    
    // Actualizar estado
    pcb->estado_actual = nuevo_estado;
    
    // Iniciar tiempo en nuevo estado
    if (pcb->MI[nuevo_estado] == NULL) {
        pcb->MI[nuevo_estado] = malloc(sizeof(struct timeval));
        pcb->MT[nuevo_estado] = malloc(sizeof(struct timeval));
    }
    gettimeofday(pcb->MI[nuevo_estado], NULL);
    
    log_info(kernel_logger, "## (%d) Pasa del estado %s al estado %s", 
             pcb->PID, estado_to_string(estado_anterior), estado_to_string(nuevo_estado));
}

char* estado_to_string(t_estado estado) {
    switch(estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case EXECUTE: return "EXECUTE";
        case BLOCKED: return "BLOCKED";
        case SUSPENDED_READY: return "SUSPENDED_READY";
        case SUSPENDED_BLOCKED: return "SUSPENDED_BLOCKED";
        case EXIT: return "EXIT";
        case EXIT_P: return "EXIT_P";
        default: return "UNKNOWN";
    }
}

void log_creacion_proceso(int pid) {
    log_info(kernel_logger, "Se crea el proceso %d en NEW", pid);
}

void crear_proceso(int pid, char* archivo, int tamanio) {
    // Inicializa PCB
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    
    nuevo_pcb->PID = pid;
    nuevo_pcb->PC = 0;
    nuevo_pcb->estimacion_actual = ESTIMACION_INICIAL;
    nuevo_pcb->archivo = strdup(archivo);
    nuevo_pcb->tamanio = tamanio;
    nuevo_pcb->tiempo_ejecutado_cpu = NULL;

    for (int i = 0; i < NUM_ESTADOS; i++) {
        nuevo_pcb->ME[i] = 0;
        nuevo_pcb->MT[i] = NULL;
    }

    // Inicializa estado como NEW
    nuevo_pcb->estado_actual = NEW;
    cambiar_estado(nuevo_pcb, NEW);

    // Agrega el proceso a la cola NEW
    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, nuevo_pcb);
    pthread_mutex_unlock(&mutex_cola_new);
}



// ---------------------------------------- SYSCALL EXIT ----------------------------------------


void syscall_exit(int pid){
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    
    log_info(kernel_logger, "## PID: %d - Solicitó syscall: EXIT", pid);

    t_cpu* cpu_encontrada = NULL;

    void buscar_cpu_por_pid(char* key, void* value) {
    t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL && cpu->pcb->PID == pid) {
            cpu_encontrada = cpu;
        }
    }

    dictionary_iterator(cpus, buscar_cpu_por_pid);

    if (cpu_encontrada == NULL) {
        log_error(kernel_logger, "No se encontró ninguna CPU ejecutando el PID %d", pid);
        return;
    }

    cpu_encontrada->pcb->estado_actual = EXIT;
    cpu_encontrada->pcb = NULL;

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_PROCESO_FINALIZADO) {
        log_info(kernel_logger, "Memoria confirmó finalización del proceso");
        // El planificador de corto plazo se ejecuta automaticamente en su hilo
    } 
}


// ---------------------------------------- SYSCALL DUMP MEMORY ----------------------------------------


void syscall_dump_memory(int pid){
    log_info(kernel_logger, "## (%d) - Solicitó syscall: DUMP_MEMORY", pid);
    
    // Buscar CPU que ejecuta el proceso con mutex para evitar condiciones de carrera
    t_cpu* cpu_encontrada = NULL;
    t_pcb* pcb = NULL;
    
    pthread_mutex_lock(&mutex_cpus);
    void buscar_cpu_por_pid(char* key, void* value) {
        t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL && cpu->pcb->PID == pid) {
            cpu_encontrada = cpu;
        }
    }
    
    dictionary_iterator(cpus, buscar_cpu_por_pid);
    
    if (cpu_encontrada != NULL) {
        pcb = cpu_encontrada->pcb;
        cpu_encontrada->pcb = NULL; // Liberar CPU inmediatamente
    }
    pthread_mutex_unlock(&mutex_cpus);
    
    if (pcb == NULL) {
        log_error(kernel_logger, "No se encontró el proceso con PID %d para dump", pid);
        return;
    }
    
    // Bloquear el proceso
    cambiar_estado(pcb, BLOCKED);
    list_add(lista_blocked, pcb);    
    if (pcb->tiempo_en_blocked != NULL) {
        temporal_stop(pcb->tiempo_en_blocked);
        temporal_destroy(pcb->tiempo_en_blocked);
    }
    pcb->tiempo_en_blocked = temporal_create();
    //Crear un hilo
    // hacer usleep de X milisegundos x 1000 (del config) y ver si sigue en blocked o no.
    // cunando se cumple, libera un semaforo que desbloquea al planificador de medio plazo
    planificador_mediano_plazo(pcb);

    
    // Conectar con memoria para el dump
    int socket_memoria_local = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria_local == -1) {
        log_error(kernel_logger, "Error al conectar con memoria para dump del proceso %d", pid);
        return;
    }
    
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_MEMORY_DUMP, buffer);
    enviar_paquete(paquete, socket_memoria);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_DUMP_FINALIZADO) {
        // Desbloquear el proceso y enviarlo a READY o SUSP_READY
        if (!list_is_empty(lista_susp_blocked)) {
            //TODO 
            int posicion = posicionDeProcesoEnLista(lista_susp_blocked, pcb->PID);
            if (posicion != -1) {
                agregar_a_susp_ready(pcb);
            }
        } else {
            // Si no hay procesos suspendidos, simplemente enviarlo a READY
            log_info(kernel_logger, "## (%d) - Dump de memoria finalizado exitosamente", pid);
        }
        cambiar_estado(pcb, READY);
        
         // Desbloquear el proceso y enviarlo a READY o SUSP_READY
        int posicion = posicionDeProcesoEnLista(lista_susp_blocked, pcb->PID);
        if (posicion != -1) { //SUSP_BLOCKED => SUSP_READY
            agregar_a_susp_ready(pcb);
        }
        else { //BLOCKED => READY
            // Si no hay procesos suspendidos, simplemente enviarlo a READY
            log_info(kernel_logger, "## (%d) - Dump de memoria finalizado exitosamente", pid);
        
            pthread_mutex_lock(&mutex_cola_ready);
            queue_push(cola_ready, pcb);
            pthread_mutex_unlock(&mutex_cola_ready);
        }
    } else {
        // Error en dump: enviar proceso a EXIT
        log_error(kernel_logger, "Error en dump de memoria para PID %d", pid);
        cambiar_estado(pcb, EXIT_P);
        
        // Liberar PCB
        free(pcb->archivo);
        free(pcb);
    }
    
    liberar_conexion(socket_memoria_local);
}



// ---------------------------------------- SYSCALL ERROR ----------------------------------------

void syscall_error(int pid){
    
    log_error(kernel_logger, "Proceso %d generó error de syscall. Se enviará a EXIT.", pid);

    t_cpu* cpu_encontrada = NULL;

    void buscar_cpu_por_pid(char* key, void* value) {
    t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL && cpu->pcb->PID == pid) {
            cpu_encontrada = cpu;
        }
    }

    dictionary_iterator(cpus, buscar_cpu_por_pid);

    if (cpu_encontrada == NULL) {
        log_error(kernel_logger, "No se encontró ninguna CPU ejecutando el PID %d", pid);
        return;
    }
    
    cpu_encontrada->pcb->estado_actual = EXIT_P;
    cpu_encontrada->pcb = NULL;

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_PROCESO_FINALIZADO) {
        log_info(kernel_logger, "Memoria confirmó finalización del proceso");
        // El planificador de corto plazo se ejecuta automaticamente en su hilo
    } 
}


//------------------------------------------------Entrada Salida-------------------------------------------------

/* Kernel deberá conocer todos los módulos de IO conectados,
   qué procesos están ejecutando IO en cada módulo y todos los procesos que están esperando una IO determinada. */

// Semáforos para sincronización
pthread_mutex_t mutex_dispositivos = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_ios = PTHREAD_MUTEX_INITIALIZER;

void syscall_io(char* nombre_io, int tiempo, int pid, int pc) {

    t_pcb_io* pcb_io = malloc(sizeof(t_pcb_io));
    t_pcb* pcb = NULL;
    t_cpu* cpu_encontrada = NULL;

    void buscar_cpu_por_pid(char* key, void* value) {
    t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL && cpu->pcb->PID == pid) {
            cpu_encontrada = cpu;
        }
    }

    dictionary_iterator(cpus, buscar_cpu_por_pid);

    if (pcb_io == NULL) {
        log_error(kernel_logger, "Fallo al reservar memoria para PCB IO");
        return;
    }

    if (cpu_encontrada == NULL) {
        log_error(kernel_logger, "No se encontró ninguna CPU ejecutando el PID %d", pid);
        free(pcb_io);
        return;
    }

    log_info(kernel_logger, "## PID: %d - Solicitó syscall: I/O", pid);

    pcb = cpu_encontrada->pcb;
    cpu_encontrada->pcb = NULL;

    actualizar_estimacion(pcb);

    // Verifico que exista el io
    if (!dictionary_has_key(ios, nombre_io)) {
        log_error(kernel_logger, "## (%d) - Intento de IO en dispositivo inexistente: %s", pid, nombre_io);
        pcb->estado_actual = EXIT_P;
        log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado EXIT", pid);
        free(pcb);
        free(pcb_io);
        return;
    }

    // Bloquear la pcb y la encolo en el io solicitado
    cambiar_estado(pcb, BLOCKED);  //inicio un timer dentro de la funcion
    if (pcb->tiempo_en_blocked != NULL) {
        temporal_stop(pcb->tiempo_en_blocked);
        temporal_destroy(pcb->tiempo_en_blocked);
    }
    pcb->tiempo_en_blocked = temporal_create();
    pcb->PC = pc; 
    pcb_io->pcb = pcb;
    pcb_io->tiempo_io = tiempo;
    
    list_add(lista_blocked, pcb);
    planificador_mediano_plazo(pcb);
    
    t_io* io = dictionary_get(ios, nombre_io);
    queue_push(io->procesos, pcb_io);

    log_info(kernel_logger, "## (%d) - Bloqueado por IO: %s", pcb->PID, nombre_io);
    log_info(kernel_logger, "## (%d) Pasa del estado EXECUTE al estado BLOCKED", pcb->PID);

    ejecutar_siguiente(nombre_io);
}

void ejecutar_siguiente(char* nombre_io) {
    pthread_mutex_lock(&mutex_ios);
    //Me traigo la cola de procesos en espera de la io solicitada
    t_io* io = dictionary_get(ios, nombre_io);

    //Verifico si esa IO tiene procesos en espera
    if (io->procesos == NULL || queue_is_empty(io->procesos)) {
        pthread_mutex_unlock(&mutex_ios);
        return;
    }
    pthread_mutex_unlock(&mutex_ios);

    //Busco un dispositivo libre
    int socket_libre = -1;

    pthread_mutex_lock(&mutex_dispositivos);

    void buscar_libre(char* key, void* value) {
    t_dispositivo_io* disp = (t_dispositivo_io*)value;
        if (strcmp(disp->nombre_io, nombre_io) == 0 && disp->pcb_io == NULL) {
            socket_libre = atoi(key);
        }
    }

    dictionary_iterator(dispositivos, buscar_libre);
    if (socket_libre == -1) {
        pthread_mutex_unlock(&mutex_dispositivos);
        return; //El proceso deberá esperar a que se libere algún dispositivo
    }

    //Saco el proceso de la lista de espera en IO y lo asigno a ese dispositivo libre
    pthread_mutex_lock(&mutex_ios);
    t_pcb_io* pcb_io = queue_pop(io->procesos);
    pthread_mutex_unlock(&mutex_ios);

    t_dispositivo_io* dispositivo_libre = dictionary_get(dispositivos, string_itoa(socket_libre));
    dispositivo_libre->pcb_io = pcb_io;
    pthread_mutex_unlock(&mutex_dispositivos);

    //Ejecuto el proceso del respectivo dispositivo
    enviar_peticion_io(socket_libre, pcb_io->pcb->PID, pcb_io->tiempo_io);
    log_info(kernel_logger, "Se envió el proceso %d al dispositivo IO (%s)", pcb_io->pcb->PID, nombre_io);
}

void atender_fin_io(int socket) {
    pthread_mutex_lock(&mutex_dispositivos);
    //Me traigo el dispositivo que terminó
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, string_itoa(socket));
    if (dispositivo == NULL || dispositivo->pcb_io == NULL) {
        pthread_mutex_unlock(&mutex_dispositivos);
        return;
    }

    //Extraigo su proceso que estaba ejecutando
    t_pcb_io* pcb_io = dispositivo->pcb_io;
    dispositivo->pcb_io = NULL;
    pthread_mutex_unlock(&mutex_dispositivos);
    
    int posicion = posicionDeProcesoEnLista(lista_susp_blocked, pcb_io->pcb->PID); //TODO ver que no tire error si no está en la lista
    if (posicion != -1) {  //SUSP_BLOCKED => SUSP_READY
        agregar_a_susp_ready(pcb_io->pcb);
    }
    else { //BLOCKED => READY
        cambiar_estado(pcb_io->pcb, READY);
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb_io->pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
    }
    
    log_info(kernel_logger, "## (%d) finalizó IO y pasa a READY", pcb_io->pcb->PID);

    //Ejecuto el siguiente en la espera de su IO
    ejecutar_siguiente(dispositivo->nombre_io);
}

void atender_desconexion_io(int socket) {
    pthread_mutex_lock(&mutex_dispositivos);
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, string_itoa(socket));
    if (dispositivo == NULL) {
        pthread_mutex_unlock(&mutex_dispositivos);
        log_error(kernel_logger, "Dispositivo IO no encontrado");
        return;
    }

    char* nombre_io = strdup(dispositivo->nombre_io); // Necesario fuera del mutex
    t_pcb_io* pcb_io = dispositivo->pcb_io;

    log_warning(kernel_logger, "Un dispositivo IO (%s) se desconectó", dispositivo->nombre_io);

    if (pcb_io != NULL) {
        //Si dispositivo estaba ejecutando un proceso => lo mando a EXIT
        pcb_io->pcb->estado_actual = EXIT;
        log_info(kernel_logger, "## (%d) - Finaliza por desconexión de IO (%s)", pcb_io->pcb->PID, dispositivo->nombre_io);
    }

    dictionary_remove(dispositivos, string_itoa(socket));
    pthread_mutex_unlock(&mutex_dispositivos);

    pthread_mutex_lock(&mutex_ios);
    t_io* io = dictionary_get(ios, nombre_io);
    io->conectados--;

    if (io->conectados == 0) {
        //Si es el último dispositivo
        //=> Elimino esa IO para que no se puedan encolar más procesos en ella
        dictionary_remove(ios, nombre_io);
    }
    pthread_mutex_unlock(&mutex_ios);

    free(nombre_io);
}

void recibir_io(char* nombre_io, int socket) {
    pthread_mutex_lock(&mutex_ios);
    t_io* io;
    t_dispositivo_io* dispositivo;

    //Creo la nueva IO si es que no estaba
    if (!dictionary_has_key(ios, nombre_io)) {
        io = malloc(sizeof(t_io));
        io->procesos = queue_create();
        io->conectados = 0;
        dictionary_put(ios, nombre_io, io);
    }
    pthread_mutex_unlock(&mutex_ios);

    //Creo el dispositivo y lo añado a mi diccionario
    dispositivo = malloc(sizeof(t_dispositivo_io));
    dispositivo->nombre_io = strdup(nombre_io);
    dispositivo->pcb_io = NULL;

    pthread_mutex_lock(&mutex_dispositivos);
    dictionary_put(dispositivos, string_itoa(socket), dispositivo);
    pthread_mutex_unlock(&mutex_dispositivos);

    pthread_mutex_lock(&mutex_ios);
    io = dictionary_get(ios, nombre_io);
    io->conectados++;
    pthread_mutex_unlock(&mutex_ios);

    log_info(kernel_logger, "Dispositivo I/O conectado: %s", nombre_io);
}

void enviar_peticion_io(int socket, int PID, int tiempo) {
    //Armo la solicitud
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, PID);
    cargar_int_al_buffer(buffer, tiempo);
    t_paquete* paquete = crear_paquete(PAQUETE, buffer);

    //La envío
    enviar_paquete(paquete, socket);
}

// ============================================
// FUNCIONES DE ESTIMACIÓN SJF
// ============================================

/**
 * @brief Actualiza la estimación del próximo burst de CPU usando SJF
 * @param pcb Puntero al PCB del proceso
 */
void actualizar_estimacion(t_pcb* pcb) {
    if (pcb->tiempo_ejecutado == NULL) {
        // Primera ejecución, mantener estimación inicial
        return;
    }
    
    // Calcular tiempo real ejecutado en esta ráfaga
    struct timeval inicio, fin;
    inicio = *(pcb->MI[EXECUTE]);
    gettimeofday(&fin, NULL);
    
    long tiempo_real = (fin.tv_sec - inicio.tv_sec) * 1000 + 
                      (fin.tv_usec - inicio.tv_usec) / 1000; // en ms
    
    // Fórmula SJF: estimacion_nueva = α * tiempo_real + (1-α) * estimacion_anterior
    double alfa = ALFA_SJF; // definir en header, típicamente 0.5
    pcb->estimacion_actual = (alfa * tiempo_real) + 
                           ((1 - alfa) * pcb->estimacion_actual);
    
    log_info(kernel_logger, "## PID: %d - Estimación actualizada: %.2f ms", 
             pcb->PID, pcb->estimacion_actual);
}

// ============================================
// FUNCIONES DE GESTIÓN DE MEMORIA
// ============================================

/**
 * @brief Libera toda la memoria asociada a un PCB
 * @param pcb Puntero al PCB a liberar
 */
void liberar_pcb(t_pcb* pcb) {
    if (pcb == NULL) return;
    
    // Liberar archivo
    if (pcb->archivo != NULL) {
        free(pcb->archivo);
    }
    
    // Liberar estructuras de tiempo
    for (int i = 0; i < NUM_ESTADOS; i++) {
        if (pcb->MI[i] != NULL) {
            free(pcb->MI[i]);
        }
        if (pcb->MT[i] != NULL) {
            free(pcb->MT[i]);
        }
    }
    
    if (pcb->tiempo_ejecutado != NULL) {
        free(pcb->tiempo_ejecutado);
    }
    
    free(pcb);
}

/**
 * @brief Libera memoria de un PCB_IO
 * @param pcb_io Puntero al PCB_IO a liberar
 */
void liberar_pcb_io(t_pcb_io* pcb_io) {
    if (pcb_io == NULL) return;
    
    // No liberamos pcb->pcb porque puede estar siendo usado en otra parte
    free(pcb_io);
}

// ============================================
// FUNCIONES DE CONSULTA DE DISPOSITIVOS IO
// ============================================

/**
 * @brief Obtiene todos los módulos de IO conectados
 * @return Lista con los nombres de todos los dispositivos IO conectados
 */
t_list* obtener_dispositivos_conectados() {
    t_list* dispositivos_conectados = list_create();
    
    pthread_mutex_lock(&mutex_ios);
    
    void agregar_io(char* key, void* value) {
        t_io* io = (t_io*)value;
        if (io->conectados > 0) {
            list_add(dispositivos_conectados, strdup(key));
        }
    }
    
    dictionary_iterator(ios, agregar_io);
    pthread_mutex_unlock(&mutex_ios);
    
    return dispositivos_conectados;
}

/**
 * @brief Obtiene los procesos ejecutando IO en un módulo específico
 * @param nombre_io Nombre del módulo de IO
 * @return Lista con los PIDs de procesos ejecutando en ese módulo
 */
t_list* obtener_procesos_ejecutando_io(char* nombre_io) {
    t_list* procesos_ejecutando = list_create();
    
    pthread_mutex_lock(&mutex_dispositivos);
    
    void buscar_ejecutando(char* key, void* value) {
        t_dispositivo_io* dispositivo = (t_dispositivo_io*)value;
        if (strcmp(dispositivo->nombre_io, nombre_io) == 0 && 
            dispositivo->pcb_io != NULL) {
            int* pid = malloc(sizeof(int));
            *pid = dispositivo->pcb_io->pcb->PID;
            list_add(procesos_ejecutando, pid);
        }
    }
    
    dictionary_iterator(dispositivos, buscar_ejecutando);
    pthread_mutex_unlock(&mutex_dispositivos);
    
    return procesos_ejecutando;
}

/**
 * @brief Obtiene los procesos esperando IO en un módulo específico
 * @param nombre_io Nombre del módulo de IO
 * @return Lista con los PIDs de procesos esperando en ese módulo
 */
t_list* obtener_procesos_esperando_io(char* nombre_io) {
    t_list* procesos_esperando = list_create();
    
    pthread_mutex_lock(&mutex_ios);
    
    if (dictionary_has_key(ios, nombre_io)) {
        t_io* io = dictionary_get(ios, nombre_io);
        t_queue* cola_temp = queue_create();
        
        // Recorrer cola sin modificarla
        while (!queue_is_empty(io->procesos)) {
            t_pcb_io* pcb_io = queue_pop(io->procesos);
            int* pid = malloc(sizeof(int));
            *pid = pcb_io->pcb->PID;
            list_add(procesos_esperando, pid);
            queue_push(cola_temp, pcb_io);
        }
        
        // Restaurar cola original
        while (!queue_is_empty(cola_temp)) {
            queue_push(io->procesos, queue_pop(cola_temp));
        }
        
        queue_destroy(cola_temp);
    }
    
    pthread_mutex_unlock(&mutex_ios);
    
    return procesos_esperando;
}

/**
 * @brief Obtiene estadísticas completas de todos los dispositivos IO
 * @return Estructura con información completa de dispositivos IO
 */
t_estadisticas_io* obtener_estadisticas_io() {
    t_estadisticas_io* stats = malloc(sizeof(t_estadisticas_io));
    stats->dispositivos_info = list_create();
    
    pthread_mutex_lock(&mutex_ios);
    
    void recopilar_stats(char* key, void* value) {
        t_io* io = (t_io*)value;
        t_info_dispositivo_io* info = malloc(sizeof(t_info_dispositivo_io));
        
        info->nombre = strdup(key);
        info->dispositivos_conectados = io->conectados;
        info->procesos_ejecutando = obtener_procesos_ejecutando_io(key);
        info->procesos_esperando = obtener_procesos_esperando_io(key);
        info->procesos_en_cola = queue_size(io->procesos);
        
        list_add(stats->dispositivos_info, info);
    }
    
    dictionary_iterator(ios, recopilar_stats);
    pthread_mutex_unlock(&mutex_ios);
    
    return stats;
}
