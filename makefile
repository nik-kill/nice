CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic

all: nice nice-gui

nice: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o nice

nice-gui: gui.cpp main.cpp
	$(CXX) $(CXXFLAGS) gui.cpp -mwindows -lgdi32 -o nice-gui

clean:
	del /Q nice.exe
	del /Q nice-gui.exe
