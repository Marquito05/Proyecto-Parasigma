// =============================================================================================
//  PARTE 3: motor de búsqueda (ver PARTE3.md)
//  La PARTE 1 (src/main.cpp) ya recibe las consultas de la CACHE por el pipe y envía las respuestas.
//  La PARTE 3 implementa estas dos funciones en src/motor.cpp.
// =============================================================================================
#ifndef MOTOR_HPP
#define MOTOR_HPP

#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Datos que el motor carga una sola vez al iniciar y mantiene en memoria
struct Motor {
    int topk = 0; // TOPK: cantidad máxima de resultados

    // Índice invertido: palabra -> lista de (ID del libro, apariciones de la palabra en ese libro)
    //   anillo;(1,15);(2,8);(3,2)   ->   indice["anillo"] = {(1,15), (2,8), (3,2)}
    std::unordered_map<std::string, std::vector<std::pair<int, int>>> indice;

    // Mapa de libros: ID -> nombre real
    //   1;El señor de los anillos   ->   nombres[1] = "El señor de los anillos"
    std::map<int, std::string> nombres;
};

// Lee TOPK del .env y valida que sea un entero positivo. Carga en memoria el índice invertido
// (INDICE_FILE) y el mapa de libros (MAPA_LIBROS_FILE).
// Retorna false (y muestra el error por std::cerr) si algo falla.
bool cargarMotor(Motor &motor);

// Responde UNA consulta de la CACHE, por ejemplo {"query":"anillo rojo"}, con un mensaje JSON de una línea:
//   {"query":"anillo rojo","tiempo_motor_ms":24.5,"topk":3,"respuesta":[{"libro":"El señor de los anillos","score":20},...]}
std::string responderConsulta(const Motor &motor, const std::string &consulta);

#endif
