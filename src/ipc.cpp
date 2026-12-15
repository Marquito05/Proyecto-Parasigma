#include "../include/ipc.hpp"
#include "../include/json_simple.hpp"

#include <cerrno>
#include <csignal>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <vector>

// =============================================================================================
//  Término controlado con Ctrl+C
// =============================================================================================

// Bandera que marca el manejador de señales. 'volatile sig_atomic_t' es el tipo que se puede
// modificar de forma segura dentro de un manejador de señales.
static volatile sig_atomic_t terminoPedido = 0;

static void manejarSenalTermino(int) {
    terminoPedido = 1;
}

void activarTerminoControlado() {
    struct sigaction accion;
    std::memset(&accion, 0, sizeof(accion));
    accion.sa_handler = manejarSenalTermino;
    sigemptyset(&accion.sa_mask);
    // Sin SA_RESTART: si llega Ctrl+C mientras el proceso espera en read() o en getline(), la espera
    // se interrumpe y el programa puede revisar la bandera y terminar en orden.
    accion.sa_flags = 0;
    sigaction(SIGINT, &accion, nullptr);
    sigaction(SIGTERM, &accion, nullptr);
}

bool terminoSolicitado() {
    return terminoPedido != 0;
}

// =============================================================================================
//  Creación del proceso hijo conectado con pipes
// =============================================================================================

bool esEjecutable(const std::string &ruta) {
    std::error_code error;
    return std::filesystem::is_regular_file(ruta, error) && access(ruta.c_str(), X_OK) == 0;
}

bool iniciarProceso(const std::string &ruta, const std::string &nombre, ProcesoHijo &hijo) {
    hijo = ProcesoHijo();
    hijo.nombre = nombre;

    if (!esEjecutable(ruta)) {
        std::cerr << "ERROR! No se encontró el programa " << nombre << " en '" << ruta
                  << "' o no tiene permiso de ejecución (compile con 'make' y revise el .env).\n";
        return false;
    }

    // Si el hijo termina, escribir en su pipe genera la señal SIGPIPE, que por defecto mata al proceso
    // que escribe. Se ignora para que write() solo retorne un error y el programa pueda informarlo.
    signal(SIGPIPE, SIG_IGN);

    // pipe() crea un canal de una sola dirección: lo que se escribe en [1] se lee en [0]
    int haciaHijo[2]; // padre --> hijo  (consultas)
    int desdeHijo[2]; // hijo  --> padre (respuestas)
    if (pipe(haciaHijo) == -1) {
        std::cerr << "ERROR! No se pudo crear el pipe hacia " << nombre << ": " << std::strerror(errno) << "\n";
        return false;
    }
    if (pipe(desdeHijo) == -1) {
        std::cerr << "ERROR! No se pudo crear el pipe desde " << nombre << ": " << std::strerror(errno) << "\n";
        close(haciaHijo[0]);
        close(haciaHijo[1]);
        return false;
    }

    std::cout.flush(); // lo que falte por escribir sale antes de crear el hijo
    pid_t pid = fork();
    if (pid == -1) {
        std::cerr << "ERROR! No se pudo crear el proceso " << nombre << ": " << std::strerror(errno) << "\n";
        close(haciaHijo[0]);
        close(haciaHijo[1]);
        close(desdeHijo[0]);
        close(desdeHijo[1]);
        return false;
    }

    if (pid == 0) {
        // ------------------------------- Proceso hijo -------------------------------
        // dup2: la entrada estándar (0) pasa a ser el pipe de consultas y la salida estándar (1) el
        // pipe de respuestas. Así el programa hijo se comunica usando solo std::cin y std::cout.
        dup2(haciaHijo[0], STDIN_FILENO);
        dup2(desdeHijo[1], STDOUT_FILENO);
        // Los descriptores originales ya no se usan (quedaron copiados en 0 y 1)
        close(haciaHijo[0]);
        close(haciaHijo[1]);
        close(desdeHijo[0]);
        close(desdeHijo[1]);

        // Ctrl+C le llega a todos los procesos de la terminal. El hijo lo ignora (esto se mantiene
        // después de execv) y el BUSCADOR coordina el término, cerrando los pipes en orden.
        signal(SIGINT, SIG_IGN);

        // execv reemplaza el programa de este proceso por el programa hijo (el PID no cambia)
        char *argumentos[] = {const_cast<char *>(ruta.c_str()), nullptr};
        execv(ruta.c_str(), argumentos);

        // execv solo retorna si falló
        std::cerr << "ERROR! No se pudo ejecutar '" << ruta << "': " << std::strerror(errno) << "\n";
        _exit(127); // _exit: termina sin vaciar los buffers que se copiaron del padre
    }

    // ------------------------------- Proceso padre -------------------------------
    // El padre cierra los extremos que usa el hijo. Si no los cerrara, el hijo nunca recibiría EOF
    // cuando el padre cierre su extremo, y el padre no notaría si el hijo termina.
    close(haciaHijo[0]);
    close(desdeHijo[1]);

    hijo.pid = pid;
    hijo.fdEnvio = haciaHijo[1];
    hijo.fdRespuesta = desdeHijo[0];
    return true;
}

