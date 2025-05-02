#include "../include/cpu.h"

int cant_interrupciones;
/*
void ciclo_de_instrucciones(void* algo){
    t_instruccion *instruccion_a_ejecutar;
    cant_interrupciones = 0;
    // pthread_t hilo_interrupciones;
    // pthread_create(&hilo_interrupciones, NULL, (void*)check_interrupt, ctx);//hilo que recibe interrupciones del KERNEL

    while(pc != NULL && cant_interrupciones == 0){
        instruccion_a_ejecutar = fetch(pid, pc); //de donde saco el pid y pc aca?
        //LIBERAR LA MEMORIA DE instruccion_a_ejecutar!!!!

        if(!decode(instruccion_a_ejecutar)) { //si no
            pc++;
        }

        t_operacion operacion = execute(instruccion_a_ejecutar, pc);

        switch(operacion) {
            case NOOP:

                break;

            case READ:

                break;
            
            case WRITE:

                break;

            case GOTO:

                break;
        }



    }

    // if(hayInterrupcion){
    //     sem_post(&recibir_instruccion);
    //     pthread_join(hilo_interrupciones, NULL);
    //  }
    //  else{
    //      pthread_cancel(hilo_interrupciones);
    //  }
            
    
    // free(instruccion_a_ejecutar);

}
*/


bool decode(t_instruccion* instruccion) {

    t_operacion operacion = instruccion->operacion;
    return (operacion == NOOP || operacion == READ || operacion == WRITE || operacion == GOTO);
}