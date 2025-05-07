#include "pcb.h"
#include <utils/utils.h>

void enviar_pcb(t_PCB *pcb, int socket, op_code cod_op)
{
    t_buffer *buffer = crear_buffer(); 
    t_paquete *paquete = crear_paquete(cod_op, buffer);
    
    serializar_pcb(paquete,pcb);
    
    enviar_paquete(paquete,socket);
}

t_PCB *recibir_pcb(int socket)
{
    t_buffer *buffer = crear_buffer();
    
    buffer->stream = recibir_buffer(socket);

    t_PCB* pcb = deserializar_pcb(buffer);
    
    eliminar_buffer(buffer);

    return pcb;
}

t_PCB* deserializar_pcb(t_buffer *buffer)
{   
    int desplazamiento = 0;
    //Asigno memoria dinamica para el contexto
    t_PCB *pcb = malloc(sizeof(t_PCB));  //Se libera en liberar_contexto(*pcb)

    //Copio en el contexto los campos y actualizo el desplazamiento
    memcpy(&(pcb->pid), buffer->stream + desplazamiento, sizeof(pcb->pid));
    desplazamiento += sizeof(pcb->pid);
    
    memcpy(&(pcb->pc), buffer->stream + desplazamiento, sizeof(pcb->pc));
    desplazamiento += sizeof(pcb->pc);
    
    return pcb;
}

void serializar_pcb(t_paquete *paquete,t_PCB *pcb)
{
    agregar_a_paquete(paquete, &(pcb->pid), sizeof(int));
    agregar_a_paquete(paquete, &(pcb->pc), sizeof(int));
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int bytes)
{
	t_buffer *buffer = paquete->buffer;
	buffer->stream = realloc(buffer->stream, buffer->size + bytes);
	memcpy(buffer->stream + buffer->size, valor, bytes);
	buffer->size += bytes;
}