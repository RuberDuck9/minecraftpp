BUILD_DIR ?= build
TARGET    := $(BUILD_DIR)/minecraftpp

CC  ?= cc
CXX ?= c++

# includes
GLFW_DIR := include/glfw
THIRD_INC := \
	-isystem $(GLFW_DIR)/include \
	-isystem include/glad/include \
	-isystem include/glm \
	-isystem include/FastNoiseLite \
	-isystem include/stb

# project code
SRC_CXX  := $(wildcard src/*.cpp)
OBJ_CXX  := $(SRC_CXX:%.cpp=$(BUILD_DIR)/%.o)

CXXFLAGS ?= -O3 -g
CXXFLAGS += -std=c++17 -MMD -MP $(THIRD_INC) -Isrc \
	-Wall -Wextra -Werror -Wpedantic -Wconversion -Wdouble-promotion \
	-Wunreachable-code -Wshadow

# glad
GLAD_OBJ := $(BUILD_DIR)/glad/glad.o

# glfw
GLFW_SRC := context.c init.c input.c monitor.c platform.c vulkan.c window.c \
	egl_context.c osmesa_context.c \
	null_init.c null_monitor.c null_window.c null_joystick.c \
	x11_init.c x11_monitor.c x11_window.c xkb_unicode.c glx_context.c \
	posix_module.c posix_time.c posix_thread.c posix_poll.c linux_joystick.c
GLFW_OBJ := $(GLFW_SRC:%.c=$(BUILD_DIR)/glfw/%.o)

CFLAGS_3P := -O2 -w -MMD -MP $(THIRD_INC) -D_GLFW_X11 -D_DEFAULT_SOURCE

LDLIBS := -lpthread -ldl -lm

# build rules
.PHONY: all run clean rebuild
all: $(TARGET)

$(TARGET): $(OBJ_CXX) $(GLAD_OBJ) $(GLFW_OBJ)
	$(CXX) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/src/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(GLAD_OBJ): include/glad/src/glad.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_3P) -c $< -o $@

$(BUILD_DIR)/glfw/%.o: $(GLFW_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_3P) -c $< -o $@

# run from root so shaders and assets loads correctly
run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(BUILD_DIR)

rebuild: clean all

-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)
