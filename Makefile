# Makefile - Labirinto 3D
# Linux/WSL: make        Windows (MSYS2 UCRT64): make        macOS: make
CXX      = g++
CXXFLAGS = -O2 -Wall

ifeq ($(OS),Windows_NT)
    LIBS = -lfreeglut -lglu32 -lopengl32
    TARGET = labirinto.exe
else
    UNAME := $(shell uname -s)
    ifeq ($(UNAME),Darwin)
        LIBS = -framework GLUT -framework OpenGL
    else
        LIBS = -lGL -lGLU -lglut -ldl -lpthread -lm
    endif
    TARGET = labirinto
endif

SRCS = main.cpp maze.cpp levels.cpp textures.cpp lights.cpp entities.cpp audio.cpp hud.cpp
OBJS = $(SRCS:.cpp=.o)
HDRS = $(wildcard *.h)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LIBS)

# audio.cpp inclui o miniaudio.h (enorme): compila sem avisos
audio.o: audio.cpp $(HDRS)
	$(CXX) -O2 -w -c audio.cpp -o audio.o

%.o: %.cpp $(HDRS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: run clean
