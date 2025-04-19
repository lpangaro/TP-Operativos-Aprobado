#include "../include/cpu_kernel_dispatch.h"
#include "../include/kernel.h"

void atender_cpu_kernel_dispatch(){
    bool control_key =1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_cpu_dispatch);
	    switch (cod_op) {
	    case MENSAJE:
		
		    break;
	    case PAQUETE:
		
		    log_info(kernel_logger, "Me llegaron los siguientes valores:\n");
		
		    break;
	    case -1:
		    log_error(kernel_logger, "El CPU se desconecto. Terminando servidor");
		    control_key = 0;
	    default:
		    log_warning(kernel_logger,"Operacion desconocida de CPU Dispatch.");
		    break;
	}
}}