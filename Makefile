# Phony targets
.PHONY: all clean run run-user-admin

# Definir compilador y flags
CXX = g++
CXXFLAGS = -std=c++23 -Ofast -Wall -Wextra -Wconversion -Wdouble-promotion -Wduplicated-cond -Wfatal-errors -Wfloat-equal -Wformat=2 -Wlogical-op -Wpedantic -Wshadow -Wundef -Wno-unused-parameter -I$(INC_DIR)

# Directorios
SRC_DIR = src
INC_DIR = include
OUT_DIR = out
BIN_DIR = bin
EXEC = main

# Archivos fuente de programa principal
MAIN = $(SRC_DIR)/main.cpp
SOURCES = $(SRC_DIR)/env_config.cpp $(SRC_DIR)/utils.cpp $(SRC_DIR)/menu_repository.cpp $(SRC_DIR)/program_runner.cpp $(SRC_DIR)/args.cpp $(SRC_DIR)/buscador_runner.cpp

# Archivos objeto programa principal
OBJECTS = $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o $(OUT_DIR)/menu_repository.o $(OUT_DIR)/program_runner.o $(OUT_DIR)/args.o $(OUT_DIR)/buscador_runner.o

# Ejecutable
EXECUTABLE = $(BIN_DIR)/$(EXEC)

all: $(EXECUTABLE) $(BIN_DIR)/user_admin $(BIN_DIR)/matrix_multiplier $(BIN_DIR)/palindromo $(BIN_DIR)/funcion_fx $(BIN_DIR)/conteo $(BIN_DIR)/game $(BIN_DIR)/indice_invertido \
     $(BIN_DIR)/buscador $(BIN_DIR)/cache $(BIN_DIR)/motor_busqueda $(BIN_DIR)/coordinador_rendimiento

# Incluir submodulos
include programs/user_manager/rules.mk
include programs/matrix_multiplier/rules.mk
include programs/palindromo/rules.mk
include programs/function/rules.mk
include programs/conteo/rules.mk
include programs/game/rules.mk
include programs/indice_invertido/rules.mk
# Entrega 4, problema 1: Buscador SistOpe (tres procesos comunicados con pipes)
include programs/buscador/rules.mk
include programs/cache/rules.mk
include programs/motor_busqueda/rules.mk
include programs/coordinador_rendimiento/rules.mk

# Compilar el ejecutable principal enlazando los objetos y main.cpp directamente
# (main.cpp es prerrequisito para que se recompile cuando cambie)
$(EXECUTABLE): $(OBJECTS) $(MAIN) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@ $(MAIN)

# Regla para compilar cada archivo .cpp en su correspondiente .o
$(OUT_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OUT_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Módulos comunes del buscador (Entrega 4): se recompilan si cambia su .hpp
$(OUT_DIR)/ipc.o: $(INC_DIR)/ipc.hpp $(INC_DIR)/json_simple.hpp
$(OUT_DIR)/json_simple.o: $(INC_DIR)/json_simple.hpp
$(OUT_DIR)/buscador_runner.o: $(INC_DIR)/buscador_runner.hpp $(INC_DIR)/program_runner.hpp

# Crear directorios si no existen
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

# Ejecucion
run: $(EXECUTABLE)
	./$(EXECUTABLE) $(ARGS)

# Limpiar los archivos generados
clean:
	rm -rf $(OUT_DIR) $(BIN_DIR)