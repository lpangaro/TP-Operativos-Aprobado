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
    
    return 0;
}
