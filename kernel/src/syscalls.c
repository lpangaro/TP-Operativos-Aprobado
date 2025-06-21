#include "../include/kernel.h"
#include "../include/syscalls.h"
#include "../include/kernel_planificadores.h"
<<<<<<< HEAD
#include <commons/string.h>

// Funciones auxiliares para uso con commons
static int pid_buscado_global = 0; // Variable temporal para búsqueda

bool pcb_tiene_pid_buscado(void* elemento) {
    t_pcb* pcb = (t_pcb*)elemento;
    return pcb->PID == pid_buscado_global;
}

void syscall_init_proc(int pid, char* archivo, int tamanio){
    t_pcb* pcb = crear_pcb(archivo, tamanio);
    
=======

void syscall_init_proc(int pid, char* archivo, int tamanio){
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

>>>>>>> temp-fix
    if(pid != 0) {
        log_info(kernel_logger, "## (%d) - Solicitó syscall: INIT_PROC", pid);
    }
    
<<<<<<< HEAD
    // Agregar el proceso a la cola NEW
    agregar_a_new(pcb);
    
    // Intentar mover procesos de NEW a READY
    planificador_largo_plazo();
    
    // Intentar despachar un proceso a CPU
    despachar_a_cpu();
=======
    if (socket_memoria == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return;
    }

    if(queue_is_empty(cola_susp_ready)){ 
        crear_proceso(archivo, tamanio);
        planificador_largo_plazo();
    }
    
>>>>>>> temp-fix
}

void syscall_exit(int pid){
    log_info(kernel_logger, "## (%d) - Solicitó syscall: EXIT", pid);

    t_cpu* cpu_encontrada = NULL;
    t_pcb* pcb = NULL;

    // Buscar el proceso en las CPUs con mutex para evitar condiciones de carrera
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

    // Si no encontramos el proceso en las CPUs, buscar en colas (puede estar en transición)
    if (pcb == NULL) {
        // Buscar en cola READY usando commons
        pthread_mutex_lock(&mutex_cola_ready);
        
        // Convertir cola a lista temporalmente
        t_list* lista_ready = list_create();
        while (!queue_is_empty(cola_ready)) {
            list_add(lista_ready, queue_pop(cola_ready));
        }
        
        // Buscar el proceso usando list_find de commons
        pid_buscado_global = pid;
        pcb = list_find(lista_ready, pcb_tiene_pid_buscado);
        
        // Remover el proceso encontrado de la lista
        if (pcb != NULL) {
            list_remove_element(lista_ready, pcb);
        }
        
        // Devolver los otros procesos a la cola
        for (int i = 0; i < list_size(lista_ready); i++) {
            queue_push(cola_ready, list_get(lista_ready, i));
        }
        list_destroy(lista_ready);
        pthread_mutex_unlock(&mutex_cola_ready);
    }

<<<<<<< HEAD
    if (pcb == NULL) {
        log_error(kernel_logger, "No se encontró el proceso con PID %d para finalizar", pid);
        return;
    }
    
    cambiar_estado_proceso(pcb, EXIT_P);

    // Conectar con memoria para finalizar el proceso
    int socket_memoria_local = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria_local == -1) {
        log_error(kernel_logger, "Error al conectar con memoria para finalizar proceso %d", pid);
        return;
    }
=======
    t_pcb* pcb = cpu_encontrada->pcb;
    cambiar_estado(pcb, EXIT_P);
    cpu_encontrada->pcb = NULL;
>>>>>>> temp-fix

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria_local);
    
    int cod_op = recibir_operacion(socket_memoria_local);
    if (cod_op == M_K_PROCESO_FINALIZADO) {
<<<<<<< HEAD
        // Loguear métricas antes de liberar el PCB
        loguear_metricas_proceso(pcb);
        log_info(kernel_logger, "## (%d) - Finaliza el proceso", pid);
        
        // Liberar PCB
        free(pcb->archivo);
        free(pcb);
        
        // Intentar mover más procesos de NEW a READY
        planificador_largo_plazo();
        
        despachar_a_cpu();
=======
        log_info(kernel_logger, "Memoria confirmó finalización del proceso");
        planificador_corto_plazo();
>>>>>>> temp-fix
    } 
    
    liberar_conexion(socket_memoria_local);
}

