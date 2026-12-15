// =============================================================================================
//  JSON mínimo para los mensajes del Buscador SistOpe (Entrega 4, problema 1) - PARTE 1
//
//  Los tres procesos (BUSCADOR, CACHE y MOTOR) se envían un objeto JSON por línea, por ejemplo:
//      {"query":"anillo rojo","origen_respuesta":"CACHE","tiempo_cache_ms":0.28,...}
//  Estas funciones alcanzan para crear y leer esos mensajes (no es un parser JSON completo).
// =============================================================================================
#ifndef JSON_SIMPLE_HPP
#define JSON_SIMPLE_HPP

#include <string>
#include <utility>
#include <vector>

// ------------------------------------ Crear mensajes ------------------------------------------

// Texto -> string JSON con comillas y caracteres especiales escapados:   dijo "hola"  ->  "dijo \"hola\""
std::string textoJSON(const std::string &texto);

// Número -> texto JSON con hasta 4 decimales y sin ceros sobrantes:   25.1000 -> 25.1   ;   0.0000 -> 0
std::string numeroJSON(double numero);

// Arma un objeto JSON de una sola línea, con los campos en el orden en que se agregan.
//   ObjetoJSON m;  m.agregarTexto("query", "hola");  m.agregarEntero("topk", 3);
//   m.texto()  ->  {"query":"hola","topk":3}
class ObjetoJSON {
public:
    void agregarTexto(const std::string &campo, const std::string &valor);  // "campo":"valor"
    void agregarNumero(const std::string &campo, double valor);             // "campo":25.1
    void agregarEntero(const std::string &campo, long long valor);          // "campo":3
    void agregarJSON(const std::string &campo, const std::string &json);    // "campo":<valor que ya es JSON, ej: [..]>
    std::string texto() const;

private:
    std::string campos; // "campo":valor,"campo":valor,...
};

// Arma un arreglo JSON:  [elemento1,elemento2,...]. Cada elemento ya debe estar en formato JSON
// (por ejemplo, el texto() de un ObjetoJSON).
class ArregloJSON {
public:
    void agregarJSON(const std::string &elemento);
    std::string texto() const;
    int cantidad() const;

private:
    std::string elementos;
    int total = 0;
};

// ------------------------------------ Leer mensajes -------------------------------------------

// Separa los campos del primer nivel de un objeto JSON. Cada campo queda como (nombre, valor en JSON):
//   {"query":"hola","topk":3,"respuesta":[...]}  ->  (query, "hola") (topk, 3) (respuesta, [...])
// Retorna false si el texto no es un objeto JSON válido.
bool leerCampos(const std::string &json, std::vector<std::pair<std::string, std::string>> &campos);

// Buscan un campo del primer nivel del objeto. Retornan false si el campo no existe o no es del tipo pedido.
bool leerCampoJSON(const std::string &json, const std::string &campo, std::string &valor);   // tal cual, ej: [..]
bool leerCampoTexto(const std::string &json, const std::string &campo, std::string &valor);  // sin comillas
bool leerCampoNumero(const std::string &json, const std::string &campo, double &valor);
bool leerCampoEntero(const std::string &json, const std::string &campo, long long &valor);

// Cantidad de elementos de un arreglo JSON ("[]" -> 0). Retorna -1 si no es un arreglo válido.
int contarElementos(const std::string &arreglo);

// ------------------------------------ Mostrar mensajes ----------------------------------------

// Agrega saltos de línea e indentación (2 espacios) para mostrar un mensaje JSON por pantalla.
std::string formatearJSON(const std::string &json);

#endif
