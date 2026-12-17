#include "../include/motor.hpp"
#include "../../../include/env_config.hpp"
#include "../../../include/json_simple.hpp"
#include "../../../include/utils.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string formatearNombreLibro(const std::string &nombreArchivo) {
    std::string limpio = get_trimmed_string(nombreArchivo);
    if (limpio.size() >= 4) {
        std::string ext = limpio.substr(limpio.size() - 4);
        if (ext == ".txt" || ext == ".TXT") {
            limpio.erase(limpio.size() - 4);
        }
    }
    for (char &c : limpio) {
        if (c == '_') {
            c = ' ';
        }
    }
    return limpio;
}

bool parsearParIndice(const std::string &token, int &idLibro, int &cantidad) {
    std::string t = get_trimmed_string(token);
    if (t.size() < 5 || t.front() != '(' || t.back() != ')') {
        return false;
    }
    t = t.substr(1, t.size() - 2);
    const std::size_t coma = t.find(',');
    if (coma == std::string::npos) {
        return false;
    }

    const std::string idStr = get_trimmed_string(t.substr(0, coma));
    const std::string cantStr = get_trimmed_string(t.substr(coma + 1));
    if (!isdigit_string(idStr) || !isdigit_string(cantStr) || idStr.size() > 9 || cantStr.size() > 9) {
        return false;
    }

    try {
        idLibro = std::stoi(idStr);
        cantidad = std::stoi(cantStr);
    } catch (...) {
        return false;
    }

    return idLibro > 0 && cantidad >= 0;
}

bool cargarIndice(Motor &motor, const std::string &rutaIndice) {
    std::ifstream archivo(rutaIndice);
    if (!archivo.is_open()) {
        std::cerr << "[MOTOR] ERROR! No se pudo abrir el índice invertido: '" << rutaIndice << "'\n";
        return false;
    }

    std::string linea;
    while (std::getline(archivo, linea)) {
        linea = get_trimmed_string(linea);
        if (linea.empty()) continue;

        const std::size_t sep = linea.find(';');
        if (sep == std::string::npos) continue;

        const std::string palabra = get_trimmed_string(linea.substr(0, sep));
        if (palabra.empty()) continue;

        std::stringstream ss(linea.substr(sep + 1));
        std::string token;
        std::vector<std::pair<int, int>> ocurrencias;
        while (std::getline(ss, token, ';')) {
            int idLibro = 0;
            int cantidad = 0;
            if (parsearParIndice(token, idLibro, cantidad)) {
                ocurrencias.push_back({idLibro, cantidad});
            }
        }

        if (!ocurrencias.empty()) {
            motor.indice[palabra] = std::move(ocurrencias);
        }
    }

    if (motor.indice.empty()) {
        std::cerr << "[MOTOR] ERROR! El índice invertido está vacío o tiene formato inválido: '" << rutaIndice << "'\n";
        return false;
    }
    return true;
}

bool cargarMapaLibros(Motor &motor, const std::string &rutaMapa) {
    std::ifstream archivo(rutaMapa);
    if (!archivo.is_open()) {
        std::cerr << "[MOTOR] ERROR! No se pudo abrir el mapa de libros: '" << rutaMapa << "'\n";
        return false;
    }

    std::string linea;
    while (std::getline(archivo, linea)) {
        linea = get_trimmed_string(linea);
        if (linea.empty()) continue;

        const std::size_t sep = linea.find(';');
        if (sep == std::string::npos) continue;

        const std::string idStr = get_trimmed_string(linea.substr(0, sep));
        const std::string nombreRaw = get_trimmed_string(linea.substr(sep + 1));
        if (!isdigit_string(idStr) || idStr.size() > 9 || nombreRaw.empty()) continue;

        try {
            const int idLibro = std::stoi(idStr);
            if (idLibro > 0) {
                motor.nombres[idLibro] = formatearNombreLibro(nombreRaw);
            }
        } catch (...) {
            continue;
        }
    }

    if (motor.nombres.empty()) {
        std::cerr << "[MOTOR] ERROR! El mapa de libros está vacío o tiene formato inválido: '" << rutaMapa << "'\n";
        return false;
    }
    return true;
}

} // namespace

bool cargarMotor(Motor &motor) {
    motor.indice.clear();
    motor.nombres.clear();
    motor.topk = 0;

    const std::string valorTopk = leerVariableEnv("TOPK");
    bool topkValido = !valorTopk.empty() && isdigit_string(valorTopk) && valorTopk.size() <= 9;
    int topk = 0;
    if (topkValido) {
        try {
            topk = std::stoi(valorTopk);
            topkValido = topk > 0;
        } catch (...) {
            topkValido = false;
        }
    }

    if (!topkValido) {
        std::cerr << "[MOTOR] ERROR! TOPK debe ser un entero positivo (valor actual: '" << valorTopk << "')\n";
        return false;
    }
    motor.topk = topk;

    const std::string rutaIndice = leerVariableEnv("INDICE_FILE");
    const std::string rutaMapa = leerVariableEnv("MAPA_LIBROS_FILE");
    if (rutaIndice.empty() || rutaMapa.empty()) {
        std::cerr << "[MOTOR] ERROR! Faltan INDICE_FILE o MAPA_LIBROS_FILE en el archivo .env\n";
        return false;
    }

    if (!cargarIndice(motor, rutaIndice) || !cargarMapaLibros(motor, rutaMapa)) {
        return false;
    }

    std::cerr << "[MOTOR] Índice cargado: " << motor.indice.size()
              << " palabras, " << motor.nombres.size()
              << " libros (TOPK=" << motor.topk << ")\n";
    return true;
}

std::string responderConsulta(const Motor &motor, const std::string &consulta) {
    const auto inicio = std::chrono::steady_clock::now();

    std::string query;
    leerCampoTexto(consulta, "query", query);

    std::map<int, long long> scores;
    std::istringstream iss(query);
    std::string palabra;
    while (iss >> palabra) {
        auto it = motor.indice.find(palabra);
        if (it == motor.indice.end()) continue;
        for (const auto &par : it->second) {
            scores[par.first] += par.second;
        }
    }

    std::vector<std::pair<int, long long>> ranking(scores.begin(), scores.end());
    std::sort(ranking.begin(), ranking.end(), [](const auto &a, const auto &b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });

    const std::size_t limite = std::min(ranking.size(), static_cast<std::size_t>(motor.topk));
    ArregloJSON arreglo;
    for (std::size_t i = 0; i < limite; ++i) {
        const int idLibro = ranking[i].first;
        const long long score = ranking[i].second;

        auto itNombre = motor.nombres.find(idLibro);
        const std::string nombre = (itNombre != motor.nombres.end())
                                       ? itNombre->second
                                       : ("Libro " + std::to_string(idLibro));

        ObjetoJSON item;
        item.agregarTexto("libro", nombre);
        item.agregarEntero("score", score);
        arreglo.agregarJSON(item.texto());
    }

    const auto fin = std::chrono::steady_clock::now();
    const double tiempoMotorMs = std::chrono::duration<double, std::milli>(fin - inicio).count();

    ObjetoJSON respuesta;
    respuesta.agregarTexto("query", query);
    respuesta.agregarNumero("tiempo_motor_ms", tiempoMotorMs);
    respuesta.agregarEntero("topk", motor.topk);
    respuesta.agregarJSON("respuesta", arreglo.texto());
    return respuesta.texto();
}
