#include <memoria.h>

/*
Archivo de configuración

TAM_MEMORIA=4096
TAM_PAGINA=64
ENTRADAS_POR_TABLA=4
CANTIDAD_NIVELES=3

TAM_MEMORIA hace referencia al void* que hay que reservar para la memoria de usuario. Es la memoria por la que competirán todos los procesos
TAM_PAGINA hace referencia a los bytes que tendrá cada página
ENTRADAS_POR_TABLA hace referencia a la cantidad de entradas (relación PAGINA | MARCO) que tendrá cada tabla
CANTIDAD_NIVELES hace referencia a la cantidad de tablas que puede tener un proceso
    En este caso, con los valores de ejemplo, la cantidad de bytes asignables totales en memoria para cada proceso es de 64*4*3=768 bytes

*/

// Si un proceso pide escribir en memoria, hay que verificar que haya lugar disponible total en la última tabla.
// En caso de que haya, escribirá todas las páginas necesarias.
// En caso de que no haya, hay que validar que se pueda crear otra tabla de páginas.
// En caso negativo, significa que ya está creado el último nivel de tabla de páginas posible (CANTIDAD_NIVELES)
    // Devolver error de escritura por falta de espacio?
// En caso afirmativo, crear nueva tabla de páginas y escribir lo necesario (validar antes que lo que se pide escribir entre en una tabla de página nueva entera)



// TABLA DE PAGINAS (para cada proceso)
// nroPag | nroMarco
// nroPag | nroMarco
// nroPag | nroMarco
// nroPag | sgteTP 



typedef struct ENTRADA_TP ENTRADA_TP;

typedef struct {
    ENTRADA_TP *entradas; // Array dinámico de entradas
} TABLA_PAGINAS;

struct ENTRADA_TP {
    int nroPag;
    bool presente;
    bool es_hoja;
    union {
        int nroFrame;              // Si es hoja
        TABLA_PAGINAS *sgteTP;     // Si no es hoja
    } link;
};


// En INIT_PROC, cuando determino que hay memoria suficiente, inicializo tabla de página del proceso
// Reservo espacio para las entradas de la tabla
// tabla->entradas = malloc(ENTRADAS_POR_TABLA * sizeof(ENTRADA_TP));



int memoria_disponible(void);