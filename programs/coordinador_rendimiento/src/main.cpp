#include "../../../include/env_config.hpp"
#include "../../../include/utils.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string quoteArg(const std::string &s) {
    return "'" + s + "'";
}

std::string timestampAhora() {
    std::time_t ahora = std::time(nullptr);
    std::tm tmLocal{};
#if defined(_WIN32)
    localtime_s(&tmLocal, &ahora);
#else
    localtime_r(&ahora, &tmLocal);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmLocal, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int contarLibrosEnCarpeta(const std::string &carpetaLibros) {
    if (carpetaLibros.empty() || !fs::exists(carpetaLibros) || !fs::is_directory(carpetaLibros)) {
        return 0;
    }
    int count = 0;
    for (const auto &entry : fs::directory_iterator(carpetaLibros)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            ++count;
        }
    }
    return count;
}

bool actualizarNThreadsEnEnv(int nThreads, std::string &valorAnterior, bool &teniaLinea) {
    const std::string rutaEnv = ".env";
    std::ifstream in(rutaEnv);
    if (!in.is_open()) {
        std::cerr << "[Coordinador] ERROR: No se pudo abrir .env para lectura.\n";
        return false;
    }

    std::vector<std::string> lineas;
    std::string linea;
    teniaLinea = false;
    valorAnterior.clear();

    while (std::getline(in, linea)) {
        std::string limpia = linea;
        if (!limpia.empty() && limpia.back() == '\r') {
            limpia.pop_back();
        }
        if (limpia.rfind("N_THREADS=", 0) == 0) {
            teniaLinea = true;
            valorAnterior = limpia.substr(std::string("N_THREADS=").size());
            lineas.push_back("N_THREADS=" + std::to_string(nThreads));
        } else {
            lineas.push_back(limpia);
        }
    }
    in.close();

    if (!teniaLinea) {
        lineas.push_back("N_THREADS=" + std::to_string(nThreads));
    }

    std::ofstream out(rutaEnv, std::ios::trunc);
    if (!out.is_open()) {
        std::cerr << "[Coordinador] ERROR: No se pudo escribir .env.\n";
        return false;
    }

    for (const auto &l : lineas) {
        out << l << "\n";
    }
    out.close();
    return true;
}

void restaurarNThreadsEnEnv(const std::string &valorAnterior, bool teniaLinea) {
    const std::string rutaEnv = ".env";
    std::ifstream in(rutaEnv);
    if (!in.is_open()) return;

    std::vector<std::string> lineas;
    std::string linea;
    while (std::getline(in, linea)) {
        std::string limpia = linea;
        if (!limpia.empty() && limpia.back() == '\r') {
            limpia.pop_back();
        }
        if (limpia.rfind("N_THREADS=", 0) == 0) {
            if (teniaLinea) {
                lineas.push_back("N_THREADS=" + valorAnterior);
            }
        } else {
            lineas.push_back(limpia);
        }
    }
    in.close();

    std::ofstream out(rutaEnv, std::ios::trunc);
    if (!out.is_open()) return;
    for (const auto &l : lineas) {
        out << l << "\n";
    }
}

int ejecutarComandoSincrono(const std::string &cmd) {
    std::cout << "[Coordinador] Ejecutando: " << cmd << "\n";
    std::cout.flush();
    int estado = std::system(cmd.c_str());
    if (estado == -1) return -1;
    if (WIFSIGNALED(estado)) return -1;
    return WEXITSTATUS(estado);
}

} // namespace

