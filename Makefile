# ---- Config -----------------------------------------------------------
CXX       := g++
SRC       := game.cpp
OUT_DIR   := out

CXXFLAGS  := -std=c++17 -Wall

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
.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC) | $(OUT_DIR)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS) $(LDLIBS)

$(OUT_DIR):
	mkdir -p $(OUT_DIR)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(OUT_DIR)