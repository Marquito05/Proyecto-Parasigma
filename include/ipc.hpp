// =============================================================================================
//  Comunicación entre procesos del Buscador SistOpe (Entrega 4, problema 1) - PARTE 1
//
//  Se usan PIPES (tuberías anónimas). Cada proceso crea a su hijo y queda conectado con él por dos
//  pipes, uno para cada dirección:
//
//      BUSCADOR  ──consulta──►  CACHE  ──consulta (MISS)──►  MOTOR DE BÚSQUEDA
//      (proceso 1)◄─respuesta──  (proceso 2) ◄────respuesta────  (proceso 3)
//
//  iniciarProceso() hace pipe() + fork() + dup2() + execv(): el hijo queda leyendo los mensajes desde
//  su entrada estándar (std::cin) y respondiendo por su salida estándar (std::cout).
//  Cada mensaje es UNA línea con un objeto JSON.
// =============================================================================================
#ifndef IPC_HPP
#define IPC_HPP

#include <string>
#include <sys/types.h>

// Un proceso hijo conectado al proceso actual mediante dos pipes
struct ProcesoHijo {
    std::string nombre;    // nombre para los mensajes por pantalla, ej: "CACHE"
    pid_t pid = -1;        // PID del hijo (lo retorna fork)
    int fdEnvio = -1;      // el padre escribe aquí  -> llega a la entrada estándar del hijo
    int fdRespuesta = -1;  // el padre lee aquí      <- viene de la salida estándar del hijo
    std::string pendiente; // bytes ya leídos del pipe que todavía no completan una línea
};

// Crea el proceso hijo que ejecuta el programa 'ruta' y lo conecta con dos pipes.
// El hijo ignora Ctrl+C: el término lo controla el padre cerrando los pipes (ver terminarProceso).
// Retorna false (y muestra el error) si el programa no existe o no se pudo crear el proceso.
bool iniciarProceso(const std::string &ruta, const std::string &nombre, ProcesoHijo &hijo);

// Envía una línea al hijo (se agrega el '\n'). Retorna false si el hijo ya terminó (pipe roto).
bool enviarLinea(ProcesoHijo &hijo, const std::string &linea);

// Espera y lee una línea completa enviada por el hijo (sin el '\n'). Retorna false si el hijo cerró
// su salida (terminó) o si se presionó Ctrl+C mientras se esperaba (ver activarTerminoControlado).
bool recibirLinea(ProcesoHijo &hijo, std::string &linea);

// Envía un mensaje y espera la respuesta (enviarLinea + recibirLinea).
// Una línea que no es un objeto JSON (por ejemplo, un std::cout de depuración olvidado en el hijo) no es
// parte del protocolo: se muestra como AVISO por std::cerr y se ignora, para que consultas y respuestas
// no se desfasen.
bool consultarProceso(ProcesoHijo &hijo, const std::string &mensaje, std::string &respuesta);

// Espera el primer mensaje del hijo, que avisa que terminó de iniciar:  {"estado":"LISTO",...}
// Lo deja en 'mensaje'. Retorna false si el hijo terminó antes (por ejemplo, por un error en su configuración).
bool esperarListo(ProcesoHijo &hijo, std::string &mensaje);

// Finalización controlada del hijo:
//   1. cierra los dos pipes: el hijo lee EOF (fin de archivo) y sale de su ciclo de consultas;
//   2. espera a que termine con waitpid(), para que no quede como proceso zombie;
//   3. si no termina en 'segundos', le envía SIGTERM (y si tampoco, SIGKILL).
// Retorna el código de salida del hijo (0 = terminó bien) o -1 si terminó por una señal.
int terminarProceso(ProcesoHijo &hijo, int segundos);

// Revisa que 'ruta' sea un archivo con permiso de ejecución
bool esEjecutable(const std::string &ruta);

// Hace que Ctrl+C (SIGINT) y SIGTERM no maten al proceso: solo marcan una bandera, para terminar de
// forma controlada. Lo usa el BUSCADOR, que es el proceso que coordina el término.
void activarTerminoControlado();

// true si se presionó Ctrl+C (o llegó SIGTERM) después de llamar a activarTerminoControlado()
bool terminoSolicitado();

#endif
