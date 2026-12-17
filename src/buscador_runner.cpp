#include "../include/buscador_runner.hpp"
#include "../include/env_config.hpp"     // leerVariableEnv()
#include "../include/program_runner.hpp" // ejecutarPrograma(), protegerArgumento(), argumentoSeguro()
#include "../include/utils.hpp"          // get_trimmed_string(), isdigit_string()

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h> // access()

// =============================================================================================
//  Opción 9 del menú principal: "Buscador SistOpe" (Entrega 4, problema 1) - PARTE 1
// =============================================================================================

// Lee una variable obligatoria del .env. Si falta, muestra el error y deja 'ok' en false.
static std::string variableObligatoria(const std::string &nombre, bool &ok) {
    std::string valor = leerVariableEnv(nombre);
    if (valor.empty()) {
        std::cout << "ERROR! Falta la variable " << nombre << " en el archivo .env\n";
        ok = false;
    }
    return valor;
}

static void pausaMenu() {
    std::cout << "\nPresione ENTER para volver al menú principal...";
    std::string pausa;
    getline(std::cin, pausa);
}

// El programa debe existir y tener permiso de ejecución
static bool programaValido(const std::string &variable, const std::string &ruta) {
    if (!argumentoSeguro(ruta)) {
        std::cout << "ERROR! La ruta de " << variable << " no puede contener comillas simples (').\n";
        return false;
    }
    std::error_code error;
    if (!std::filesystem::is_regular_file(ruta, error) || access(ruta.c_str(), X_OK) != 0) {
        std::cout << "ERROR! No se encontró el programa '" << ruta << "' (" << variable
                  << ") o no tiene permiso de ejecución. Compile con 'make' y revise el .env.\n";
        return false;
    }
    return true;
}

// "(12,345)" -> true: un par (ID del libro, cantidad) del índice invertido
static bool esParIdCantidad(const std::string &texto) {
    if (texto.size() < 5 || texto.front() != '(' || texto.back() != ')') return false;
    size_t coma = texto.find(',');
    if (coma == std::string::npos) return false;
    std::string id = texto.substr(1, coma - 1);
    std::string cantidad = texto.substr(coma + 1, texto.size() - coma - 2);
    return !id.empty() && !cantidad.empty() && isdigit_string(id) && isdigit_string(cantidad);
}

// Línea del índice invertido:  palabra;(id,cantidad);(id,cantidad);...
static bool esLineaIndice(const std::string &linea) {
    size_t primero = linea.find(';');
    if (primero == std::string::npos || primero == 0) return false;
    size_t segundo = linea.find(';', primero + 1);
    std::string par = (segundo == std::string::npos) ? linea.substr(primero + 1)
                                                      : linea.substr(primero + 1, segundo - primero - 1);
    return esParIdCantidad(par);
}

// Línea del mapa de libros:  id;nombre
static bool esLineaMapa(const std::string &linea) {
    size_t separador = linea.find(';');
    if (separador == std::string::npos || separador == 0 || separador + 1 >= linea.size()) return false;
    return isdigit_string(linea.substr(0, separador));
}

// Punto 1.2: el archivo debe existir, ser un archivo normal, poder leerse, tener datos y el formato esperado.
static bool validarArchivo(const std::string &variable, const std::string &descripcion, const std::string &ruta,
                           bool (*formatoValido)(const std::string &), const std::string &formato) {
    std::error_code error;
    if (!std::filesystem::exists(ruta, error)) {
        std::cout << "ERROR! No existe el " << descripcion << " '" << ruta << "' (" << variable
                  << "). Créelo con la opción 8 del menú.\n";
        return false;
    }
    if (!std::filesystem::is_regular_file(ruta, error)) {
        std::cout << "ERROR! El " << descripcion << " '" << ruta << "' (" << variable << ") no es un archivo.\n";
        return false;
    }

    std::ifstream archivo(ruta);
    if (!archivo.is_open()) {
        std::cout << "ERROR! No se puede leer el " << descripcion << " '" << ruta << "' (revise los permisos).\n";
        return false;
    }

    // Primera línea con datos
    std::string linea;
    while (getline(archivo, linea)) {
        linea = get_trimmed_string(linea);
        if (!linea.empty()) break;
    }
    if (linea.empty()) {
        std::cout << "ERROR! El " << descripcion << " '" << ruta << "' está vacío. Créelo con la opción 8 del menú.\n";
        return false;
    }
    if (!formatoValido(linea)) {
        std::cout << "ERROR! El " << descripcion << " '" << ruta << "' no tiene el formato " << formato
                  << " (primera línea: '" << linea.substr(0, 60) << "').\n";
        return false;
    }

    std::cout << "  " << descripcion << " (" << variable << "): " << ruta << " ... OK\n";
    return true;
}

