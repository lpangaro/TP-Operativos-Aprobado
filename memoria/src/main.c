#include "../include/memoria.h"

int main(int argc, char* argv[]) {

    /* INICIALIZAR MEMORIA */

    inicializar_config();
    inicializar_logger();


    // -------------------- OPEN SERVER FOR KERNEL AND CPUs  -------------------

    socket_server = iniciar_servidor(puerto_escucha(), memoria_logger, "MEMORIA INICIADA COMO SERVIDOR");


    // -------------------- ACCEPT CONNECTIONS  --------------------

    int client_socket;
    int *fd_conexion_kernel;
    t_list *cpu_conectados = list_create();
    
    while(true){
        // Aceptar conexión
        client_socket = accept(socket_server, NULL, NULL);

        // Validar conexión
        if(client_socket < 0){
            log_error(memoria_logger, "Error aceptando conexión con cliente nuevo.");
        } else{
            log_trace(memoria_logger, "Nuevo cliente aceptado.");
        }

        // Crear un hilo para gestionar la conexión
        pthread_t thread;
        int* p_socket = malloc(sizeof(int)); // Asignar memoria para el socket

        *p_socket = client_socket;

        if (pthread_create(&thread, NULL, handle_connection, p_socket) != 0) {
            log_error(memoria_logger, "No se pudo crear hilo para nueva conexión.");
            close(client_socket);
            free(p_socket);
        } else {
            pthread_detach(thread); // Liberar recursos automáticamente cuando el hilo termine
        }

    }


    // ---------------------------------------- TERMINATION ----------------------------------------

    liberar_conexion(socket_server);
    config_destroy(memoria_config);
    log_destroy(memoria_logger);

/* 
    // Iniciar servidor de memoria
    socket_memoria = iniciar_servidor(puerto_escucha(), memoria_logger, "MEMORIA INICIADA COMO SERVIDOR");

    // Esperar conexion de kernel
    socket_kernel = esperar_cliente(socket_memoria, memoria_logger, "Kernel conectado a MEMORIA");

    //Atender los mensajes de CPU
    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu, NULL, (void*) escuchar_cpu_memoria,NULL);

    //Atender los mensajes de kernel
    pthread_t hilo_kernel;
    pthread_create(&hilo_kernel, NULL, (void*) atender_kernel_memoria,NULL);
    pthread_join(hilo_kernel, NULL);
    
    //Liberar memoria
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_kernel);
    // liberar_conexion(socket_cpu);
    config_destroy(memoria_config);
    log_destroy(memoria_logger); */

    return EXIT_SUCCESS;
}
