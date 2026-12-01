# ---- Config -----------------------------------------------------------
CXX       := g++
SRC       := game.cpp
OUT_DIR   := out

CXXFLAGS  := -std=c++17 -Wall

# ---- Web (Emscripten) config ------------------------------------------
EMXX      := em++
WEB_DIR   := web
WEB_OUT   := $(WEB_DIR)/index.html
WEB_LIBS  := $(WEB_DIR)/libraylib.web.a
WEB_FLAGS := -Os -Wall -std=c++17 -DPLATFORM_WEB -s USE_GLFW=3 \
             -I $(WEB_DIR) --shell-file $(WEB_DIR)/shell.html

# ---- OS detection -------------------------------------------------------
ifeq ($(OS),Windows_NT)
    TARGET   := $(OUT_DIR)/game.exe
    LDLIBS   := -lraylib -lopengl32 -lgdi32 -lwinmm
    LDFLAGS  := -mwindows
else
    TARGET   := $(OUT_DIR)/game
    LDLIBS   := -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    LDFLAGS  :=
endif

# ---- Rules --------------------------------------------------------------
.PHONY: all run clean web serve

all: $(TARGET)

$(TARGET): $(SRC) | $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

run: $(TARGET)
	./$(TARGET)

# ---- Web rules ----------------------------------------------------------
$(WEB_OUT): $(SRC) $(WEB_LIBS) $(WEB_DIR)/shell.html
	$(EMXX) $(SRC) -o $@ $(WEB_FLAGS) $(WEB_LIBS)

web: $(WEB_OUT)

serve: web
	python3 -m http.server 8080 -d $(WEB_DIR)

clean:
	rm -rf $(OUT_DIR)
	rm -f $(WEB_DIR)/index.html $(WEB_DIR)/index.js $(WEB_DIR)/index.wasm