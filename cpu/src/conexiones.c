#include "../include/cpu.h"

void conexiones(char* cpu_id) {

    conectar_memoria();
    conectar_kernel(cpu_id);

    atender_memoria();
    atender_kernel();
}

void conectar_kernel(char* cpu_id){
    socket_kernel_dispatch = crear_conexion(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    if(socket_kernel_dispatch == -1) {
        log_error(cpu_logger, "ERROR al conectarse con kernel dispatch");
        exit(-1);
    }
    else {
        log_info(cpu_logger, "Conectado a KERNEL DISPATCH");
        log_info(cpu_logger, "HANDSHAKE - CPU ID a enviar: %s", cpu_id);

        t_buffer* buffer = crear_buffer();
        cargar_string_al_buffer(buffer, cpu_id);

        t_paquete* paquete = crear_paquete(PAQUETE, buffer);
        enviar_paquete(paquete, socket_kernel_dispatch);

        eliminar_paquete(paquete);
    }
    
    socket_kernel_interrupt = crear_conexion(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);
    if(socket_kernel_interrupt == -1) {
        log_error(cpu_logger, "ERROR al conectarse con kernel interrupt");
        exit(-1);
    }
    else {
        log_info(cpu_logger, "Conectado a KERNEL INTERRUPT");
        log_info(cpu_logger, "HANDSHAKE - CPU ID a enviar: %s", cpu_id);

        t_buffer* buffer = crear_buffer();
        cargar_string_al_buffer(buffer, cpu_id);

        t_paquete* paquete = crear_paquete(PAQUETE, buffer);
        enviar_paquete(paquete, socket_kernel_interrupt);

        eliminar_paquete(paquete);
    }
}

void conectar_memoria() {
    //Me conecto a memoria
    socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if(socket_memoria == -1) {
        log_error(cpu_logger, "ERROR al conectarse con memoria");
        exit(-1);
    }

    else log_info(cpu_logger, "Conectado a MEMORIA");
}

void atender_kernel() { //Atiendo los mensajes de KERNEL DISPATCH (como cliente)

    pthread_t hilo_cpu_interrupt;
    pthread_t hilo_cpu_dispatch;

    if(pthread_create(&hilo_cpu_dispatch, NULL, (void*) atender_kernel_cpu_dispatch,NULL) != 0){
        log_error(cpu_logger, "ERROR al crear el hilo con para atender el kernel dispatch");
    }

    if(pthread_create(&hilo_cpu_interrupt, NULL, (void*) atender_kernel_cpu_interrupt,NULL) != 0){
        log_error(cpu_logger, "ERROR al crear el hilo con para atender el kernel interrupt");
    }

    pthread_detach(hilo_cpu_dispatch);
    pthread_detach(hilo_cpu_interrupt);
}



void atender_memoria() { //Atiendo los mensajes de memoria (como cliente)
    pthread_t hilo_memoria;

    if(pthread_create(&hilo_memoria, NULL, (void*) atender_memoria_cpu,NULL) != 0){
        log_error(cpu_logger, "ERROR al crear el hilo con la memoria");
    }

    pthread_join(hilo_memoria, NULL);
}

void esperar_hilos(){
    // pthread_join(hilo_memoria, NULL);


}

void realizar_handshake() {
    //TODO
}


void cerrar_cpu() {
    //Conexiones
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_kernel_dispatch);
    liberar_conexion(socket_kernel_interrupt);

    //Config
    config_destroy(cpu_config);
    
    //Logs
    log_destroy(cpu_logger);

    //Semaforos ... (proximamente)
}