#include "../include/json_simple.hpp"

#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <sstream>

// =============================================================================================
//  Funciones internas para recorrer un texto JSON. 'i' es la posición actual dentro del texto.
// =============================================================================================

static void saltarEspacios(const std::string &s, size_t &i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++;
}

// Lee 4 dígitos hexadecimales (los de un escape \uXXXX)
static bool leerHex4(const std::string &s, size_t &i, unsigned int &codigo) {
    if (i + 4 > s.size()) return false;
    codigo = 0;
    for (int k = 0; k < 4; k++, i++) {
        char c = s[i];
        unsigned int digito;
        if (c >= '0' && c <= '9') digito = static_cast<unsigned int>(c - '0');
        else if (c >= 'a' && c <= 'f') digito = static_cast<unsigned int>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') digito = static_cast<unsigned int>(c - 'A' + 10);
        else return false;
        codigo = codigo * 16 + digito;
    }
    return true;
}

// Agrega un carácter Unicode codificado en UTF-8 (para los escapes \uXXXX)
static void agregarUTF8(std::string &salida, unsigned int codigo) {
    if (codigo < 0x80) {
        salida += static_cast<char>(codigo);
    } else if (codigo < 0x800) {
        salida += static_cast<char>(0xC0 | (codigo >> 6));
        salida += static_cast<char>(0x80 | (codigo & 0x3F));
    } else if (codigo < 0x10000) {
        salida += static_cast<char>(0xE0 | (codigo >> 12));
        salida += static_cast<char>(0x80 | ((codigo >> 6) & 0x3F));
        salida += static_cast<char>(0x80 | (codigo & 0x3F));
    } else {
        salida += static_cast<char>(0xF0 | (codigo >> 18));
        salida += static_cast<char>(0x80 | ((codigo >> 12) & 0x3F));
        salida += static_cast<char>(0x80 | ((codigo >> 6) & 0x3F));
        salida += static_cast<char>(0x80 | (codigo & 0x3F));
    }
}

// Lee un string JSON que empieza en s[i] (en la comilla inicial) y quita los escapes.
// Deja 'i' justo después de la comilla final.
static bool leerString(const std::string &s, size_t &i, std::string &valor) {
    valor.clear();
    if (i >= s.size() || s[i] != '"') return false;
    i++;
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;          // fin del string
        if (c != '\\') {
            valor += c;
            continue;
        }
        if (i >= s.size()) return false;
        char escape = s[i++];
        switch (escape) {
            case '"':  valor += '"';  break;
            case '\\': valor += '\\'; break;
            case '/':  valor += '/';  break;
            case 'b':  valor += '\b'; break;
            case 'f':  valor += '\f'; break;
            case 'n':  valor += '\n'; break;
            case 'r':  valor += '\r'; break;
            case 't':  valor += '\t'; break;
            case 'u': {
                unsigned int codigo;
                if (!leerHex4(s, i, codigo)) return false;
                // Los caracteres fuera del plano básico (ej: emojis) vienen como dos escapes \uD8xx\uDCxx
                if (codigo >= 0xD800 && codigo <= 0xDBFF && i + 1 < s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                    size_t j = i + 2;
                    unsigned int bajo;
                    if (leerHex4(s, j, bajo) && bajo >= 0xDC00 && bajo <= 0xDFFF) {
                        codigo = 0x10000 + ((codigo - 0xD800) << 10) + (bajo - 0xDC00);
                        i = j;
                    }
                }
                agregarUTF8(valor, codigo);
                break;
            }
            default:
                return false; // escape inválido
        }
    }
    return false; // faltó la comilla final
}

