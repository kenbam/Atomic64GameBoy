BUILD_DIR = build
SOURCE_DIR = src
include $(N64_INST)/include/n64.mk
APP ?= bench
COUNT ?= 0
LAB ?= 0
PICTURE ?= 0
SOUND ?= $(PICTURE)
N64_CFLAGS += -DLAB=$(LAB) -DCOUNT=$(COUNT) -DPICTURE=$(PICTURE) -DSOUND=$(SOUND) $(EXTRA)
all: $(APP).z64
$(BUILD_DIR)/cpu.o: $(wildcard asm/*)
	@mkdir -p $(dir $@)
	$(N64_CC) -c -march=vr4300 -mtune=vr4300 -mabi=o64 -Wa,-I. -Wa,--defsym,COUNT=$(COUNT) -Wa,--defsym,PICTURE=$(PICTURE) -o $@ asm/cpu.s
ifeq ($(PICTURE),1)
PICTURE_OBJECTS = $(BUILD_DIR)/screen.o $(BUILD_DIR)/run.o $(BUILD_DIR)/battery.o $(BUILD_DIR)/clock.o $(BUILD_DIR)/save.o $(BUILD_DIR)/flash.o $(BUILD_DIR)/picture.o $(BUILD_DIR)/rsp_lines.o
endif
ifeq ($(APP),mixtest)
PICTURE_OBJECTS = $(BUILD_DIR)/rsp_mix.o
endif
$(BUILD_DIR)/$(APP).elf: $(PICTURE_OBJECTS) $(BUILD_DIR)/$(APP).o $(BUILD_DIR)/gb.o $(BUILD_DIR)/cart.o $(BUILD_DIR)/sound.o $(BUILD_DIR)/speaker.o $(BUILD_DIR)/enter.o $(BUILD_DIR)/cpu.o
ifneq ($(filter 1,$(LAB))$(filter lab,$(APP)),)
N64_ROM_ELFCOMPRESS = 0
endif
ifeq ($(filter lab mixtest player,$(APP)),)
$(BUILD_DIR)/$(APP).dfs: $(wildcard filesystem/*)
$(APP).z64: $(BUILD_DIR)/$(APP).dfs
endif
ifneq ($(filter play player,$(APP)),)
$(APP).z64: N64_ROM_SAVETYPE = flashram
endif
$(APP).z64: N64_ROM_TITLE = $(if $(filter player,$(APP)),"Atomic64 Game Boy","GB CPU test")
-include $(wildcard $(BUILD_DIR)/*.d)
