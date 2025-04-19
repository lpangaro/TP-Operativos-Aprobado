#include "../include/cpu_memoria.h"
#include "../include/memoria.h"

void atender_cpu_memoria(){
    bool control_key =1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_cpu);
	    switch (cod_op) {
	    case MENSAJE:
		
		    break;
	    case PAQUETE:
		
		    log_info(memoria_logger, "Me llegaron los siguientes valores:\n");
		
		    break;
	    case -1:
		    log_error(memoria_logger, "El CPU se desconecto. Terminando servidor");
		    control_key = 0;
	    default:
		    log_warning(memoria_logger,"Operacion desconocida de CPU.");
		    break;
	}
}}