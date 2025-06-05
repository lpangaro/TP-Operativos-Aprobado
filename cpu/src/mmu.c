#include "mmu.h"
void iniciar_Cache(void) {
    
}

void iniciar_TLB(void){
    lista_tlb = list_create();

    for(int i = 0; i < entradas_tlb(); i++){
        t_entrada_TLB* registro_tlb = malloc(sizeof(t_entrada_TLB));
        registro_tlb->numero_pagina = -1;
        registro_tlb->marco = -1;
        registro_tlb->tstamp_creado = time(NULL);
        registro_tlb->tstamp_ultima_vez_usado = time(NULL);

        list_add(lista_tlb, registro_tlb);
    }
}

t_entrada_TLB* buscar_en_TLB(int numero_pagina){
    t_entrada_TLB* registro_tlb;
    for(int i = 0; i < list_size(lista_tlb); i++){
        registro_tlb = list_get(lista_tlb, i);
        if(registro_tlb->numero_pagina == numero_pagina)
            return registro_tlb;
    }
    return NULL; // No se encontro la pagina en la t_entrada_TLB
}

int traducir_dir_logica(int direccion_logica, t_log* logger) {
	//TODO FALTA CACHE

    int direccion_fisica;
    int nro_pagina = direccion_logica / tam_pagina;
    int desplazamiento = direccion_logica % tam_pagina;

	int vec[cantidad_niveles];
    for (int X = 1; X <= cantidad_niveles; X++) {
        int divisor = (int)pow(entradas_tabla, cantidad_niveles - X); //indices de tabla de paginas
        vec[X-1] = (nro_pagina / divisor) % entradas_tabla;
    }

    log_info(logger, "Direccion logica: %d", direccion_logica);
    log_info(logger, "Numero de pagina: %d | Desplazamiento: %d", nro_pagina, desplazamiento);

    t_entrada_TLB* verifiTLB = buscar_en_TLB(nro_pagina);
    if(verifiTLB != NULL){ //Existe la pagina en t_entrada_TLB
        verifiTLB->tstamp_ultima_vez_usado = time(NULL);

        int marco = verifiTLB->marco;
        direccion_fisica = marco * tam_pagina + desplazamiento;
        log_info(logger, "TLB HIT - Dirección física: %d", direccion_fisica);
    }
    else { //No esta en la t_entrada_TLB
        verifiTLB = malloc(sizeof(t_entrada_TLB));
        int marco = solicitar_direcciones_memoria(vec, cantidad_niveles, cpu_logger, nro_pagina);

        verifiTLB->marco = marco;
        verifiTLB->numero_pagina = nro_pagina;
        verifiTLB->tstamp_creado = time(NULL);
        verifiTLB->tstamp_ultima_vez_usado =time(NULL);
        actualizar_TLB(verifiTLB);    

        direccion_fisica = marco * tam_pagina + desplazamiento;
        log_info(logger, "TLB MISS - Dirección física: %d", direccion_fisica);
    }
    return direccion_fisica;
}
    
void actualizar_TLB(t_entrada_TLB* registro_tlb_nuevo){
	registro_tlb_nuevo->tstamp_ultima_vez_usado = time(NULL);

	int indice_reemplazo_tlb = existe_entrada_con_marco(registro_tlb_nuevo);
	if(indice_reemplazo_tlb != -1){
		list_replace_and_destroy_element(lista_tlb, indice_reemplazo_tlb, registro_tlb_nuevo, (void*)free);
	}
	else{
		indice_reemplazo_tlb = verificar_reemplazo_TLB();
		if(indice_reemplazo_tlb == -1){ // No hay lugares vacios
			if(strcmp(reemplazo_tlb(), "FIFO") == 0){
				reemplazar_TLB_FIFO(registro_tlb_nuevo);
			}
			else if(strcmp(reemplazo_tlb(), "LRU") == 0){
				reemplazar_TLB_LRU(registro_tlb_nuevo);
			}
		}
		else{ // Hay lugares vacios 
			list_replace_and_destroy_element(lista_tlb, indice_reemplazo_tlb, registro_tlb_nuevo, (void*)free);
		}
	}
}

