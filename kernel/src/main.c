#include "../include/kernel.h"


int main(int argc, char* argv[]) {
    kernel_logger = log_create("kernel.log", "LOGGER KERNEL", 1, LOG_LEVEL_INFO);
    if(kernel_logger == NULL) {
        perror("Fallo en KERNEL logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    kernel_config = config_create("kernel.config");
    if(kernel_config == NULL){
        perror("Fallo en KERNEL config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    // Para las conexiones
    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");

    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");
    
    // Para otras cositas 
    ALGORITMO_CORTO_PLAZO = config_get_string_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALGORITMO_INGRESO_A_READY = config_get_string_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALFA = config_get_int_value(kernel_config, "ALFA");
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");


    /* CONEXIONES */
    // Iniciar servidor de KERNEL CPU
     socket_kernel_dispatch = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger, "KERNEL DISPATCH INICIADO COMO SERVIDOR.");
    
     socket_kernel_interrupt = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger, "KERNEL INTERRUPT INICIADO COMO SERVIDOR.");
    
    // Iniciar servidor de KERNEL IO
     socket_kernel = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger, "KERNEL INICIADO esperando a I/O.");
     
    // Conectarse a Memoria
     socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

     
     // Esperar conexion CPU

     socket_cpu_dispatch = esperar_cliente(socket_kernel_dispatch, kernel_logger, "CPU Dispatch" );
     socket_cpu_interrupt = esperar_cliente(socket_kernel_interrupt, kernel_logger, "CPU Interrupt");
     
     // Esperar conexion de IO
     socket_io = esperar_cliente(socket_kernel, kernel_logger, "I/O conectado a KERNEL");   

    //Hacer esto para cada modulo.
    //Atender los mensajes de CPU dispatch
    pthread_t hilo_cpu_dispatch;
    pthread_create(&hilo_cpu_dispatch, NULL, (void*) atender_cpu_kernel_dispatch,NULL);
    pthread_detach(hilo_cpu_dispatch);
    //Atender los mensajes de CPU interrupt
    pthread_t hilo_cpu_interrupt;
    pthread_create(&hilo_cpu_interrupt, NULL, (void*) atender_cpu_kernel_interrupt,NULL);
    pthread_detach(hilo_cpu_interrupt);
    //Atender los mensajes de I/O
    pthread_t hilo_io;
    pthread_create(&hilo_io, NULL, (void*) atender_io_kernel,NULL);
    pthread_detach(hilo_io);
    //Atender los mensajes de memoria (como cliente)
    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, (void*) atender_memoria_kernel,NULL);
    pthread_join(hilo_memoria, NULL);

    // Finalizar Kernel
    //Liberar memoria
    liberar_conexion(socket_memoria);
    liberar_conexion(socket_kernel);
    liberar_conexion(socket_kernel_dispatch);
    liberar_conexion(socket_kernel_interrupt);
    config_destroy(kernel_config);
    log_destroy(kernel_logger);


    return EXIT_SUCCESS;
}
