CXX_ARM ?= aarch64-linux-gnu-g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Os -fno-math-errno -ffunction-sections -fdata-sections
HEADERS := $(wildcard src/*.hpp)
.PHONY: all test screens package preview
all: build/betalight

build/liblvgl.a: scripts/lvgl.sh lv_conf.h
	bash scripts/lvgl.sh

build/betalight: src/main.cpp src/views.cpp $(HEADERS) build/liblvgl.a
	$(CXX_ARM) $(CXXFLAGS) -I. -Ibuild/include -DLV_CONF_INCLUDE_SIMPLE -Wl,--gc-sections src/main.cpp src/views.cpp build/liblvgl.a -o $@

test:
	mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -g -O1 -fsanitize=address,undefined -Isrc tests/test.cpp -pthread -lutil -o build/tests
	build/tests

screens: build/betalight
	mkdir -p build/screens
	qemu-aarch64 -L /usr/aarch64-linux-gnu build/betalight --screens build/screens
	python3 scripts/artwork.py

package: build/betalight
	bash scripts/package.sh

preview: build/liblvgl.a
	mkdir -p build/preview
	$(CXX_ARM) $(CXXFLAGS) -Isrc -I. -Ibuild/include -DLV_CONF_INCLUDE_SIMPLE -Wl,--gc-sections tests/preview.cpp src/views.cpp build/liblvgl.a -o build/preview-test
	qemu-aarch64 -L /usr/aarch64-linux-gnu build/preview-test
	python3 scripts/preview.py
