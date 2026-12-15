#include "../include/consulta.hpp"
#include "../../../include/json_simple.hpp"

#include <algorithm>
#include <cctype>
#include <utility>
#include <vector>

std::string normalizarConsulta(const std::string &texto) {
    std::vector<std::string> palabras;
    std::string actual;

    // Guarda la palabra que se estaba armando (si no estaba repetida) y empieza una nueva
    auto terminarPalabra = [&]() {
        if (!actual.empty() && std::find(palabras.begin(), palabras.end(), actual) == palabras.end()) {
            palabras.push_back(actual);
        }
        actual.clear();
    };

    for (size_t i = 0; i < texto.size(); i++) {
        unsigned char c = static_cast<unsigned char>(texto[i]);

        // Letras con tilde, diéresis y ñ en UTF-8: ocupan 2 bytes y el primero es 0xC3.
        // Se excluyen × (0xC3 0x97) y ÷ (0xC3 0xB7), igual que en el índice invertido.
        if (c == 0xC3 && i + 1 < texto.size()) {
            unsigned char b2 = static_cast<unsigned char>(texto[i + 1]);
            if (b2 >= 0x80 && b2 <= 0xBF && b2 != 0x97 && b2 != 0xB7) {
                if (b2 <= 0x9E) b2 = static_cast<unsigned char>(b2 + 0x20); // mayúscula -> minúscula (Ñ -> ñ)
                actual += static_cast<char>(0xC3);
                actual += static_cast<char>(b2);
                i++;
                continue;
            }
        }

        if (std::isalnum(c)) {
            actual += static_cast<char>(std::tolower(c)); // a-z, A-Z, 0-9
        } else {
            terminarPalabra(); // espacios, puntuación y cualquier otro símbolo separan palabras
        }
    }
    terminarPalabra();

    std::string consulta;
    for (size_t i = 0; i < palabras.size(); i++) {
        if (i > 0) consulta += ' ';
        consulta += palabras[i];
    }
    return consulta;
}

std::string crearMensajeConsulta(const std::string &consulta) {
    ObjetoJSON mensaje;
    mensaje.agregarTexto("query", consulta);
    return mensaje.texto();
}

std::string agregarTiempoTotal(const std::string &respuesta, double tiempoTotalMs) {
    std::vector<std::pair<std::string, std::string>> campos;
    if (!leerCampos(respuesta, campos)) return "";

    // Se copian todos los campos que envió la CACHE (también los adicionales) y se inserta el tiempo
    // total medido por el BUSCADOR justo después de tiempo_motor_ms.
    ObjetoJSON completa;
    bool agregado = false;
    for (const auto &campo : campos) {
        if (campo.first == "tiempo_total_ms") continue; // lo calcula el BUSCADOR, no se usa otro
        completa.agregarJSON(campo.first, campo.second);
        if (campo.first == "tiempo_motor_ms") {
            completa.agregarNumero("tiempo_total_ms", tiempoTotalMs);
            agregado = true;
        }
    }
    if (!agregado) completa.agregarNumero("tiempo_total_ms", tiempoTotalMs);
    return completa.texto();
}

bool leerDatosRespuesta(const std::string &respuesta, DatosRespuesta &datos) {
    std::vector<std::pair<std::string, std::string>> campos;
    if (!leerCampos(respuesta, campos)) return false;

    // Si falta algún campo, queda el valor por defecto ("" o 0)
    datos = DatosRespuesta();
    leerCampoTexto(respuesta, "query", datos.query);
    leerCampoTexto(respuesta, "origen_respuesta", datos.origen);
    leerCampoNumero(respuesta, "tiempo_cache_ms", datos.tiempoCache);
    leerCampoNumero(respuesta, "tiempo_motor_ms", datos.tiempoMotor);
    leerCampoNumero(respuesta, "tiempo_total_ms", datos.tiempoTotal);

    std::string resultados;
    if (leerCampoJSON(respuesta, "respuesta", resultados)) {
        int cantidad = contarElementos(resultados);
        datos.cantidadResultados = cantidad > 0 ? cantidad : 0;
    }
    return true;
}
