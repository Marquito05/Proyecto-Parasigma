// =============================================================================================
//  PARTE 2: memoria caché (ver PARTE2.md)
//  La PARTE 1 (src/main.cpp) ya crea al MOTOR, recibe las consultas del BUSCADOR por el pipe y llama a
//  estas dos funciones. La PARTE 2 las implementa en src/cache.cpp.
// =============================================================================================
#ifndef CACHE_HPP
#define CACHE_HPP

#include "../../../include/ipc.hpp"

#include <string>

// Memoria caché: guarda como máximo 'capacidad' consultas distintas, cada una con su resultado
struct MemoriaCache {
    int capacidad = 0; // CACHE_SIZE

    // PARTE 2: agregar aquí las estructuras para guardar las consultas y aplicar la política de
    // reemplazo. Por ejemplo, para FIFO:
    //   std::map<std::string, std::string> resultados;  // query -> arreglo "respuesta" guardado
    //   std::queue<std::string> orden;                   // orden de llegada (sale el más antiguo)
};

// Lee CACHE_SIZE del .env, valida que sea un entero positivo y deja la caché vacía.
// Retorna false (y muestra el error por std::cerr) si la variable falta o no es válida.
bool iniciarCache(MemoriaCache &cache);

// Atiende UNA consulta del BUSCADOR, por ejemplo {"query":"anillo rojo"}:
//   - CACHE HIT : arma la respuesta con lo guardado, sin consultar al motor.
//   - CACHE MISS: le pregunta al motor (consultarProceso), guarda el resultado y lo responde.
// Deja en 'respuesta' el mensaje JSON (una línea) que se envía al BUSCADOR.
// Retorna false solo si se perdió la comunicación con el MOTOR.
bool atenderConsulta(MemoriaCache &cache, ProcesoHijo &motor, const std::string &consulta, std::string &respuesta);

#endif
