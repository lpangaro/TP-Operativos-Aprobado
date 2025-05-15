#include "../include/memoria_cpu.h"
#include "../include/cpu.h"

void atender_memoria_cpu(t_log* cpu_logger){
	bool control_key = 1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_memoria);
	    switch (cod_op) {
	    case M_CPU_RESPUESTA_INSTRUCCION:
		
			    t_buffer* buffer = recibir_buffer(socket_memoria);
				if(buffer == NULL) {
					printf("Error al recibir el buffer de memoria");
					exit(-1);
				}
													
				t_instruccion* instruccion = deserializar_instruccion_solicitada(buffer); 
				
				if (decode(instruccion)) { //necesitoo traduccion de memoria (es READ o WRITE)

					execute (pid, pc, instruccion, cpu_logger);
					

					destruir_instruccion(instruccion);
				}
				else if (!es_syscall(instruccion)) { // es GOTO o NOOP
					execute (pid, pc, instruccion, cpu_logger);


					destruir_instruccion(instruccion);
				}
				else {
					enviar_instruccion_a_kernel(pid, instruccion);


					destruir_instruccion(instruccion);
				}

		    break;
	    
	    case -1:
		    log_error(cpu_logger, "La memoria se desconecto. Terminando servidor");
		    control_key = 0;

			break;
	    default:
		    log_warning(cpu_logger,"Operacion desconocida de memoria.");
		    break;
		}
	}
}