void reemplazar_TLB_FIFO(t_entrada_TLB* registro_tlb_nuevo){
    int i, indice_registro_tlb_mas_viejo = 0;

    t_entrada_TLB* entrada_tlb_aux;

    t_entrada_TLB* registro_tlb_mas_viejo = list_get(lista_tlb, 0);

    for(i = 0; i < list_size(lista_tlb); i++){

        entrada_tlb_aux = list_get(lista_tlb, i);

        if(difftime(registro_tlb_mas_viejo -> tstamp_creado, entrada_tlb_aux -> tstamp_creado) > 0){
            indice_registro_tlb_mas_viejo = i;
            registro_tlb_mas_viejo = entrada_tlb_aux;
        }
    }

    list_replace_and_destroy_element(lista_tlb, indice_registro_tlb_mas_viejo, registro_tlb_nuevo, (void*)free);
}

void reemplazar_TLB_LRU(t_entrada_TLB* registro_tlb_nuevo){
    int indice_mas_viejo_tlb = 0;

    t_entrada_TLB* entrada_tlb_aux;

    t_entrada_TLB* tlb_mas_viejo = list_get(lista_tlb, 0);

    for(int i = 0; i < list_size(lista_tlb); i++){

        entrada_tlb_aux = list_get(lista_tlb, i);

        if(difftime(tlb_mas_viejo -> tstamp_ultima_vez_usado, entrada_tlb_aux -> tstamp_ultima_vez_usado) > 0){
            indice_mas_viejo_tlb = i;
            tlb_mas_viejo = entrada_tlb_aux;
        }
    }
    
    list_replace_and_destroy_element(lista_tlb, indice_mas_viejo_tlb, registro_tlb_nuevo, (void*)free);
}

int verificar_reemplazo_TLB(void){
	t_entrada_TLB* entrada_tlb_aux;

	for(int i = 0; i < list_size(lista_tlb); i++){
		entrada_tlb_aux = list_get(lista_tlb, i);

		if(entrada_tlb_aux->numero_pagina == -1)
			return i; //Retorna el indice del registro t_entrada_TLB vacio
	}

	return -1; // Retorna -1 si no hay registros t_entrada_TLB vacios
}

int existe_entrada_con_marco(t_entrada_TLB* registro_tlb_nuevo){
	int i;
	t_entrada_TLB * entrada_tlb_aux;
	for(i = 0; i < list_size(lista_tlb); i++){
		entrada_tlb_aux = list_get(lista_tlb, i);

		if(entrada_tlb_aux->marco == registro_tlb_nuevo->marco)
			return i;
	}
	return -1;
}

int solicitar_direcciones_memoria(int vec[], int cantidad_niveles, t_log* cpu_logger, int nro_pagina) { //MMU
	t_buffer* buffer_peticion = crear_buffer();
	cargar_int_al_buffer(buffer_peticion, pid);
	cargar_int_al_buffer(buffer_peticion, nro_pagina);

	for(int j=0 ; j<cantidad_niveles ; j++){
		cargar_int_al_buffer(buffer_peticion, vec[j]); //indices de tabla de paginas
	}

	t_paquete* paquete = crear_paquete(CPU_M_ACCESO_TABLA_PAGINAS, buffer_peticion);
	enviar_paquete(paquete, socket_memoria);

	if(recibir_operacion(socket_memoria) == M_CPU_RESPUESTA_DIRECCION_FISICA) {
		t_buffer* buffer = recibir_buffer(socket_memoria);
		int frame = extraer_int_del_buffer(buffer);    
		eliminar_buffer(buffer);
		return frame;
	} 
	else {
		log_debug(cpu_logger, "Memoria me contestó otra cosa");
		return -1; // Si no se pudo obtener el marco, retornar un valor de error
	}
}