// Avanza 'i' hasta el final del valor JSON que empieza en s[i]: string, número, objeto, arreglo,
// true, false o null. Los objetos y arreglos se recorren contando los { [ abiertos, ignorando
// los que aparecen dentro de strings.
static bool saltarValor(const std::string &s, size_t &i) {
    if (i >= s.size()) return false;
    std::string ignorado;

    if (s[i] == '"') return leerString(s, i, ignorado);

    if (s[i] == '{' || s[i] == '[') {
        int profundidad = 0;
        while (i < s.size()) {
            char c = s[i];
            if (c == '"') {
                if (!leerString(s, i, ignorado)) return false;
                continue;
            }
            if (c == '{' || c == '[') {
                profundidad++;
            } else if (c == '}' || c == ']') {
                profundidad--;
                if (profundidad == 0) {
                    i++;
                    return true;
                }
            }
            i++;
        }
        return false; // faltó cerrar un { o un [
    }

    // Número, true, false o null: llega hasta el próximo separador
    size_t inicio = i;
    while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' && s[i] != ' ' && s[i] != '\t' &&
           s[i] != '\n' && s[i] != '\r') {
        i++;
    }
    return i > inicio;
}

// =============================================================================================
//  Crear mensajes
// =============================================================================================

std::string textoJSON(const std::string &texto) {
    std::string resultado = "\"";
    for (char c : texto) {
        switch (c) {
            case '"':  resultado += "\\\""; break;
            case '\\': resultado += "\\\\"; break;
            case '\n': resultado += "\\n";  break;
            case '\r': resultado += "\\r";  break;
            case '\t': resultado += "\\t";  break;
            case '\b': resultado += "\\b";  break;
            case '\f': resultado += "\\f";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    // Otros caracteres de control: \u00XX
                    std::ostringstream hex;
                    hex << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(static_cast<unsigned char>(c));
                    resultado += hex.str();
                } else {
                    resultado += c; // incluye las letras UTF-8 (á, ñ, ...) tal cual
                }
        }
    }
    return resultado + "\"";
}

std::string numeroJSON(double numero) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(4) << numero; // 4 decimales: 0.0001 ms = 0.1 microsegundos
    std::string texto = ss.str();

    // Quitar ceros sobrantes:  25.1000 -> 25.1  ;  20.0000 -> 20
    if (texto.find('.') != std::string::npos) {
        while (texto.back() == '0') texto.pop_back();
        if (texto.back() == '.') texto.pop_back();
    }
    if (texto == "-0") texto = "0";
    return texto;
}

void ObjetoJSON::agregarJSON(const std::string &campo, const std::string &json) {
    if (!campos.empty()) campos += ',';
    campos += textoJSON(campo) + ":" + json;
}

void ObjetoJSON::agregarTexto(const std::string &campo, const std::string &valor) {
    agregarJSON(campo, textoJSON(valor));
}

void ObjetoJSON::agregarNumero(const std::string &campo, double valor) {
    agregarJSON(campo, numeroJSON(valor));
}

void ObjetoJSON::agregarEntero(const std::string &campo, long long valor) {
    agregarJSON(campo, std::to_string(valor));
}

std::string ObjetoJSON::texto() const {
    return "{" + campos + "}";
}

void ArregloJSON::agregarJSON(const std::string &elemento) {
    if (total > 0) elementos += ',';
    elementos += elemento;
    total++;
}

std::string ArregloJSON::texto() const {
    return "[" + elementos + "]";
}

int ArregloJSON::cantidad() const {
    return total;
}

// =============================================================================================
//  Leer mensajes
// =============================================================================================

bool leerCampos(const std::string &json, std::vector<std::pair<std::string, std::string>> &campos) {
    campos.clear();
    size_t i = 0;
    saltarEspacios(json, i);
    if (i >= json.size() || json[i] != '{') return false;
    i++;
    saltarEspacios(json, i);

    if (i < json.size() && json[i] == '}') {
        i++; // objeto vacío: {}
    } else {
        while (true) {
            // "nombre"
            saltarEspacios(json, i);
            std::string nombre;
            if (!leerString(json, i, nombre)) return false;

            // :
            saltarEspacios(json, i);
            if (i >= json.size() || json[i] != ':') return false;
            i++;
            saltarEspacios(json, i);

            // valor
            size_t inicio = i;
            if (!saltarValor(json, i)) return false;
            campos.push_back({nombre, json.substr(inicio, i - inicio)});

            // , (sigue otro campo) o } (fin del objeto)
            saltarEspacios(json, i);
            if (i < json.size() && json[i] == ',') {
                i++;
                continue;
            }
            if (i < json.size() && json[i] == '}') {
                i++;
                break;
            }
            return false;
        }
    }

    saltarEspacios(json, i);
    return i == json.size(); // después del } no debe quedar nada
}

