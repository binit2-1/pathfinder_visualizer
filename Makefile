CXX := g++
CXXFLAGS := -std=c++11 -O2 -Wall -Wextra -Iinclude
LDLIBS := -lsfml-graphics -lsfml-window -lsfml-system

SOURCES := pathfinder.cpp \
	src/Algorithms.cpp \
	src/Button.cpp \
	src/Grid.cpp \
	src/Visualizer.cpp

TARGET := pathfinder

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

clean:
	rm -f $(TARGET)