// =============================================================================================
//  Envío y recepción de mensajes (una línea = un mensaje)
// =============================================================================================

bool enviarLinea(ProcesoHijo &hijo, const std::string &linea) {
    if (hijo.fdEnvio == -1) return false;

    std::string mensaje = linea + "\n";
    size_t enviados = 0;
    while (enviados < mensaje.size()) {
        ssize_t n = write(hijo.fdEnvio, mensaje.data() + enviados, mensaje.size() - enviados);
        if (n == -1) {
            if (errno == EINTR) continue; // interrumpido por una señal: se reintenta
            return false;                 // EPIPE: el hijo ya no está leyendo (terminó)
        }
        enviados += static_cast<size_t>(n);
    }
    return true;
}

bool recibirLinea(ProcesoHijo &hijo, std::string &linea) {
    if (hijo.fdRespuesta == -1) return false;

    while (true) {
        // ¿Ya llegó una línea completa?
        size_t salto = hijo.pendiente.find('\n');
        if (salto != std::string::npos) {
            linea = hijo.pendiente.substr(0, salto);
            hijo.pendiente.erase(0, salto + 1);
            return true;
        }

        // Si no, se espera a que el hijo escriba más bytes (read se bloquea mientras tanto)
        char bloque[4096];
        ssize_t n = read(hijo.fdRespuesta, bloque, sizeof(bloque));
        if (n > 0) {
            hijo.pendiente.append(bloque, static_cast<size_t>(n));
        } else if (n == -1 && errno == EINTR) {
            if (terminoSolicitado()) return false; // se presionó Ctrl+C mientras se esperaba
        } else {
            return false; // n == 0: EOF, el hijo cerró su salida (terminó) ; n == -1: error
        }
    }
}

// Lee la siguiente línea que sea un objeto JSON. Las demás líneas no son mensajes del protocolo (por
// ejemplo, un std::cout de depuración olvidado en el hijo): se muestran como aviso y se ignoran, así la
// próxima respuesta sigue correspondiendo a su consulta.
static bool recibirMensaje(ProcesoHijo &hijo, std::string &mensaje) {
    while (recibirLinea(hijo, mensaje)) {
        std::vector<std::pair<std::string, std::string>> campos;
        if (leerCampos(mensaje, campos)) return true;
        std::cerr << "[" << hijo.nombre << "] AVISO: se ignora una línea que no es un mensaje JSON: " << mensaje << "\n";
    }
    return false;
}

bool consultarProceso(ProcesoHijo &hijo, const std::string &mensaje, std::string &respuesta) {
    return enviarLinea(hijo, mensaje) && recibirMensaje(hijo, respuesta);
}

bool esperarListo(ProcesoHijo &hijo, std::string &mensaje) {
    std::string estado;
    return recibirMensaje(hijo, mensaje) && leerCampoTexto(mensaje, "estado", estado) && estado == "LISTO";
}

// =============================================================================================
//  Finalización controlada
// =============================================================================================

// Espera hasta 'milisegundos' a que el hijo termine, revisando cada 20 ms.
// Retorna 1 si terminó (su estado queda en 'estado'), 0 si no terminó a tiempo y -1 si hubo un error.
static int esperarHijo(pid_t pid, int milisegundos, int &estado) {
    for (int esperado = 0;; esperado += 20) {
        pid_t r = waitpid(pid, &estado, WNOHANG); // WNOHANG: revisa sin quedarse bloqueado
        if (r == pid) return 1;
        if (r == -1 && errno != EINTR) return -1;
        if (esperado >= milisegundos) return 0;
        usleep(20 * 1000);
    }
}

int terminarProceso(ProcesoHijo &hijo, int segundos) {
    if (hijo.pid <= 0) return -1;

    // 1. Cerrar los dos pipes. El hijo lee EOF en su entrada estándar, sale de su ciclo de consultas,
    //    libera sus recursos y termina.
    if (hijo.fdEnvio != -1) close(hijo.fdEnvio);
    if (hijo.fdRespuesta != -1) close(hijo.fdRespuesta);
    hijo.fdEnvio = -1;
    hijo.fdRespuesta = -1;
    hijo.pendiente.clear();

    // 2. Esperar al hijo con waitpid(), así no queda como proceso zombie
    int estado = 0;
    int resultado = esperarHijo(hijo.pid, segundos * 1000, estado);

    // 3. Si no terminó a tiempo: SIGTERM y, como último recurso, SIGKILL
    if (resultado == 0) {
        std::cerr << "[" << hijo.nombre << "] no terminó a tiempo: se envía SIGTERM al PID " << hijo.pid << "\n";
        kill(hijo.pid, SIGTERM);
        resultado = esperarHijo(hijo.pid, 1000, estado);
    }
    if (resultado == 0) {
        kill(hijo.pid, SIGKILL);
        resultado = esperarHijo(hijo.pid, 1000, estado);
    }
    hijo.pid = -1;

    if (resultado == 1 && WIFEXITED(estado)) return WEXITSTATUS(estado);
    return -1; // terminó por una señal o no se pudo esperar
}
