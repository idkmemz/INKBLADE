CXX      := g++
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -Isrc
LDFLAGS  := -municode -mwindows -static -lgdiplus -lwinmm -lgdi32 -luser32

SRCS := src/main.cpp src/data.cpp src/audio.cpp src/renderer.cpp src/game.cpp
TARGET := Inkblade.exe

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) $(LDFLAGS) -o $(TARGET)

clean:
	del /Q $(TARGET) *.obj *.o 2>nul || rm -f $(TARGET) *.obj *.o

.PHONY: all clean
