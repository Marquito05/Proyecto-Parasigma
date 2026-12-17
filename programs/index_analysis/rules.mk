# Directorios
IDXAN_DIR = programs/index_analysis
IDXAN_SRC = $(IDXAN_DIR)/src
IDXAN_INC = $(IDXAN_DIR)/include
IDXAN_OUT = $(OUT_DIR)/index_analysis
IDXAN_EXEC = $(BIN_DIR)/index_analysis

# Archivos
IDXAN_MAIN = $(IDXAN_SRC)/main.cpp

# Compilar ejecutable de index_analysis
$(IDXAN_EXEC): $(OUT_DIR)/env_config.o $(OUT_DIR)/program_runner.o $(OUT_DIR)/utils.o | $(BIN_DIR)
	$(CXX) $(OUT_DIR)/env_config.o $(OUT_DIR)/program_runner.o $(OUT_DIR)/utils.o -o $@ $(IDXAN_MAIN) -I$(IDXAN_INC) -I$(INC_DIR)

# Compilar objetos de index_analysis
$(IDXAN_OUT)/%.o: $(IDXAN_SRC)/%.cpp | $(IDXAN_OUT)
	$(CXX) $(CXXFLAGS) -I$(IDXAN_INC) -c $< -o $@

# Crear directorio de objetos
$(IDXAN_OUT):
	mkdir -p $(IDXAN_OUT)