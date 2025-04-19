#include "../include/io.h"

int main(int argc, char* argv[]) {

    io_logger = log_create("io.log", "LOGGER I/O", 1, LOG_LEVEL_INFO);
    if(io_logger == NULL) {
        perror("Fallo en I/O logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    io_config = config_create("io.config");
    if(io_config == NULL){
        perror("Fallo en I/O config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    // Para las conexiones //
    IP_KERNEL = config_get_string_value(io_config, "IP_KERNEL");
    PUERTO_KERNEL = config_get_string_value(io_config, "PUERTO_KERNEL");

    // Para otras cositas 
    LOG_LEVEL = config_get_string_value(io_config, "LOG_LEVEL");

    /* CONEXIONES */
    // Conectarse a kernel
    socket_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);
    log_info(io_logger, "Conectado a KERNEL");

    //Atender los mensajes de IO
    pthread_t hilo_kernel_io;
    pthread_create(&hilo_kernel_io, NULL, (void*) atender_kernel_io, NULL);
    pthread_join(hilo_kernel_io, NULL);

    //Liberar memoria
    liberar_conexion(socket_kernel);
    
    return 0;
}