BUILD_DIR  ?= build
BUILD_TYPE ?= Release
GENERATOR  ?= Ninja

.PHONY: all configure build run clean rebuild

all: build

$(BUILD_DIR)/build.ninja: CMakeLists.txt
	cmake -S . -B $(BUILD_DIR) -G $(GENERATOR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE)

configure: $(BUILD_DIR)/build.ninja

build: configure
	cmake --build $(BUILD_DIR)
	@ln -sf $(BUILD_DIR)/compile_commands.json compile_commands.json

run: build
	./$(BUILD_DIR)/minecraftpp

clean:
	rm -rf $(BUILD_DIR) compile_commands.json

rebuild: clean all
