#include "../include/motor.hpp"
#include "../../../include/json_simple.hpp"

#include <iostream>
#include <string>
#include <unistd.h>

// =============================================================================================
//  Programa MOTOR DE BÚSQUEDA (Entrega 4, problema 1 - proceso 3)
//  Este archivo (procesos y comunicación) es de la PARTE 1. La búsqueda es de la PARTE 3 y está en
//  src/motor.cpp.
//
//  Lo crea la CACHE con fork() + execv(). Su entrada estándar (std::cin) es el pipe por el que llegan
//  las consultas y su salida estándar (std::cout) es el pipe por el que responde.
//  IMPORTANTE: todo lo que se escriba en std::cout le llega a la CACHE como mensaje. Los mensajes para
//  el usuario (errores, avisos) se escriben en std::cerr, que sigue siendo la terminal.
//
//  Se puede probar solo, sin la CACHE:
//      echo '{"query":"anillo rojo"}' | ./bin/motor_busqueda
// =============================================================================================

int main() {
    // 1. PARTE 3: leer TOPK y cargar el índice invertido y el mapa de libros (una sola vez)
    Motor motor;
    if (!cargarMotor(motor)) return 1;

    // 2. Avisar a la CACHE que el motor está listo para recibir consultas
    ObjetoJSON listo;
    listo.agregarTexto("estado", "LISTO");
    listo.agregarEntero("pid", getpid());
    std::cout << listo.texto() << std::endl; // endl vacía el buffer: el mensaje sale de inmediato por el pipe

    // 3. Responder consultas hasta que la CACHE cierre el pipe (std::getline retorna false: EOF)
    std::string consulta;
    while (std::getline(std::cin, consulta)) {
        std::cout << responderConsulta(motor, consulta) << std::endl; // PARTE 3
    }

    // 4. Finalización: la memoria del índice se libera al salir de main
    std::cerr << "[MOTOR] PID " << getpid() << ": la CACHE cerró la comunicación. MOTOR finalizado.\n";
    return 0;
}
