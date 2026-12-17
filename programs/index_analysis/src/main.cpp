// COORDINADOR (Problema 2, Parte A): análisis de rendimiento del índice invertido.
// Para cada valor de CANT_THREADS configura N_THREADS, ejecuta el generador del índice, mide el
// tiempo y agrega una fila al log CSV:  ID,Inicio,Termino,Threads,Libros,Tiempo_s
// Al terminar ejecuta el análisis en Python, que lee el log y genera los gráficos.
// Variables del .env: INDICE_PROGRAM, LIBROS_DIR, LOG_MOTOR, PY_MOTOR_ANALISIS
#include "../../../include/env_config.hpp" // leerVariableEnv()
#include "../../../include/program_runner.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

int CANT_THREADS[] = {1, 2, 4, 8, 16};

// Fecha y hora actual, ej: "2026-11-30 10:00:00"
string horaActual() {
    time_t ahora = time(nullptr);
    char texto[32];
    strftime(texto, sizeof(texto), "%Y-%m-%d %H:%M:%S", localtime(&ahora));
    return texto;
}

int main() {
    // Configuración desde el .env
    string programa = leerVariableEnv("INDICE_PROGRAM");
    string carpetaLibros = leerVariableEnv("LIBROS_DIR");
    string carpetaLog = leerVariableEnv("PATH_LOG_INDICE");
    string scriptPython = leerVariableEnv("PATH_PYTHON_INDICE");

    if (programa.empty() || carpetaLibros.empty() || carpetaLog.empty() || scriptPython.empty()) {
        cerr << "ERROR! Faltan variables en el .env (INDICE_PROGRAM, LIBROS_DIR, PATH_LOG_INDICE, PATH_PYTHON_INDICE)\n";
        return 1;
    }
    if (!filesystem::is_regular_file(scriptPython)) {
        cerr << "ERROR! No se encontró el programa Python en '" << scriptPython << "'\n";
        return 1;
    }
    if (!filesystem::is_directory(carpetaLibros)) {
        cerr << "ERROR! No se encontró la carpeta de libros '" << carpetaLibros << "'\n";
        return 1;
    }

    // Contar los libros de la carpeta
    int libros = 0;
    for (const auto &archivo : filesystem::directory_iterator(carpetaLibros)) {
        if (archivo.is_regular_file()) libros++;
    }
    if (libros == 0) {
        cerr << "ERROR! La carpeta de libros '" << carpetaLibros << "' no tiene archivos\n";
        return 1;
    }

    // Crear el log CSV: LOG_MOTOR es una carpeta y el log es log_ejecuciones.csv dentro de ella
    // (si LOG_MOTOR ya termina en .csv, se usa tal cual)
    filesystem::path archivoLog = carpetaLog;
    if (archivoLog.extension() != ".csv") archivoLog /= "log_ejecuciones.csv";
    string rutaLog = archivoLog.string();

    error_code ec;
    if (!archivoLog.parent_path().empty()) filesystem::create_directories(archivoLog.parent_path(), ec);

    ofstream log(rutaLog);
    if (!log.is_open()) {
        cerr << "ERROR! No se pudo crear el log '" << rutaLog << "'\n";
        return 1;
    }
    log << "ID,Inicio,Termino,Threads,Libros,Tiempo_s\n";
    log << fixed << setprecision(3);
    cout << fixed << setprecision(3);

    cout << "Análisis de rendimiento: " << libros << " libros en '" << carpetaLibros << "'\n";

    // Una ejecución por cada cantidad de threads
    int id = 0;
    for (int threads : CANT_THREADS) {
        id++;
        cout << "[" << id << "] threads = " << threads << " ... " << flush;

        string inicio = horaActual();
        auto t0 = chrono::steady_clock::now();
        llamarIndiceInvertido(to_string(threads));
        auto t1 = chrono::steady_clock::now();
        string termino = horaActual();

        double segundos = chrono::duration<double>(t1 - t0).count();
        log << id << "," << inicio << "," << termino << "," << threads << "," << libros << "," << segundos << endl;
        cout << segundos << " s\n";
    }

    cout << "Ejecuciones: " << id << " | Libros: " << libros << " | Log: " << rutaLog << "\n";
    log.close();

    // Análisis en Python: lee el log y genera los gráficos (no requiere ejecución manual)
    cout << "Generando gráficos..." << endl; // endl vacía el buffer antes de que Python imprima
    if (system(("python3 \"" + scriptPython + "\" \"" + rutaLog + "\"").c_str()) != 0) {
        cerr << "ERROR! Falló el análisis en Python (" << scriptPython << ")\n";
        return 1;
    }
    return 0;
}