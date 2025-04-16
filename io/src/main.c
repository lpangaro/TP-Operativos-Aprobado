#include "../include/io.h"

int main(int argc, char* argv[]) {
    io_logger = log_create("io.log", "LOGGER I/O", 1, LOG_LEVEL_INFO);
    if(io_logger == NULL) {
        perror("Fallo en I/O logger: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }
    
    io_config = config_create("../io.config");
    if(io_config == NULL){
        perror("Fallo en I/O config: no se pudo crear. ");
        exit(EXIT_FAILURE);
    }

    return 0;
}
