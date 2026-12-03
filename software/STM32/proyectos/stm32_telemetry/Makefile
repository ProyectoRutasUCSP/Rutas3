
TARGET = stm32_telemetry
BUILD = build
CUBE = ../STM32CubeF4
HAL = $(CUBE)/Drivers/STM32F4xx_HAL_Driver
CMSIS = $(CUBE)/Drivers/CMSIS
USB = $(CUBE)/Middlewares/ST/STM32_USB_Device_Library
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE = arm-none-eabi-size
CFLAGS = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CFLAGS += -O0 -g3 -ffunction-sections -fdata-sections
CFLAGS += -DSTM32F407xx -DUSE_HAL_DRIVER -DUSE_USB_FS -DHSE_VALUE=8000000
CFLAGS += -ICore/Inc
CFLAGS += -I$(HAL)/Inc
CFLAGS += -I$(CMSIS)/Include
CFLAGS += -I$(CMSIS)/Device/ST/STM32F4xx/Include
CFLAGS += -I$(USB)/Core/Inc
CFLAGS += -I$(USB)/Class/CDC/Inc
SOURCES = $(wildcard Core/Src/*.c)
SOURCES += $(filter-out %_template.c,$(wildcard $(HAL)/Src/stm32f4xx_hal*.c))
SOURCES += $(HAL)/Src/stm32f4xx_ll_usb.c
SOURCES += $(filter-out %_template.c,$(wildcard $(USB)/Core/Src/*.c))
SOURCES += $(filter-out %_template.c,$(wildcard $(USB)/Class/CDC/Src/*.c))
STARTUP = startup_stm32f407xx.s
LDSCRIPT = STM32F407ZGTX_FLASH.ld
OBJECTS = $(addprefix $(BUILD)/,$(SOURCES:.c=.o))
OBJECTS += $(BUILD)/startup.o
LDFLAGS = $(CFLAGS) -T$(LDSCRIPT) -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map
LDFLAGS += --specs=nano.specs --specs=nosys.specs
all: $(BUILD)/$(TARGET).bin
$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/startup.o: $(STARTUP)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@
$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
clean:
	rm -rf $(BUILD)
.PHONY: all clean
