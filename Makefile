BUILD_DIR = build
SOURCE_DIR = src
include $(N64_INST)/include/n64.mk
APP ?= bench
COUNT ?= 0
LAB ?= 0
PICTURE ?= 0
N64_CFLAGS += -DLAB=$(LAB) -DCOUNT=$(COUNT) -DPICTURE=$(PICTURE) $(EXTRA)
all: $(APP).z64
$(BUILD_DIR)/cpu.o: $(wildcard asm/*)
	@mkdir -p $(dir $@)
	$(N64_CC) -c -march=vr4300 -mtune=vr4300 -mabi=o64 -Wa,-I. -Wa,--defsym,COUNT=$(COUNT) -o $@ asm/cpu.s
$(BUILD_DIR)/$(APP).elf: $(BUILD_DIR)/$(APP).o $(BUILD_DIR)/gb.o $(BUILD_DIR)/enter.o $(BUILD_DIR)/cpu.o
ifeq ($(APP),lab)
N64_ROM_ELFCOMPRESS = 0
else
$(BUILD_DIR)/$(APP).dfs: $(wildcard filesystem/*)
$(APP).z64: $(BUILD_DIR)/$(APP).dfs
endif
$(APP).z64: N64_ROM_TITLE = "GB CPU test"
-include $(wildcard $(BUILD_DIR)/*.d)
