#include "../include/kernel_memoria.h"
#include "../include/memoria.h"

void atender_kernel_memoria(){
	bool control_key = 1;
    while (control_key) {
	    int cod_op = recibir_operacion(socket_kernel);
	    switch (cod_op) {
	    case HANDSHAKE:
		    break;
	    case PAQUETE:
		
		    log_info(memoria_logger, "Me llegaron los siguientes valores:\n");
		
		    break;
	    case -1:
		    log_error(memoria_logger, "El kernel se desconecto. Terminando servidor");
		    control_key = 0;

			break;
	    default:
		    log_warning(memoria_logger,"Operacion desconocida de kernel.");
		    break;
	}
}}
/*
void conectar_con_kernel(int *socket_kernel)
{   

    int pid;
    int desplazamiento;
  
    while(1)
    {
        t_buffer *buffer = crear_buffer();
        t_paquete *paquete;
        op_code cod_op = recibir_operacion(socket_kernel);
        buffer = recibir_buffer(socket_kernel);
        desplazamiento = 0;
        int num_pag;
        int zandunga;
        switch (cod_op)
        {
        case CREAR_PROCESO:

            crear_proceso(buffer);
            send(*socket_kernel, &zandunga, sizeof(int), 0);
            break;
        

        case LIBERAR_ESTRUCTURAS:

            memcpy(&pid, buffer->stream + desplazamiento , sizeof(int));
            finalizar_proceso(pid);
            paquete = crear_paquete(LIBERADAS);
            enviar_paquete(paquete,*socket_kernel);

            break;
        default:
        
            log_error(memoria, "El cliente KERNEL se desconectó.");
            break;
        }
        liberar_buffer(buffer);
    }
   
    

    
}
*/
