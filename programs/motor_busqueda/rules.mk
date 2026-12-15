# Programa MOTOR DE BÚSQUEDA (Entrega 4, problema 1 - proceso 3): consulta del índice invertido
MOT_DIR = programs/motor_busqueda
MOT_SRC = $(MOT_DIR)/src
MOT_INC = $(MOT_DIR)/include
MOT_OUT = $(OUT_DIR)/motor_busqueda
MOT_EXEC = $(BIN_DIR)/motor_busqueda

# Archivos
MOT_MAIN = $(MOT_SRC)/main.cpp
MOT_OBJECTS = $(MOT_OUT)/motor.o
MOT_HEADERS = $(wildcard $(MOT_INC)/*.hpp) $(INC_DIR)/json_simple.hpp
# Módulos comunes (carpeta src/ de la raíz): mensajes JSON, lectura del .env y utilidades
MOT_COMUN = $(OUT_DIR)/json_simple.o $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o

$(MOT_EXEC): $(MOT_OBJECTS) $(MOT_COMUN) $(MOT_MAIN) $(MOT_HEADERS) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(MOT_OBJECTS) $(MOT_COMUN) $(MOT_MAIN) -o $@

# Compilar los objetos (se recompilan si cambia algún .hpp)
$(MOT_OUT)/%.o: $(MOT_SRC)/%.cpp $(MOT_HEADERS) | $(MOT_OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Crear directorio de objetos
$(MOT_OUT):
	mkdir -p $(MOT_OUT)
