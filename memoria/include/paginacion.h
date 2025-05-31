#include <memoria.h>


// LOGICA PENDIENTE

// Si un proceso pide escribir en memoria, hay que verificar que haya lugar disponible total en la última tabla.
// En caso de que haya, escribirá todas las páginas necesarias.
// En caso de que no haya, hay que validar que se pueda crear otra tabla de páginas.
// En caso negativo, significa que ya está creado el último nivel de tabla de páginas posible (CANTIDAD_NIVELES)
    // Devolver error de escritura por falta de espacio?
// En caso afirmativo, crear nueva tabla de páginas y escribir lo necesario (validar antes que lo que se pide escribir entre en una tabla de página nueva entera)

// En INIT_PROC, cuando determino que hay memoria suficiente, inicializo tabla de página del proceso
// Reservo espacio para las entradas de la tabla
// tabla->entradas = malloc(ENTRADAS_POR_TABLA * sizeof(ENTRADA_TP));



// --------------------------------------- ESTRUCTURAS ---------------------------------------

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


// --------------------------------------- VARIABLES GLOBALES ---------------------------------------

extern void* MEMORIA_USUARIO; // Espacio de memoria reservado para procesos
extern int MEMORIA_USUARIO_EN_USO; // Bytes en uso de la memoria de usuario
extern uint8_t* BITMAP_MARCOS; // Bitmap para control de marcos libres y en uso
extern int CANTIDAD_MARCOS; // Cantidad de marcos en la memoria de usuario
extern int PAGINAS_TOTALES_PROCESO; // Páginas totales que puede llegar a tener un proceso
extern int MAX_PROCESOS; // Cantidad máxima de procesos que se pueden tener en memoria si todos ocupan todas sus páginas
extern t_dictionary *PROCESO_TABLAS; // Array de relaciones PID/Tabla de páginas raíz.


// --------------------------------------- FUNCIONES ---------------------------------------

// INICIALIZACION

void inicializar_MEMORIA_USUARIO();
void inicializar_BITMAP_MARCOS();
void inicializar_PROCESO_TABLAS();

// FUNCIONES DE PROCESO_TABLAS

TABLA_PAGINAS *obtenerTablaRaiz(int);
void destruir_tabla_paginas_recursiva(TABLA_PAGINAS*, int);
void destruir_tabla_paginas(void*);
bool registrarProceso(int, TABLA_PAGINAS*);
bool borrarProceso(int);
void destruir_PROCESO_TABLAS();

// FUNCIONES DE MEMORIA

int memoria_usada(void);
int memoria_disponible(void);
void registrar_uso_memoria(int);

// FUNCIONES DE BITMAP

static inline bool frame_libre(int frame) { return (BITMAP_MARCOS[frame / 8] &   (1u << (frame % 8))) == 0; }
static inline void ocupar_frame(int frame) { BITMAP_MARCOS[frame / 8] |=  (1u << (frame % 8)); }
static inline void liberar_frame(int frame) { BITMAP_MARCOS[frame / 8] &= ~(1u << (frame % 8)); }
int reservar_frame_libre(void);

// FUNCIONES DE TABLA DE PAGINAS

TABLA_PAGINAS *crear_tabla_paginas(int);
//bool mapear_pagina_a_marco(int pid, int nroPagina, int nroFrame);

// FINALIZACION
void liberarMemoriaPaginacion();