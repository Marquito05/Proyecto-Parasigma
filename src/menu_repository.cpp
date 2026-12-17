#include "../include/utils.hpp"
#include "../include/program_runner.hpp"
#include "../include/buscador_runner.hpp"

#include <filesystem>
#include <fstream>
#include <algorithm>
#include <iostream>

bool userProfileSearch(const std::string &user_file, const std::string &profile_file, const std::string &user, 
                        const std::string &password, std::map<int, bool> &permList, std::string &profileName) {
    // cargar usuarios
    std::string line, usr, pswd, profile, token;
    std::ifstream usrFile(user_file);

    while (getline(usrFile, line)) {
        line = get_trimmed_string(line);
        if (line.empty()) continue;

        std::stringstream st(line);

        if (!getline(st, token, ',')) continue; 
        token = get_trimmed_string(token);
        if (token.empty() || !std::all_of(token.begin(), token.end(), ::isdigit)) continue;

        try {
            if (stoi(token) <= 0) continue; // ID debe ser > 0
        } catch (...) {
            continue; // Si el ID supera el límite numérico o está corrupto, lo salta
        }

        if (!getline(st, token, ',')) continue; //name
        if (!getline(st, token, ',')) continue; //username
        if (token == user)  {
            usr = token;
        }
        else continue;

        if (!getline(st, token, ',')) continue; //password
        if (token == password) pswd = password;
        else { // caso: usuario valido pero contraseña invalida (usuarios no se pueden repetir)
            std::cout << "Usuario y/o contraseña inválidos.";
            return false;
        }

        if (!getline(st, profile, ',')) continue; //profile
        if (user == usr && password == pswd) { // terminar iteracion si usuario y contraseña son validos
            break;
        }
    }
    usrFile.close();
    //std::cout << "profile: " << profile << '\n';

    if (user == usr && password == pswd) {
        std::ifstream profFile(profile_file); // Checkear perfil
        while (getline(profFile, line)) {
            line = get_trimmed_string(line);
            if (line.empty()) continue; // Ignora líneas vacías

            size_t e = line.find(';');
            if (e == std::string::npos) continue; // Omite líneas corruptas sin ';'

            token = toUpperString(get_trimmed_string(line.substr(0, e))); // name

            // Validar que el nombre del perfil contenga SOLO letras (se salta si tiene números o símbolos)
            if (token.empty() || !isalpha_string(token)) continue; 
            if (token != profile) continue;

            std::string dataline = line.substr(e + 1);
            std::stringstream st(dataline);
            std::string permToken;
            bool permisosValidos = true;
            std::map<int, bool> tempPerms;

            // Validar que cada token de permiso contenga SOLO números
            while (getline(st, permToken, ',')) {
                permToken = get_trimmed_string(permToken);
                if (permToken.empty() || !isdigit_string(permToken)) {
                    permisosValidos = false; // Si un permiso tiene letras, se marca todo el perfil como invalido
                    break;
                }
                try {
                    tempPerms[stoi(permToken)] = true;
                    //std::cout << "permiso: " << permToken << '\n';
                } catch (...) {
                    permisosValidos = false;
                    break;
                }
            }

            // Si la línea tiene permisos inválidos o está vacía, se salta la línea completa
            if (permisosValidos==false || tempPerms.empty()) continue;
            permList = tempPerms;
            profileName = profile; // se devuelve el perfil para mostrarlo y enviarlo a otros programas
            return true;
        }
    }
    return false;

}


static void mostrarMenu(const std::string &user, const std::string &profile) {
    std::cout << "\n========================================\n"
              << "          MENÚ PRINCIPAL - SistOpe\n"
              << "========================================\n"
              << "Usuario: " << user << "\n"
              << "Perfil:  " << profile << "\n"
              << "----------------------------------------\n"
              << "1) Administrar usuarios y perfiles\n"
              << "2) Multiplicar matrices NxM\n"
              << "3) Juego\n"
              << "4) ¿Es palíndromo?\n"
              << "5) Calcular f(x) = x*x + 2x + 8\n"
              << "6) Conteo sobre texto (archivo -f)\n"
              << "7) Conteo sobre archivo\n"
              << "8) Índice invertido\n"
              << "9) Buscador SistOpe\n"
              << "10) Estadísticas de juego multiplayer\n"
              << "11) Análisis de rendimiento del índice invertido\n"
              << "0) Salir\n"
              << "----------------------------------------\n"
              << "Ingresar opción: ";
}

void mainMenu(const std::string &user_file, const std::string &profile_file, std::map<int, bool> &perms,
              std::string &user, const std::string &profile, const std::string &file) {

    int option = -1;
    while (option != 0) {
        mostrarMenu(user, profile);
        std::cin >> std::noskipws >> option;
        while (!std::cin || option <= -1 || option > 11) {
            std::cout << "\nERROR! Ingresar valor numérico válido.";
            mostrarMenu(user, profile);
            sanitizeStream();
            std::cin >> std::noskipws >> option;
        }

        sanitizeStream();
        //std::cout << "option: " << option << "\n";
        if (option == 1 && perms.find(option) != perms.end()) {
            llamarAdminUsuarios(user_file, profile_file);
        }
        else if (option == 1 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 2 && perms.find(option) != perms.end()) {
            llamarMultiplicador(user, profile); // ejecuta ./bin/multi con system()
        }
        else if (option == 2 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 3 && perms.find(option) != perms.end()) {
            llamarJuego(user);
        }
        else if (option == 3 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 4 && perms.find(option) != perms.end()) {
            llamarPalindromo();
        }
        else if (option == 4 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 5 && perms.find(option) != perms.end()) {
            llamarFx();
        }
        else if (option == 5 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 6 && perms.find(option) != perms.end()) {
            llamarConteoTexto(file);
        }
        else if (option == 6 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 7 && perms.find(option) != perms.end()) {
            llamarConteoArchivo();
        }
        else if (option == 7 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 8 && perms.find(option) != perms.end()) {
            llamarIndiceInvertido(""); 
        }
        else if (option == 8 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 9 && perms.find(option) != perms.end()) {
            llamarBuscador(); // ejecuta ./bin/buscador con system() (Entrega 4, problema 1)
        }
        else if (option == 9 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 10 && perms.find(option) != perms.end()) {
            llamarEstadisticasJuego(); // ejecuta ./bin/buscador con system() (Entrega 4, problema 1)
        }
        else if (option == 10 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';

        else if (option == 11 && perms.find(option) != perms.end()) {
            llamarAnalisisIndice(); 
        }
        else if (option == 11 && perms.find(option) == perms.end()) std::cout << "Usuario no tiene permisos para este modulo." << '\n';
    }
}
