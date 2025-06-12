#ifndef CPU_MEMORIA_H_
#define CPU_MEMORIA_H_

#include <stdio.h>
#include <stdlib.h>
#include <utils/utils.h>

void cargar_bytes_al_buffer(t_buffer* buffer, void* origen, int cantidad);
void extraer_bytes_del_buffer(t_buffer* buffer, void* destino, int cantidad);



#endif
