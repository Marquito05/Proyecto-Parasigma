COORD_REND_DIR = programs/coordinador_rendimiento
COORD_REND_SRC = $(COORD_REND_DIR)/src
COORD_REND_OUT = $(OUT_DIR)/coordinador_rendimiento
COORD_REND_EXEC = $(BIN_DIR)/coordinador_rendimiento

COORD_REND_MAIN = $(COORD_REND_SRC)/main.cpp
COORD_REND_MAIN_OBJ = $(COORD_REND_OUT)/main.o

$(COORD_REND_EXEC): $(COORD_REND_MAIN_OBJ) $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) $(COORD_REND_MAIN_OBJ) $(OUT_DIR)/env_config.o $(OUT_DIR)/utils.o -o $@

$(COORD_REND_MAIN_OBJ): $(COORD_REND_MAIN) | $(COORD_REND_OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(COORD_REND_OUT):
	mkdir -p $(COORD_REND_OUT)