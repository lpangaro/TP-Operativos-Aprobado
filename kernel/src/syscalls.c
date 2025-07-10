#include "../include/kernel.h"
#include "../include/syscalls.h"
#include "../include/kernel_planificadores.h"



// ---------------------------------------- SYSCALL INIT PROC ----------------------------------------

void syscall_init_proc(int pid, char* archivo, int tamanio){
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    log_info(kernel_logger, "\x1B[38;2;255;128;0m## PID: %d - Solicitó syscall: INIT_PROC", pid);

    
    if (socket_memoria == -1) {
        log_error(kernel_logger, "Fallo al conectar con Memoria");
        return;
    }

    // WIP falta una espera activa para poder iniciar el proceso?
        // o en realidad nunca se debería "llegar" a esta funcion syscall_init_proc si hay procesos en la cola de suspended ready
        // creo que este if es una validación que debería hacerse previo a la llamada de la syscall. pendiente revisar
    if(queue_is_empty(cola_susp_ready)){ 
        proximo_pid++;
        crear_proceso(proximo_pid, archivo, tamanio);
        if(pid != 0) log_creacion_proceso(proximo_pid);
        // El planificador de largo plazo se ejecuta automaticamente en su hilo
    }
}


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
    nuevo_pcb->tiempo_ejecutado_cpu = NULL;
    nuevo_pcb->tiempo_en_blocked = NULL;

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
    
    log_info(kernel_logger, "\x1B[38;2;255;128;0m## PID: %d - Solicitó syscall: EXIT", pid);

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

    cambiar_estado(cpu_encontrada->pcb, EXIT_P); // Cambia el estado del PCB a EXIT_P
    cpu_encontrada->pcb = NULL;

    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, socket_memoria);
    
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_PROCESO_FINALIZADO) {
        log_debug(kernel_logger, "Memoria confirmó finalización del proceso");
        // El planificador de corto plazo se ejecuta automaticamente en su hilo
    } 
}


// ---------------------------------------- SYSCALL DUMP MEMORY ----------------------------------------


void syscall_dump_memory(int pid, int pc){
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

    log_info(kernel_logger, "\x1B[38;2;255;128;0m## PID: %d - Solicitó syscall: DUMP_MEMORY", pid);
    
    t_buffer* buffer = crear_buffer();
    cargar_int_al_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete(K_M_MEMORY_DUMP, buffer);
    enviar_paquete(paquete, socket_memoria);

    t_pcb* pcb = NULL;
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

    
    pcb = cpu_encontrada->pcb;
    cpu_encontrada->pcb = NULL;
    
    pcb->PC = pc;
    cambiar_estado(pcb, BLOCKED);

    actualizar_estimacion(pcb);

    pthread_t hilo_dump;
    pthread_create(&hilo_dump, NULL, (void*)recibir_dump, pcb);
    pthread_detach(hilo_dump);

}

void recibir_dump(t_pcb* pcb) {
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op == M_K_DUMP_FINALIZADO) {
        log_debug(kernel_logger, "Memoria confirmó que el dump fue completado");
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        cambiar_estado(pcb, READY);
        return;
    }else if (cod_op == M_K_DUMP_ERROR) {
        cambiar_estado(pcb, EXIT_P);
        free(pcb);
        return;
    }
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
        log_debug(kernel_logger, "Memoria confirmó finalización del proceso");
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

    t_pcb_io* pcb_io = malloc(sizeof(t_pcb_io)); //lina 212
    t_pcb* pcb = NULL;
    t_cpu* cpu_encontrada = NULL;

    if (pcb_io == NULL) {
        log_error(kernel_logger, "Fallo al reservar memoria para PCB IO");
        return;
    }

    pthread_mutex_lock(&mutex_cpus);
    
    void buscar_cpu_por_pid(char* key, void* value) {
    t_cpu* cpu = (t_cpu*)value;
        if (cpu->pcb != NULL && cpu->pcb->PID == pid) {
            cpu_encontrada = cpu;
        }
    }

    dictionary_iterator(cpus, buscar_cpu_por_pid);

    if (cpu_encontrada == NULL) {
        pthread_mutex_unlock(&mutex_cpus);
        log_error(kernel_logger, "No se encontró ninguna CPU ejecutando el PID %d", pid);
        free(pcb_io);
        return;
    }

    log_info(kernel_logger, "\x1B[38;2;255;128;0m## PID: %d - Solicitó syscall: I/O", pid);

    pcb = cpu_encontrada->pcb;
    cpu_encontrada->pcb = NULL;
    
    pthread_mutex_unlock(&mutex_cpus);

    actualizar_estimacion(pcb);

    // Verifico que exista el io
    if (!dictionary_has_key(ios, nombre_io)) {
        log_error(kernel_logger, "PID: %d - Intento de IO en dispositivo inexistente: %s", pid, nombre_io);
        pcb->estado_actual = EXIT_P;
        log_info(kernel_logger, "PID: %d Pasa del estado \x1b[34mEXECUTE \033[0mal estado \x1b[34mEXIT", pid);
        free(pcb);
        free(pcb_io);
        return;
    }

    // Bloquear la pcb y la encolo en el io solicitado
    cambiar_estado(pcb, BLOCKED);  //inicio un timer dentro de la funcion
    if (pcb->tiempo_en_blocked != NULL) { //ESTA ES LA LINEA 255
        temporal_stop(pcb->tiempo_en_blocked);
        temporal_destroy(pcb->tiempo_en_blocked);
    }
    pcb->tiempo_en_blocked = temporal_create();
    pcb->PC = pc; // Actualizo el PC para que vuelva al mismo lugar después de la IO
    pcb_io->pcb = pcb;
    pcb_io->tiempo_io = tiempo;
    
    pthread_mutex_lock(&mutex_lista_blocked);
    list_add(lista_blocked, pcb);
    pthread_mutex_unlock(&mutex_lista_blocked);
    planificador_mediano_plazo(pcb);
    
    t_io* io = dictionary_get(ios, nombre_io);
    queue_push(io->procesos, pcb_io);

    log_info(kernel_logger, "PID: %d - Bloqueado por IO: %s", pcb->PID, nombre_io);
    // log_info(kernel_logger, "PID: %d Pasa del estado \x1b[34mEXECUTE\033[0m al estado \x1b[34mBLOCKED", pcb->PID);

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

    char* socket_str = string_itoa(socket_libre);
    t_dispositivo_io* dispositivo_libre = dictionary_get(dispositivos, socket_str);
    free(socket_str);
    dispositivo_libre->pcb_io = pcb_io;
    pthread_mutex_unlock(&mutex_dispositivos);

    //Ejecuto el proceso del respectivo dispositivo
    enviar_peticion_io(socket_libre, pcb_io->pcb->PID, pcb_io->tiempo_io);
    log_debug(kernel_logger, "Se envió el proceso %d al dispositivo IO (%s)", pcb_io->pcb->PID, nombre_io);
}

