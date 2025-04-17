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
     //log_info(kernel_logger, "socket kernel dispatch: %d", socket_kernel);
     socket_kernel_interrupt = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger, "KERNEL INTERRUPT INICIADO COMO SERVIDOR.");
     //log_info(kernel_logger, "socket kernel interrupt: %d", socket_kernel);
    // Iniciar servidor de KERNEL IO
     socket_kernel = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger, "KERNEL INICIADO esperando a I/O.");
     //log_info(kernel_logger, "socket kernel io: %d", socket_kernel);
    // Conectarse a Memoria
     socket_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);

     
     // Esperar conexion CPU

     socket_cpu_dispatch = esperar_cliente(socket_kernel_dispatch, kernel_logger, "CPU Dispatch" );
     socket_cpu_interrupt = esperar_cliente(socket_kernel_interrupt, kernel_logger, "CPU Interrupt");
     
     // Esperar conexion de IO
     socket_io = esperar_cliente(socket_kernel, kernel_logger, "I/O conectado a KERNEL");   


    // Finalizar Kernel
    //TODO: liberar memoria?



    return 0;
}
