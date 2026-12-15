#include "../include/cache.hpp"
#include "../../../include/env_config.hpp" // leerVariableEnv()
#include "../../../include/ipc.hpp"
#include "../../../include/json_simple.hpp"

#include <iostream>
#include <string>
#include <unistd.h>

// =============================================================================================
//  Programa CACHE (Entrega 4, problema 1 - proceso 2)
//  Este archivo (procesos y comunicación) es de la PARTE 1. La lógica de la caché es de la PARTE 2 y
//  está en src/cache.cpp.
//
//  Lo crea el BUSCADOR con fork() + execv(). Su entrada estándar (std::cin) es el pipe por el que
//  llegan las consultas y su salida estándar (std::cout) es el pipe por el que responde.
//  IMPORTANTE: todo lo que se escriba en std::cout le llega al BUSCADOR como mensaje. Los mensajes
//  para el usuario (errores, avisos) se escriben en std::cerr, que sigue siendo la terminal.
// =============================================================================================

int main() {
    // 1. PARTE 2: leer y validar CACHE_SIZE y dejar la caché vacía
    MemoriaCache cache;
    if (!iniciarCache(cache)) return 1;

    // 2. Crear el MOTOR DE BÚSQUEDA (proceso 3), conectado con dos pipes
    std::string rutaMotor = leerVariableEnv("PATH_MOTOR_BUSQUEDA");
    if (rutaMotor.empty()) {
        std::cerr << "[CACHE] ERROR! Falta la variable PATH_MOTOR_BUSQUEDA en el archivo .env\n";
        return 1;
    }
    ProcesoHijo motor;
    if (!iniciarProceso(rutaMotor, "MOTOR DE BÚSQUEDA", motor)) return 1;

    // 3. Esperar a que el motor cargue el índice. Avisa con {"estado":"LISTO","pid":...}
    std::string listo;
    if (!esperarListo(motor, listo)) {
        std::cerr << "[CACHE] ERROR! El MOTOR DE BÚSQUEDA no pudo iniciar.\n";
        terminarProceso(motor, 5);
        return 1;
    }

    // 4. Avisar al BUSCADOR que la CACHE y el MOTOR están listos
    ObjetoJSON aviso;
    aviso.agregarTexto("estado", "LISTO");
    aviso.agregarEntero("pid_cache", getpid());
    aviso.agregarEntero("pid_motor", motor.pid);
    std::cout << aviso.texto() << std::endl; // endl vacía el buffer: el mensaje sale de inmediato por el pipe

    // 5. Atender consultas hasta que el BUSCADOR cierre el pipe (std::getline retorna false: EOF)
    int codigo = 0;
    std::string consulta;
    while (std::getline(std::cin, consulta)) {
        std::string respuesta;
        if (!atenderConsulta(cache, motor, consulta, respuesta)) { // PARTE 2
            std::cerr << "[CACHE] ERROR! Se perdió la comunicación con el MOTOR DE BÚSQUEDA.\n";
            codigo = 1;
            break;
        }
        std::cout << respuesta << std::endl;
    }

    // 6. Finalización controlada: cerrar los pipes del MOTOR y esperarlo con waitpid()
    pid_t pidMotor = motor.pid;
    int codigoMotor = terminarProceso(motor, 5);
    std::cerr << "[CACHE] PID " << getpid() << ": MOTOR (PID " << pidMotor << ") terminó con código " << codigoMotor
              << ". CACHE finalizada.\n";

    if (codigoMotor != 0) codigo = 1;
    return codigo;
}