//terminar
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
    cambiar_estado_proceso(pcb, BLOCKED);
    
    // Conectar con memoria para el dump
    int socket_memoria_local = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (socket_memoria_local == -1) {
        log_error(kernel_logger, "Error al conectar con memoria para dump del proceso %d", pid);
        return;
    }
    
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_MEMORY_DUMP, buffer);
    enviar_paquete(paquete, socket_memoria_local);

    int cod_op = recibir_operacion(socket_memoria_local);
    if (cod_op == M_K_DUMP_FINALIZADO) {
        // Desbloquear el proceso y enviarlo a READY
        cambiar_estado_proceso(pcb, READY);
        
        // Resetear tiempo de inicio para la próxima ejecución
        pcb->tiempo_inicio_ejecucion = 0;
        pcb->tiempo_ejecutado_actual = 0;
        
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        
        despachar_a_cpu();
    } else {
        // Error en dump: enviar proceso a EXIT
        log_error(kernel_logger, "Error en dump de memoria para PID %d", pid);
        cambiar_estado_proceso(pcb, EXIT_P);
        
        // Liberar PCB
        free(pcb->archivo);
        free(pcb);
        
        despachar_a_cpu();
    }
    
    liberar_conexion(socket_memoria_local);
}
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
    
    t_pcb* pcb = cpu_encontrada->pcb;
<<<<<<< HEAD
    cpu_encontrada->pcb = NULL;
    pcb->estado_actual = EXIT_P;
=======
    cambiar_estado(pcb, EXIT_P);
    cpu_encontrada->pcb = NULL;
>>>>>>> temp-fix

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_PROCESO_FINALIZADO) {
<<<<<<< HEAD
        // Liberar PCB
        free(pcb->archivo);
        free(pcb);
        
        despachar_a_cpu();
=======
        log_info(kernel_logger, "Memoria confirmó finalización del proceso");
        planificador_corto_plazo();
>>>>>>> temp-fix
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

    if (pcb_io == NULL) {
        log_error(kernel_logger, "Fallo al reservar memoria para PCB IO");
        return;
    }

    // Buscar el proceso en las CPUs con mutex para evitar condiciones de carrera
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
        log_error(kernel_logger, "No se encontró el proceso con PID %d para IO", pid);
        free(pcb_io);
        return;
    }

<<<<<<< HEAD
    log_info(kernel_logger, "## (%d) - Solicitó syscall: IO", pid);
    
    // Verifico que exista el io
    if (!dictionary_has_key(ios, nombre_io)) {
        log_error(kernel_logger, "## (%d) - Intento de IO en dispositivo inexistente: %s", pid, nombre_io);
        pcb->estado_actual = EXIT_P;
        free(pcb->archivo);
=======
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
        cambiar_estado(pcb, EXIT_P);
>>>>>>> temp-fix
        free(pcb);
        free(pcb_io);
        return;
    }

<<<<<<< HEAD
    // Bloquear la pcb y la encolo en el io solicitado
    cambiar_estado_proceso(pcb, BLOCKED);
=======
    // Bloqeo la pcb y la encolo en el io solicitado
    cambiar_estado(pcb, BLOCKED);
>>>>>>> temp-fix
    pcb->PC = pc;
    pcb_io->pcb = pcb;
    pcb_io->tiempo_io = tiempo;
    
    pthread_mutex_lock(&mutex_ios);
    t_io* io = dictionary_get(ios, nombre_io);
    queue_push(io->procesos, pcb_io);
    pthread_mutex_unlock(&mutex_ios);

    log_info(kernel_logger, "## (%d) - Bloqueado por IO: %s", pcb->PID, nombre_io);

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

    // Resetear tiempo de inicio para la próxima ejecución
    pcb_io->pcb->tiempo_inicio_ejecucion = 0;
    pcb_io->pcb->tiempo_ejecutado_actual = 0;

    // Usar la función que verifica SRT al agregar a READY
    agregar_a_ready_y_verificar_srt(pcb_io->pcb);

    log_info(kernel_logger, "## (%d) finalizó IO y pasa a READY", pcb_io->pcb->PID);

    // Liberar la estructura pcb_io
    free(pcb_io);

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