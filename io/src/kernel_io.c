#include "../include/kernel_io.h"
#include "../include/io.h"

void atender_kernel_io(){
    while (control_key) {
	    int cod_op = recibir_operacion(socket_kernel);
	    switch (cod_op) {
	    case MENSAJE:
           
		    break;
	    case PAQUETE:
		
		    //esperar peticiones de kernel

			//peticion recibida 
			//-> iniciar un usleep por el tiempo indicd en la request
			// Inicio de IO: “## PID: <PID> - Inicio de IO - Tiempo: <TIEMPO_IO>”

			//solicitud finalizada: informar a kernel
			// Finalización de IO: “## PID: <PID> - Fin de IO”.

			//esperar mas peticiones
			
		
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