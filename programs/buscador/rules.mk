# Programa BUSCADOR (Entrega 4, problema 1 - proceso 1): interfaz de consultas del Buscador SistOpe
BUS_DIR = programs/buscador
BUS_SRC = $(BUS_DIR)/src
BUS_INC = $(BUS_DIR)/include
BUS_OUT = $(OUT_DIR)/buscador
BUS_EXEC = $(BIN_DIR)/buscador

# Archivos
BUS_MAIN = $(BUS_SRC)/main.cpp
BUS_OBJECTS = $(BUS_OUT)/consulta.o $(BUS_OUT)/log_consultas.o
BUS_HEADERS = $(wildcard $(BUS_INC)/*.hpp) $(INC_DIR)/ipc.hpp $(INC_DIR)/json_simple.hpp
# Módulos comunes (carpeta src/ de la raíz): pipes y procesos, mensajes JSON, lectura del .env y utilidades
BUS_COMUN = $(OUT_DIR)/ipc.o $(OUT_DIR)/json_simple.o $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o

$(BUS_EXEC): $(BUS_OBJECTS) $(BUS_COMUN) $(BUS_MAIN) $(BUS_HEADERS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(BUS_OBJECTS) $(BUS_COMUN) $(BUS_MAIN) -o $@

# Compilar los objetos (se recompilan si cambia algún .hpp)
$(BUS_OUT)/%.o: $(BUS_SRC)/%.cpp $(BUS_HEADERS) | $(BUS_OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Crear directorio de objetos
$(BUS_OUT):
	mkdir -p $(BUS_OUT)
