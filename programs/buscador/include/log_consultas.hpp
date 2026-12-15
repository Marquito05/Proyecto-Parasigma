// =============================================================================================
//  BUSCADOR (proceso 1): log de consultas en formato JSONL (punto 1.16) - PARTE 1
// =============================================================================================
#ifndef LOG_CONSULTAS_HPP
#define LOG_CONSULTAS_HPP

#include "consulta.hpp"

#include <fstream>
#include <string>
#include <sys/types.h>

// Revisa que exista la carpeta del log (mismo criterio que el índice invertido). Muestra el error si no existe.
bool carpetaDelLogExiste(const std::string &ruta);

// Abre el log en modo "agregar al final", así no se borran los registros de ejecuciones anteriores.
// Retorna false (y muestra el error) si no se pudo abrir.
bool abrirLog(std::ofstream &archivo, const std::string &ruta);

// Escribe un registro: un objeto JSON por línea (JSONL), por ejemplo
// {"fecha_hora":"2026-12-14 16:30:05.123","pid":15234,"query":"anillo rojo","origen_respuesta":"CACHE",
//  "tiempo_cache_ms":0.28,"tiempo_motor_ms":0,"tiempo_total_ms":0.45,"cantidad_resultados":3}
void registrarConsulta(std::ofstream &archivo, pid_t pid, const DatosRespuesta &datos);

#endif