int main() {
    int CANT_THREADS[] = {1, 2, 4, 8, 16};
    const int numConfiguraciones = static_cast<int>(sizeof(CANT_THREADS) / sizeof(CANT_THREADS[0]));

    std::string indiceProg = leerVariableEnv("INDICE_PROGRAM");
    std::string librosDir = leerVariableEnv("LIBROS_DIR");
    std::string logPath = leerVariableEnv("PATH_LOG_RENDIMIENTO");
    std::string pythonScript = leerVariableEnv("PATH_ANALISIS_RENDIMIENTO");
    std::string graficosDir = leerVariableEnv("PATH_GRAFICOS_RENDIMIENTO");

    if (indiceProg.empty()) indiceProg = "./bin/indice_invertido";
    if (logPath.empty()) logPath = "data/log_rendimiento_indice.csv";
    if (pythonScript.empty()) pythonScript = "python/analisis_rendimiento_indice.py";
    if (graficosDir.empty()) graficosDir = "resultados/graficos_rendimiento";

    int cantidadLibros = contarLibrosEnCarpeta(librosDir);

    fs::path logFsPath(logPath);
    if (logFsPath.has_parent_path() && !logFsPath.parent_path().empty()) {
        fs::create_directories(logFsPath.parent_path());
    }
    fs::create_directories(graficosDir);

    std::ofstream logFile(logPath, std::ios::trunc);
    if (!logFile.is_open()) {
        std::cerr << "[Coordinador] ERROR: No se pudo crear el archivo de log en '" << logPath << "'.\n";
        return 1;
    }
    logFile << "ID,Inicio,Termino,Threads,Libros,Tiempo_s\n";

    std::string nThreadsOriginal;
    bool teniaNThreads = false;
    std::ifstream envCheck(".env");
    std::string envLine;
    while (std::getline(envCheck, envLine)) {
        if (!envLine.empty() && envLine.back() == '\r') envLine.pop_back();
        if (envLine.rfind("N_THREADS=", 0) == 0) {
            teniaNThreads = true;
            nThreadsOriginal = envLine.substr(std::string("N_THREADS=").size());
            break;
        }
    }
    envCheck.close();

    int ejecucionesExitosas = 0;
    std::string configuracionesProbadas;

    for (int i = 0; i < numConfiguraciones; ++i) {
        int threads = CANT_THREADS[i];
        if (!configuracionesProbadas.empty()) configuracionesProbadas += ", ";
        configuracionesProbadas += std::to_string(threads);

        std::string dummyPrev;
        bool dummyHas = false;
        if (!actualizarNThreadsEnEnv(threads, dummyPrev, dummyHas)) {
            restaurarNThreadsEnEnv(nThreadsOriginal, teniaNThreads);
            return 1;
        }

        std::string inicioStr = timestampAhora();
        auto tInicio = std::chrono::steady_clock::now();

        int rc = ejecutarComandoSincrono(quoteArg(indiceProg));

        auto tFin = std::chrono::steady_clock::now();
        std::string terminoStr = timestampAhora();

        double tiempoSegundos = std::chrono::duration<double>(tFin - tInicio).count();

        if (rc != 0) {
            std::cerr << "[Coordinador] ADVERTENCIA: indice_invertido retornó código " << rc
                      << " con N_THREADS=" << threads << ".\n";
        } else {
            ++ejecucionesExitosas;
        }

        logFile << (i + 1) << ","
                << inicioStr << ","
                << terminoStr << ","
                << threads << ","
                << cantidadLibros << ","
                << std::fixed << std::setprecision(6) << tiempoSegundos << "\n";
        logFile.flush();
    }

    logFile.close();
    restaurarNThreadsEnEnv(nThreadsOriginal, teniaNThreads);

#ifdef _WIN32
    std::string pyCmd = "python " + quoteArg(pythonScript) + " " + quoteArg(logPath) + " " + quoteArg(graficosDir);
#else
    std::string pyCmd = "python3 " + quoteArg(pythonScript) + " " + quoteArg(logPath) + " " + quoteArg(graficosDir);
#endif

    int pyRc = ejecutarComandoSincrono(pyCmd);
    if (pyRc != 0) {
        std::cerr << "[Coordinador] ADVERTENCIA: El script de análisis Python retornó código " << pyRc << ".\n";
    }

    std::cout << "\n========================================\n"
              << "   RESUMEN ANÁLISIS DE RENDIMIENTO\n"
              << "========================================\n"
              << "Ejecuciones completadas : " << ejecucionesExitosas << " / " << numConfiguraciones << "\n"
              << "Cantidad de libros      : " << cantidadLibros << "\n"
              << "Configuraciones threads : [" << configuracionesProbadas << "]\n"
              << "Archivo de log          : " << logPath << "\n"
              << "Carpeta de gráficos PNG : " << graficosDir << "\n"
              << "========================================\n";

    return 0;
}