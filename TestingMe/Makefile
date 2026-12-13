# Hotel Manager - compilation avec raylib
# Linux  : sudo apt install libraylib-dev (ou compiler raylib depuis GitHub)
# Windows: w64devkit / MinGW avec raylib installe
# macOS  : brew install raylib

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SRC      = $(wildcard *.cpp)
TARGET   = HotelManager

OBJEXTRA =
ifeq ($(OS),Windows_NT)
  LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
  TARGET  = HotelManager.exe
  # Icone de l'exe : hotel.rc -> hotel_res.o (windres fait partie de MinGW / w64devkit)
  OBJEXTRA = hotel_res.o
else ifeq ($(shell uname),Darwin)
  LDFLAGS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
  LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: $(TARGET)

hotel_res.o: hotel.rc hotel.ico
	windres hotel.rc -O coff -o hotel_res.o

$(TARGET): $(SRC) $(OBJEXTRA)
	$(CXX) $(CXXFLAGS) $(SRC) $(OBJEXTRA) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET) HotelManager.exe hotel_res.o
