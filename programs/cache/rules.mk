# Programa CACHE (Entrega 4, problema 1 - proceso 2): memoria caché del Buscador SistOpe
CAC_DIR = programs/cache
CAC_SRC = $(CAC_DIR)/src
CAC_INC = $(CAC_DIR)/include
CAC_OUT = $(OUT_DIR)/cache
CAC_EXEC = $(BIN_DIR)/cache

# Archivos
CAC_MAIN = $(CAC_SRC)/main.cpp
CAC_OBJECTS = $(CAC_OUT)/cache.o
CAC_HEADERS = $(wildcard $(CAC_INC)/*.hpp) $(INC_DIR)/ipc.hpp $(INC_DIR)/json_simple.hpp
# Módulos comunes (carpeta src/ de la raíz): pipes y procesos, mensajes JSON, lectura del .env y utilidades
CAC_COMUN = $(OUT_DIR)/ipc.o $(OUT_DIR)/json_simple.o $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o

$(CAC_EXEC): $(CAC_OBJECTS) $(CAC_COMUN) $(CAC_MAIN) $(CAC_HEADERS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(CAC_OBJECTS) $(CAC_COMUN) $(CAC_MAIN) -o $@

# Compilar los objetos (se recompilan si cambia algún .hpp)
$(CAC_OUT)/%.o: $(CAC_SRC)/%.cpp $(CAC_HEADERS) | $(CAC_OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Crear directorio de objetos
$(CAC_OUT):
	mkdir -p $(CAC_OUT)
