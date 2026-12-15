// =============================================================================================
//  BUSCADOR (proceso 1): preparación de las consultas y lectura de las respuestas - PARTE 1
// =============================================================================================
#ifndef CONSULTA_HPP
#define CONSULTA_HPP

#include <string>

// Datos de una respuesta que se guardan en el log y se usan en el resumen final
struct DatosRespuesta {
    std::string query;
    std::string origen;         // "CACHE" o "MOTOR_BUSQUEDA"
    double tiempoCache = 0;     // tiempo_cache_ms (lo mide la CACHE)
    double tiempoMotor = 0;     // tiempo_motor_ms (lo mide el MOTOR; 0 si respondió la CACHE)
    double tiempoTotal = 0;     // tiempo_total_ms (lo mide el BUSCADOR)
    int cantidadResultados = 0; // cantidad de libros en "respuesta"
};

// Normaliza el texto ingresado con las mismas reglas del índice invertido
// (ver programs/indice_invertido/src/indice.cpp): minúsculas, solo letras y números (incluye á, é, í,
// ó, ú, ü, ñ), palabras separadas por un espacio y sin repetir.
//     "  Anillo, ROJO... anillo!"  ->  "anillo rojo"
// Así una misma consulta escrita de distinta forma usa la misma entrada de la caché.
std::string normalizarConsulta(const std::string &texto);

// Mensaje que el BUSCADOR envía a la CACHE:  {"query":"anillo rojo"}
std::string crearMensajeConsulta(const std::string &consulta);

// Agrega "tiempo_total_ms" a la respuesta de la CACHE, después de "tiempo_motor_ms" (orden del
// enunciado). Retorna "" si la respuesta no es un objeto JSON válido.
std::string agregarTiempoTotal(const std::string &respuesta, double tiempoTotalMs);

// Lee los datos de la respuesta para el log. Retorna false si no es un objeto JSON válido.
bool leerDatosRespuesta(const std::string &respuesta, DatosRespuesta &datos);

#endif
