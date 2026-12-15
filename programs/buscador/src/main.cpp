#include "../include/consulta.hpp"
#include "../include/log_consultas.hpp"
#include "../../../include/env_config.hpp" // leerVariableEnv(): la misma función que usa el menú principal
#include "../../../include/ipc.hpp"
#include "../../../include/json_simple.hpp"
#include "../../../include/utils.hpp" // get_trimmed_string(), toUpperString()

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <unistd.h>

// =============================================================================================
//  Programa BUSCADOR (Entrega 4, problema 1 - proceso 1) - PARTE 1
//
//  Lo ejecuta el menú principal (opción 9 "Buscador SistOpe"). Crea a la CACHE (proceso 2), que a su
//  vez crea al MOTOR DE BÚSQUEDA (proceso 3). Luego lee las consultas del usuario, las envía a la CACHE
//  por un pipe, muestra el mensaje JSON de respuesta y guarda cada consulta en el log.
// =============================================================================================

// Lee una variable del .env. Si no existe, muestra el error y deja 'ok' en false.
static std::string leerVariable(const std::string &nombre, bool &ok) {
    std::string valor = leerVariableEnv(nombre);
    if (valor.empty()) {
        std::cout << "ERROR! Falta la variable " << nombre << " en el archivo .env\n";
        ok = false;
    }
    return valor;
}

int main() {
    const pid_t pid = getpid();

    std::cout << "\n========================================\n"
              << "            BUSCADOR SistOpe\n"
              << "========================================\n"
              << "PID: " << pid << "\n";

    // 1. Variables de entorno del .env (la carpeta del log se revisa antes de crear los procesos)
    bool ok = true;
    std::string rutaCache = leerVariable("PATH_CACHE", ok);
    std::string rutaLog = leerVariable("PATH_LOG_BUSCADOR", ok);
    if (!ok || !carpetaDelLogExiste(rutaLog)) return 1;

    // 2. Ctrl+C no mata al buscador: marca una bandera y el programa termina en orden (punto 1.18)
    activarTerminoControlado();

    // 3. Crear la CACHE (proceso 2) conectada con dos pipes. La CACHE crea al MOTOR (proceso 3), y cuando
    //    el motor termina de cargar el índice, la CACHE avisa con {"estado":"LISTO",...}
    std::cout << "Iniciando CACHE y MOTOR DE BÚSQUEDA (carga del índice)...\n";
    ProcesoHijo cache;
    if (!iniciarProceso(rutaCache, "CACHE", cache)) return 1;

    std::string listo;
    if (!esperarListo(cache, listo)) {
        bool cancelado = terminoSolicitado();
        if (cancelado) {
            std::cout << "\nInicio cancelado con Ctrl+C." << std::endl;
        } else {
            std::cout << "ERROR! La CACHE o el MOTOR DE BÚSQUEDA no pudieron iniciar (revise los mensajes anteriores)."
                      << std::endl;
        }
        terminarProceso(cache, 10);
        return cancelado ? 0 : 1;
    }
    long long pidMotor = -1;
    leerCampoEntero(listo, "pid_motor", pidMotor);
    std::cout << "Procesos: BUSCADOR (PID " << pid << ") -> CACHE (PID " << cache.pid << ") -> MOTOR DE BÚSQUEDA (PID "
              << pidMotor << ")\n";

    // 4. Abrir el log. Se abre después de crear la CACHE para que los procesos hijos no hereden el archivo abierto.
    std::ofstream archivoLog;
    if (!abrirLog(archivoLog, rutaLog)) {
        terminarProceso(cache, 10);
        return 1;
    }

    std::cout << "Escriba una o más palabras. Para terminar escriba 'salir' (o presione Ctrl+D o Ctrl+C).\n"
              << "----------------------------------------\n";

    // 5. Ciclo de consultas
    int consultas = 0, aciertos = 0, fallos = 0;
    bool comunicacionPerdida = false;
    std::string pedirConsulta = "Ingrese consulta: ";

    while (!terminoSolicitado()) {
        std::cout << "\n" << pedirConsulta << std::flush;
        std::string texto;
        if (!std::getline(std::cin, texto)) { // Ctrl+D (fin de la entrada) o Ctrl+C
            std::cout << "\n";
            break;
        }
        pedirConsulta = "Ingrese nueva consulta: ";

        if (toUpperString(get_trimmed_string(texto)) == "SALIR") break;

        std::string consulta = normalizarConsulta(texto);
        if (consulta.empty()) {
            std::cout << "La consulta no tiene palabras válidas (letras o números). Intente de nuevo.\n";
            continue;
        }

        // Enviar la consulta a la CACHE por el pipe y esperar la respuesta. El tiempo total percibido por
        // el buscador se mide con un reloj monotónico (steady_clock), que no cambia si se ajusta la hora.
        std::string respuesta;
        auto inicio = std::chrono::steady_clock::now();
        bool respondio = consultarProceso(cache, crearMensajeConsulta(consulta), respuesta);
        auto fin = std::chrono::steady_clock::now();

        if (!respondio) {
            if (!terminoSolicitado()) {
                comunicacionPerdida = true;
                std::cout << "ERROR! Se perdió la comunicación con la CACHE (el proceso terminó).\n";
            }
            break;
        }
        double tiempoTotal = std::chrono::duration<double, std::milli>(fin - inicio).count();

        std::string completa = agregarTiempoTotal(respuesta, tiempoTotal);
        DatosRespuesta datos;
        if (completa.empty() || !leerDatosRespuesta(completa, datos)) {
            std::cout << "ERROR! La CACHE envió una respuesta que no es JSON válido:\n" << respuesta << "\n";
            continue;
        }

        // Mensaje JSON completo (punto 1.4) y registro en el log (punto 1.16)
        std::cout << formatearJSON(completa) << "\n";
        if (datos.query != consulta) {
            std::cout << "AVISO: la respuesta trae \"query\":\"" << datos.query << "\" y se consultó \"" << consulta
                      << "\" (revise el campo query en la CACHE).\n";
        }
        datos.query = consulta; // en el log queda la consulta que hizo el usuario
        registrarConsulta(archivoLog, pid, datos);

        consultas++;
        if (datos.origen == "CACHE") aciertos++;
        else if (datos.origen == "MOTOR_BUSQUEDA") fallos++;
    }

    // 6. Finalización controlada (punto 1.18): se cierra el log y luego los pipes. La CACHE recibe EOF,
    //    cierra al MOTOR, lo espera y termina; el BUSCADOR espera a la CACHE con waitpid().
    std::cout << "\nFinalizando el buscador..." << std::endl;
    archivoLog.close();

    pid_t pidCache = cache.pid;
    int codigoCache = terminarProceso(cache, 10);

    std::cout << "CACHE (PID " << pidCache << ") terminó con código " << codigoCache << ".\n"
              << "Consultas realizadas: " << consultas << " (CACHE HIT: " << aciertos << ", CACHE MISS: " << fallos
              << ")\n"
              << "Log de consultas: " << rutaLog << "\n";

    return (comunicacionPerdida || codigoCache != 0) ? 1 : 0;
}
