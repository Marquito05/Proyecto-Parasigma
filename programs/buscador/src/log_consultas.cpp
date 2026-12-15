#include "../include/log_consultas.hpp"
#include "../../../include/json_simple.hpp"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

// Fecha y hora local con milisegundos:  2026-12-14 16:30:05.123
static std::string fechaHoraActual() {
    auto ahora = std::chrono::system_clock::now();
    std::time_t segundos = std::chrono::system_clock::to_time_t(ahora);
    long long milisegundos =
        std::chrono::duration_cast<std::chrono::milliseconds>(ahora.time_since_epoch()).count() % 1000;

    std::tm local{};
    localtime_r(&segundos, &local);

    std::ostringstream texto;
    texto << std::put_time(&local, "%Y-%m-%d %H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << milisegundos;
    return texto.str();
}

bool carpetaDelLogExiste(const std::string &ruta) {
    std::string carpeta = std::filesystem::path(ruta).parent_path().string();
    if (!carpeta.empty() && !std::filesystem::is_directory(carpeta)) {
        std::cout << "ERROR! No existe la carpeta '" << carpeta << "' del log de consultas (revise PATH_LOG_BUSCADOR en el .env)\n";
        return false;
    }
    return true;
}

bool abrirLog(std::ofstream &archivo, const std::string &ruta) {
    archivo.open(ruta, std::ios::app); // app: se agrega al final del archivo
    if (!archivo.is_open()) {
        std::cout << "ERROR! No se pudo abrir el log de consultas '" << ruta << "' (revise los permisos)\n";
        return false;
    }
    return true;
}

void registrarConsulta(std::ofstream &archivo, pid_t pid, const DatosRespuesta &datos) {
    ObjetoJSON registro;
    registro.agregarTexto("fecha_hora", fechaHoraActual());
    registro.agregarEntero("pid", static_cast<long long>(pid));
    registro.agregarTexto("query", datos.query);
    registro.agregarTexto("origen_respuesta", datos.origen);
    registro.agregarNumero("tiempo_cache_ms", datos.tiempoCache);
    registro.agregarNumero("tiempo_motor_ms", datos.tiempoMotor);
    registro.agregarNumero("tiempo_total_ms", datos.tiempoTotal);
    registro.agregarEntero("cantidad_resultados", datos.cantidadResultados);

    archivo << registro.texto() << '\n';
    archivo.flush(); // se escribe de inmediato: si el programa se interrumpe, el registro no se pierde
}
