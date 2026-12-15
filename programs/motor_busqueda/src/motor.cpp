#include "../include/motor.hpp"
#include "../../../include/env_config.hpp" // leerVariableEnv()
#include "../../../include/json_simple.hpp"

#include <iostream>

// =============================================================================================
//  VERSIÓN PROVISORIA: la reemplaza la PARTE 3 (ver PARTE3.md)
//  Todavía no se carga el índice: todas las consultas se responden sin resultados.
//  Sirve para que el sistema funcione de punta a punta mientras se completa la PARTE 3.
// =============================================================================================

bool cargarMotor(Motor &motor) {
    // PARTE 3: leer y validar TOPK; cargar INDICE_FILE en motor.indice y MAPA_LIBROS_FILE en motor.nombres.
    motor.topk = 0;
    return true;
}

std::string responderConsulta(const Motor &motor, const std::string &consulta) {
    // PARTE 3: separar la consulta en palabras, calcular el score de cada libro, ordenar, quedarse con
    // los TOPK mejores, buscar sus nombres reales y medir tiempo_motor_ms.
    std::string query;
    leerCampoTexto(consulta, "query", query);

    ObjetoJSON respuesta;
    respuesta.agregarTexto("query", query);
    respuesta.agregarNumero("tiempo_motor_ms", 0);
    respuesta.agregarEntero("topk", motor.topk);
    respuesta.agregarJSON("respuesta", "[]");
    return respuesta.texto();
}
