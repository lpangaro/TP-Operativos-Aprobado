#include "../include/memoria.h"

int main(int argc, char* argv[]) {

    memoria_logger = log_create("memoria.log", "LOGGER MEMORIA", 1, LOG_LEVEL_INFO);
    if(memoria_logger == NULL) {
        perror("Fallo en MEMORIA logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    memoria_config = config_create("../memoria.config");
    if(memoria_config == NULL){
        perror("Fallo en MEMORIA config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
      
    // Para las conexiones //
    PUERTO_ESCUCHA = config_get_int_value(kernel_config, "PUERTO_ESCUCHA");

    // Para otras cositas 
    TAM_MEMORIA = config_get_int_value(kernel_config, "TAM_MEMORIA"); 
    TAM_PAGINA = config_get_int_value(kernel_config, "TAM_PAGINA"); 
    ENTRADAS_POR_TABLA = config_get_int_value(kernel_config, "ENTRADAS_POR_TABLA"); 
    CANTIDAD_NIVELES = config_get_int_value(kernel_config, "CANTIDAD_NIVELES"); 
    RETARDO_MEMORIA = config_get_int_value(kernel_config, "RETARDO_MEMORIA"); 
    PATH_SWAPFILE = config_get_string_value(kernel_config, "PATH_SWAPFILE");
    RETARDO_SWAP = config_get_int_value(kernel_config, "RETARDO_SWAP"); 
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");
    DUMP_PATH = config_get_string_value(kernel_config, "DUMP_PATH");

    return 0;
}
