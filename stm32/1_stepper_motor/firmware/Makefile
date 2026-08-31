TARGET := stepper_motor
BUILD_DIR := build

PREFIX := arm-none-eabi-
CC := $(PREFIX)gcc
CXX := $(PREFIX)g++
OBJCOPY := $(PREFIX)objcopy
SIZE := $(PREFIX)size

C_SOURCES := $(wildcard Core/Src/*.c) \
	$(wildcard Drivers/STM32G4xx_HAL_Driver/Src/*.c)
CPP_SOURCES := $(wildcard Core/Src/*.cpp)
ASM_SOURCES := Core/Startup/startup_stm32g474retx.s

INCLUDES := \
	-ICore/Inc \
	-IDrivers/STM32G4xx_HAL_Driver/Inc \
	-IDrivers/STM32G4xx_HAL_Driver/Inc/Legacy \
	-IDrivers/CMSIS/Device/ST/STM32G4xx/Include \
	-IDrivers/CMSIS/Include

DEFINES := -DUSE_HAL_DRIVER -DSTM32G474xx
CPU_FLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
SECTION_FLAGS := -ffunction-sections -fdata-sections
COMMON_FLAGS := $(CPU_FLAGS) $(DEFINES) $(INCLUDES) $(SECTION_FLAGS) \
	-O2 -g3 -Wall -Wextra -MMD -MP
CFLAGS := $(COMMON_FLAGS) -std=gnu11
CXXFLAGS := $(COMMON_FLAGS) -std=gnu++14 -fno-exceptions -fno-rtti \
	-fno-use-cxa-atexit
ASFLAGS := $(CPU_FLAGS) $(DEFINES) $(INCLUDES) -x assembler-with-cpp -MMD -MP
LDFLAGS := $(CPU_FLAGS) -TSTM32G474RETX_FLASH.ld --specs=nano.specs \
	-Wl,-Map=$(BUILD_DIR)/$(TARGET).map -Wl,--gc-sections -static \
	-Wl,--start-group -lc -lm -lstdc++ -lsupc++ -Wl,--end-group

OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o)) \
	$(addprefix $(BUILD_DIR)/,$(CPP_SOURCES:.cpp=.o)) \
	$(addprefix $(BUILD_DIR)/,$(ASM_SOURCES:.s=.o))
DEPENDENCIES := $(OBJECTS:.o=.d)

.PHONY: all clean

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex \
	$(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) STM32G474RETX_FLASH.ld
	@mkdir -p $(dir $@)
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary -S $< $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(ASFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPENDENCIES)
