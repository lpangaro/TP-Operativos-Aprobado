#include "../include/kernel_io.h"
#include "../include/io.h"

void atender_kernel_io(){
    while (control_key) {
	    int cod_op = recibir_operacion(socket_kernel);
	    switch (cod_op) {
	    case MENSAJE:
           
		    break;
	    case PAQUETE:
		
		    log_info(io_logger, "Me llegaron los siguientes valores:\n");
		
		    break;
	    case -1:
		    log_error(io_logger, "El Kernel se desconecto. Terminando servidor");
		    control_key = 0;
            break;
	    default:
		    log_warning(io_logger,"Operacion desconocida de kernel.");
		    break;
	}
}}