// Puntos 1.17 y 5.2: el programa Python de la PARTE 2 lee el log y guarda el gráfico de tiempos.
// Se ejecuta automáticamente desde C++ al cerrar el buscador.
static void llamarAnalisisBuscador() {
    bool ok = true;
    std::string script = variableObligatoria("PATH_ANALISIS_BUSCADOR", ok);
    std::string rutaLog = variableObligatoria("PATH_LOG_BUSCADOR", ok);
    std::string carpeta = variableObligatoria("PATH_GRAFICOS_BUSCADOR", ok);
    if (!ok) return;

    if (!argumentoSeguro(script) || !argumentoSeguro(rutaLog) || !argumentoSeguro(carpeta)) {
        std::cout << "ERROR! Las rutas del análisis no pueden contener comillas simples (').\n";
        return;
    }
    if (!std::filesystem::is_regular_file(script)) {
        std::cout << "ERROR! No se encontró el programa de análisis '" << script << "' (PATH_ANALISIS_BUSCADOR).\n";
        return;
    }

    std::cout << "\nAnálisis de rendimiento de la caché (Python):";
    // Comando:  python3 'python/analisis_buscador.py' 'data/log_buscador.jsonl' 'resultados/graficos_buscador'
    ejecutarPrograma("python3 " + protegerArgumento(script) + " " + protegerArgumento(rutaLog) + " " +
                     protegerArgumento(carpeta));
}

void llamarBuscador() {
    std::cout << "\n=== BUSCADOR SistOpe ===\n";

    // 1. Rutas del .env: los tres programas, el índice invertido y el mapa de libros
    bool ok = true;
    std::string buscador = variableObligatoria("PATH_BUSCADOR", ok);
    std::string cache = variableObligatoria("PATH_CACHE", ok);
    std::string motor = variableObligatoria("PATH_MOTOR_BUSQUEDA", ok);
    std::string indice = variableObligatoria("INDICE_FILE", ok);
    std::string mapa = variableObligatoria("MAPA_LIBROS_FILE", ok);
    if (!ok) {
        pausaMenu();
        return;
    }

    // 2. Validaciones ANTES de ejecutar el buscador: programas compilados (1.1) e índice y mapa (1.2)
    std::cout << "Validando antes de ejecutar el buscador...\n";
    if (!programaValido("PATH_BUSCADOR", buscador) || !programaValido("PATH_CACHE", cache) ||
        !programaValido("PATH_MOTOR_BUSQUEDA", motor) ||
        !validarArchivo("INDICE_FILE", "índice invertido", indice, esLineaIndice, "palabra;(id,cantidad);...") ||
        !validarArchivo("MAPA_LIBROS_FILE", "mapa de libros", mapa, esLineaMapa, "id;nombre")) {
        pausaMenu();
        return;
    }

    // 3. Ejecutar el BUSCADOR con system(): el menú queda esperando hasta que el buscador termine.
    //    Comando que se ejecuta:  exec './bin/buscador'
    //    'exec' hace que la shell (/bin/sh) se reemplace por el buscador. Sin exec, Ctrl+C también le
    //    llegaría a la shell intermedia y el menú vería el programa como interrumpido, aunque el
    //    buscador haya terminado en orden.
    int codigo = ejecutarPrograma("exec " + protegerArgumento(buscador));

    // 4. Con el log ya actualizado, generar el gráfico de rendimiento de la caché
    if (codigo == 0) llamarAnalisisBuscador();

    pausaMenu();
}
