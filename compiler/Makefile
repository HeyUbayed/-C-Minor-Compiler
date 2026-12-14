CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
PREFIX ?= /usr/local
BUILD := build
SRC := src/cminorcc.cpp

.PHONY: all clean install test runtime-test
all: $(BUILD)/cminorcc
$(BUILD)/cminorcc: $(SRC)
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@
install: all
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BUILD)/cminorcc $(DESTDIR)$(PREFIX)/bin/cminorcc
clean:
	rm -rf $(BUILD)
test: all
	python3 tests/run_tests.py
	python3 tests/resource_limits.py
runtime-test: all
	python3 tests/run_runtime_tests.py
