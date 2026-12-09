CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -Wshadow -g -Isrc -pthread

# every header under src/, every src/common/*.cpp and every tests/test_*.cpp is picked up automatically
HEADERS    := $(shell find src -name '*.h')
COMMON_SRC := $(wildcard src/common/*.cpp)
TESTS   := $(patsubst tests/%.cpp,build/%,$(wildcard tests/test_*.cpp))

all: build/server build/kvcli

build/server: src/server/main.cpp $(COMMON_SRC) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(COMMON_SRC) -o $@

build/kvcli: src/client/kvcli.cpp $(COMMON_SRC) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(COMMON_SRC) -o $@

build/test_%: tests/test_%.cpp $(COMMON_SRC) $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(COMMON_SRC) -o $@

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf build

.PHONY: all test clean
