CXX ?= c++
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Werror
TARGET = esheep-test

.PHONY: test
test: $(TARGET)
	./$(TARGET)

$(TARGET): WalkTest.cpp ../src/Walk.h ../src/SpriteSheet.h ../src/Landing.h
	$(CXX) $(CXXFLAGS) WalkTest.cpp -o $(TARGET)
