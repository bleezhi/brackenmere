BUILD_DIR = build
ROM_NAME = brackenmere
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk

src = $(wildcard src/*.c)

all: $(BUILD_DIR)/$(ROM_NAME).z64
$(BUILD_DIR)/$(ROM_NAME).z64: $(BUILD_DIR)/$(ROM_NAME).elf
$(BUILD_DIR)/$(ROM_NAME).elf: $(src:%.c=$(BUILD_DIR)/%.o)

clean:
	rm -rf $(BUILD_DIR)

-include $(wildcard $(BUILD_DIR)/*.d)
.PHONY: all clean