bool leerCampoJSON(const std::string &json, const std::string &campo, std::string &valor) {
    std::vector<std::pair<std::string, std::string>> campos;
    if (!leerCampos(json, campos)) return false;
    for (const auto &par : campos) {
        if (par.first == campo) {
            valor = par.second;
            return true;
        }
    }
    return false;
}

bool leerCampoTexto(const std::string &json, const std::string &campo, std::string &valor) {
    std::string crudo;
    if (!leerCampoJSON(json, campo, crudo)) return false;
    size_t i = 0;
    return leerString(crudo, i, valor) && i == crudo.size();
}

bool leerCampoNumero(const std::string &json, const std::string &campo, double &valor) {
    std::string crudo;
    if (!leerCampoJSON(json, campo, crudo) || crudo.empty()) return false;
    char *fin = nullptr;
    double numero = std::strtod(crudo.c_str(), &fin);
    if (fin == crudo.c_str() || *fin != '\0') return false; // no era un número
    valor = numero;
    return true;
}

bool leerCampoEntero(const std::string &json, const std::string &campo, long long &valor) {
    std::string crudo;
    if (!leerCampoJSON(json, campo, crudo) || crudo.empty()) return false;
    char *fin = nullptr;
    long long numero = std::strtoll(crudo.c_str(), &fin, 10);
    if (fin == crudo.c_str() || *fin != '\0') return false; // no era un entero
    valor = numero;
    return true;
}

int contarElementos(const std::string &arreglo) {
    size_t i = 0;
    saltarEspacios(arreglo, i);
    if (i >= arreglo.size() || arreglo[i] != '[') return -1;
    i++;
    saltarEspacios(arreglo, i);

    int cantidad = 0;
    if (i < arreglo.size() && arreglo[i] == ']') {
        i++; // arreglo vacío: []
    } else {
        while (true) {
            saltarEspacios(arreglo, i);
            if (!saltarValor(arreglo, i)) return -1;
            cantidad++;
            saltarEspacios(arreglo, i);
            if (i < arreglo.size() && arreglo[i] == ',') {
                i++;
                continue;
            }
            if (i < arreglo.size() && arreglo[i] == ']') {
                i++;
                break;
            }
            return -1;
        }
    }

    saltarEspacios(arreglo, i);
    return i == arreglo.size() ? cantidad : -1;
}

// =============================================================================================
//  Mostrar mensajes
// =============================================================================================

std::string formatearJSON(const std::string &json) {
    std::string resultado;
    int nivel = 0;
    bool dentroDeString = false;

    auto nuevaLinea = [&]() {
        resultado += '\n';
        resultado.append(static_cast<size_t>(nivel > 0 ? nivel : 0) * 2, ' ');
    };

    for (size_t i = 0; i < json.size(); i++) {
        char c = json[i];

        // Dentro de un string se copia todo tal cual (incluidos los { } , : que aparezcan)
        if (dentroDeString) {
            resultado += c;
            if (c == '\\' && i + 1 < json.size()) {
                resultado += json[++i]; // carácter escapado, ej: \"
            } else if (c == '"') {
                dentroDeString = false;
            }
            continue;
        }

        switch (c) {
            case '"':
                dentroDeString = true;
                resultado += c;
                break;
            case '{':
            case '[': {
                // Un objeto o arreglo vacío se deja en la misma línea:  "respuesta": []
                size_t j = i + 1;
                saltarEspacios(json, j);
                if (j < json.size() && (json[j] == '}' || json[j] == ']')) {
                    resultado += c;
                    resultado += json[j];
                    i = j;
                } else {
                    resultado += c;
                    nivel++;
                    nuevaLinea();
                }
                break;
            }
            case '}':
            case ']':
                nivel--;
                nuevaLinea();
                resultado += c;
                break;
            case ',':
                resultado += c;
                nuevaLinea();
                break;
            case ':':
                resultado += ": ";
                break;
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                break; // los espacios originales se reemplazan por la indentación
            default:
                resultado += c;
        }
    }
    return resultado;
}
