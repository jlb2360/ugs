# ==============================================================================
# UGS PC Simulator Makefile
# ==============================================================================

CXX      := g++
TARGET   := build/sim/ugs_sim
BUILD_DIR := build/sim

# Include directories
INCLUDES := \
	-Iprotocol \
	-Ifirmware/src/model \
	-Ifirmware/src/controller \
	-Ifirmware/src/view \
	-Ifirmware/src/drivers/include

# Compiler & Linker Flags
# -MMD -MP generates .d dependency files so header edits trigger rebuilds
CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -g -O0 -MMD -MP $(INCLUDES)
LDFLAGS  := -pthread

# Source files (shared MVC + sim drivers + sim entry point)
SRCS := \
	$(wildcard firmware/src/model/*.cpp) \
	$(wildcard firmware/src/controller/*.cpp) \
	$(wildcard firmware/src/view/*.cpp) \
	$(wildcard firmware/src/drivers/sim/*.cpp) \
	firmware/sim/main.cpp

# Map each .cpp to build/sim/<path>.o and .d
OBJS := $(patsubst %.cpp, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)

# ==============================================================================
# Targets
# ==============================================================================

.PHONY: all sim run clean bear

all: sim

sim: $(TARGET)

# Link the simulator executable
$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Built simulator: $@"

# Compile .cpp -> .o (creating subdirectories inside build/sim as needed)
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build and run the simulator
run: sim
	./$(TARGET)

# Generate compile_commands.json for clangd / Neovim
bear: clean
	bear -- $(MAKE) sim

clean:
	rm -rf $(BUILD_DIR)

# Include auto-generated header dependencies
-include $(DEPS)
