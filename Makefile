CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wshadow -g -Isrc -pthread

# every header under src/ and every tests/test_*.cpp is picked up automatically
HEADERS := $(shell find src -name '*.h')
TESTS   := $(patsubst tests/%.cpp,build/%,$(wildcard tests/test_*.cpp))

all: build/server

build/server: src/server/main.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

build/test_%: tests/test_%.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf build

.PHONY: all test clean
