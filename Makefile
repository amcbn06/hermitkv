CXX      := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -g -Isrc

HEADERS := $(wildcard src/common/*.h)
TESTS   := build/test_fd build/test_line_reader build/test_command build/test_store

all: build/server

build/server: src/server/main.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/server/main.cpp -o build/server

build/test_fd: tests/test_fd.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_fd.cpp -o build/test_fd

build/test_line_reader: tests/test_line_reader.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_line_reader.cpp -o build/test_line_reader

build/test_command: tests/test_command.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_command.cpp -o build/test_command

build/test_store: tests/test_store.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_store.cpp -o build/test_store

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf build

.PHONY: all test clean