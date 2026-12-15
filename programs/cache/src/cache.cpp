#include "../include/cache.hpp"
#include "../../../include/env_config.hpp" // leerVariableEnv()
#include "../../../include/json_simple.hpp"

#include <iostream>

// =============================================================================================
//  VERSIÓN PROVISORIA: la reemplaza la PARTE 2 (ver PARTE2.md)
//  Todavía no hay caché: todas las consultas son CACHE MISS y se le preguntan al motor.
//  Sirve para que el sistema funcione de punta a punta mientras se completa la PARTE 2.
// =============================================================================================

bool iniciarCache(MemoriaCache &cache) {
    // PARTE 2: leer CACHE_SIZE con leerVariableEnv("CACHE_SIZE") y validar que sea un entero positivo.
    cache.capacidad = 0;
    return true;
}

bool atenderConsulta(MemoriaCache &cache, ProcesoHijo &motor, const std::string &consulta, std::string &respuesta) {
    // PARTE 2: antes de preguntarle al motor, buscar la consulta en la caché (CACHE HIT), medir
    // tiempo_cache_ms y guardar los resultados del motor respetando CACHE_SIZE y la política de reemplazo.

    std::string query;
    leerCampoTexto(consulta, "query", query);

    // 1. Preguntarle al motor por el pipe y esperar su respuesta:
    //    {"query":"...","tiempo_motor_ms":24.5,"topk":3,"respuesta":[...]}
    std::string respuestaMotor;
    if (!consultarProceso(motor, consulta, respuestaMotor)) return false;

    double tiempoMotor = 0;
    long long topk = 0;
    std::string resultados = "[]";
    leerCampoNumero(respuestaMotor, "tiempo_motor_ms", tiempoMotor);
    leerCampoEntero(respuestaMotor, "topk", topk);
    leerCampoJSON(respuestaMotor, "respuesta", resultados);

    // 2. Armar la respuesta para el BUSCADOR
    ObjetoJSON mensaje;
    mensaje.agregarTexto("query", query);
    mensaje.agregarTexto("origen_respuesta", "MOTOR_BUSQUEDA");
    mensaje.agregarNumero("tiempo_cache_ms", 0);
    mensaje.agregarNumero("tiempo_motor_ms", tiempoMotor);
    mensaje.agregarEntero("topk", topk);
    mensaje.agregarJSON("respuesta", resultados);
    respuesta = mensaje.texto();
    return true;
}
