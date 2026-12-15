#include "../include/cache.hpp"
#include "../../../include/env_config.hpp" // leerVariableEnv()
#include "../../../include/json_simple.hpp"
#include "../../../include/utils.hpp"

#include <iostream>
#include <chrono>
#include <cstddef>
#include <string>

static double milisegundos(std::chrono::steady_clock::time_point start, std::chrono::steady_clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// FIFO insertion
static void guardarEnCache(MemoriaCache &cache, const std::string &query, long long topk, const std::string &resultados) {
    if (cache.capacidad <= 0) return;                              
    if (cache.entradas.find(query) != cache.entradas.end()) return;

    const std::size_t capacidad = static_cast<std::size_t>(cache.capacidad);
    while (cache.entradas.size() >= capacidad && !cache.orden.empty()) {
        cache.entradas.erase(cache.orden.front()); 
        cache.orden.pop();
    }

    EntradaCache entrada;
    entrada.topk = topk;
    entrada.respuesta = resultados;
    cache.entradas[query] = entrada;
    cache.orden.push(query);
}

bool iniciarCache(MemoriaCache &cache) {
    const std::string valor = leerVariableEnv("CACHE_SIZE");
    bool valido = !valor.empty() && isdigit_string(valor) && valor.size() <= 9;
    int numero = 0;
    if (valido) {
        numero = std::stoi(valor);
        valido = numero > 0;
    }

    if (!valido) {
        std::cerr << "[CACHE] ERROR! CACHE_SIZE debe ser un entero positivo (valor actual: " << valor << ")\n";
        return false;
    }

    cache.capacidad = numero;
    cache.entradas.clear();
    while (!cache.orden.empty()) cache.orden.pop();
    return true;
}

bool atenderConsulta(MemoriaCache &cache, ProcesoHijo &motor, const std::string &consulta, std::string &respuesta) {
    const auto start = std::chrono::steady_clock::now();
    std::string query;
    leerCampoTexto(consulta, "query", query);

    // CACHE HIT
    auto it = cache.entradas.find(query);
    if (it != cache.entradas.end()) {
        const long long topk = it->second.topk;
        const std::string &resultados = it->second.respuesta;
        const double tiempoCache = milisegundos(start, std::chrono::steady_clock::now());

        ObjetoJSON mensaje;
        mensaje.agregarTexto("query", query);
        mensaje.agregarTexto("origen_respuesta", "CACHE");
        mensaje.agregarNumero("tiempo_cache_ms", tiempoCache);
        mensaje.agregarNumero("tiempo_motor_ms", 0);
        mensaje.agregarEntero("topk", topk);
        mensaje.agregarJSON("respuesta", resultados);
        respuesta = mensaje.texto();
        return true;
    }


    // CACHE MISS
    const double tiempoBusquedaLocal = milisegundos(start, std::chrono::steady_clock::now());

    std::string respuestaMotor;
    if (!consultarProceso(motor, consulta, respuestaMotor)) return false;

    double tiempoMotor = 0;
    long long topk = 0;
    std::string resultados = "[]";
    leerCampoNumero(respuestaMotor, "tiempo_motor_ms", tiempoMotor);
    leerCampoEntero(respuestaMotor, "topk", topk);
    leerCampoJSON(respuestaMotor, "respuesta", resultados);

    const auto inicioGuardado = std::chrono::steady_clock::now();
    guardarEnCache(cache, query, topk, resultados);
    const double tiempoCache = tiempoBusquedaLocal + milisegundos(inicioGuardado, std::chrono::steady_clock::now());

    ObjetoJSON mensaje;
    mensaje.agregarTexto("query", query);
    mensaje.agregarTexto("origen_respuesta", "MOTOR_BUSQUEDA");
    mensaje.agregarNumero("tiempo_cache_ms", tiempoCache);
    mensaje.agregarNumero("tiempo_motor_ms", tiempoMotor);
    mensaje.agregarEntero("topk", topk);
    mensaje.agregarJSON("respuesta", resultados);
    respuesta = mensaje.texto();
    return true;
}