void atender_fin_io(int socket) {
    pthread_mutex_lock(&mutex_dispositivos);
    //Me traigo el dispositivo que terminó
    char* socket_str = string_itoa(socket);
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, socket_str);
    free(socket_str);
    if (dispositivo == NULL || dispositivo->pcb_io == NULL) {
        pthread_mutex_unlock(&mutex_dispositivos);
        return;
    }

    //Extraigo su proceso que estaba ejecutando
    t_pcb_io* pcb_io = dispositivo->pcb_io;
    dispositivo->pcb_io = NULL;
    pthread_mutex_unlock(&mutex_dispositivos);
    
    // Usar mutex para verificar si el proceso está en lista_susp_blocked
    pthread_mutex_lock(&mutex_lista_susp_blocked);
    int posicion = posicionDeProcesoEnLista(lista_susp_blocked, pcb_io->pcb->PID);
    pthread_mutex_unlock(&mutex_lista_susp_blocked);
    
    if (posicion != -1) {  //SUSP_BLOCKED => SUSP_READY
        agregar_a_susp_ready(pcb_io->pcb);
    }
    else { //BLOCKED => READY
        // Remover de lista_blocked si está ahí
        pthread_mutex_lock(&mutex_lista_blocked);
        int posicion_blocked = posicionDeProcesoEnLista(lista_blocked, pcb_io->pcb->PID);
        if (posicion_blocked != -1) {
            list_remove(lista_blocked, posicion_blocked);
        }
        pthread_mutex_unlock(&mutex_lista_blocked);
        
        cambiar_estado(pcb_io->pcb, READY);
        pthread_mutex_lock(&mutex_cola_ready);
        queue_push(cola_ready, pcb_io->pcb);
        pthread_mutex_unlock(&mutex_cola_ready);
        
        // IMPORTANTE: Activar inmediatamente el planificador de corto plazo
        // para que el proceso continúe ejecutando sus instrucciones sin delay
        log_info(kernel_logger, "PID: %d finalizó IO y pasa a \x1b[34mREADY\033[0m - activando planificador de corto plazo", pcb_io->pcb->PID);
        planificador_corto_plazo();
    }
    

    //Ejecuto el siguiente en la espera de su IO
    ejecutar_siguiente(dispositivo->nombre_io);
}

void atender_desconexion_io(int socket) {
    pthread_mutex_lock(&mutex_dispositivos);
    
    char* socket_str = string_itoa(socket);
    t_dispositivo_io* dispositivo = dictionary_get(dispositivos, socket_str);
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
        syscall_exit(pcb_io->pcb->PID);
        log_info(kernel_logger, "PID: %d - Finaliza por desconexión de IO (%s)", pcb_io->pcb->PID, dispositivo->nombre_io);
    }

    dictionary_remove(dispositivos, socket_str);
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

    
    free(socket_str);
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

    char* clave = string_itoa(socket);
    pthread_mutex_lock(&mutex_dispositivos);
    dictionary_put(dispositivos, strdup(clave), dispositivo);
    // dictionary_put(dispositivos, string_itoa(socket), dispositivo);
    pthread_mutex_unlock(&mutex_dispositivos);
    free(clave);

    pthread_mutex_lock(&mutex_ios);
    io = dictionary_get(ios, nombre_io);
    io->conectados++;
    pthread_mutex_unlock(&mutex_ios);

    log_debug(kernel_logger, "Dispositivo I/O conectado: %s", nombre_io);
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