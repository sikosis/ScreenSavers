CXX ?= c++
CXXFLAGS ?= -O2
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Werror
TARGET = esheep-test

.PHONY: test
test: $(TARGET)
	./$(TARGET)

$(TARGET): WalkTest.cpp ../src/Walk.h
	$(CXX) $(CXXFLAGS) WalkTest.cpp -o $(TARGET)
