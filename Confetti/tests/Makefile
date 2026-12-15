CXXFLAGS += -std=c++17 -Wall -Wextra -pedantic

.PHONY: test
test: burst-test
	./burst-test

burst-test: BurstTest.cpp ../src/Burst.h
	$(CXX) $(CXXFLAGS) BurstTest.cpp -o $@
