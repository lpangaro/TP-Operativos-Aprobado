#include "../include/kernel.h"


int main(int argc, char* argv[]) {

    kernel_logger = log_create("kernel.log", "LOGGER KERNEL", 1, LOG_LEVEL_INFO);
    if(kernel_logger == NULL) {
        perror("Fallo en KERNEL logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    kernel_config = config_create("../kernel.config");
    if(kernel_config == NULL){
        perror("Fallo en KERNEL config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    // Para las conexiones
    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_int_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_int_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_int_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_int_value(kernel_config, "PUERTO_ESCUCHA_IO");
    
    // Para otras cositas 
    ALGORITMO_CORTO_PLAZO = config_get_int_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALGORITMO_INGRESO_A_READY = config_get_int_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALFA = config_get_int_value(kernel_config, "ALFA");
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_int_value(kernel_config, "LOG_LEVEL");

    return 0;
}
