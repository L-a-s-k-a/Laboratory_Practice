# ------------------------------------------------
# Generic Makefile (based on gcc)
# ------------------------------------------------
# List of supported controllers:
#	STM32F446RE -- Target series -> STM32F446 | Target version -> RE
# 	STM32F429ZI -- Target series -> STM32F429 | Target version -> ZI
# 	STM32F411VE -- Target series -> STM32F411 | Target version -> VE
#	STM32F411CE -- Target series -> STM32F411 | Target version -> CE
#	STM32F411RE -- Target series -> STM32F411 | Target version -> RE
# 	STM32F407VE -- Target series -> STM32F407 | Target version -> VE
# 	STM32F103C8 -- Target series -> STM32F103 | Target version -> C8
# 	STM32F103C6 -- Target series -> STM32F103 | Target version -> C6
# ------------------------------------------------

######################################
# target
######################################
TARGET_SERIES = STM32F429
TARGET_VERSION = ZI

######################################
# building variables
######################################
# debug build?
DEBUG = 1
# optimization
OPT = -Og

#######################################
# paths
#######################################
# Build path
ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F103C8)
	BUILD_DIR = build_F103C8
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F103C6)
	BUILD_DIR = build_F103C6
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F407VE)
	BUILD_DIR = build_F407VE
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411VE)
	BUILD_DIR = build_F411VE
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411CE)
	BUILD_DIR = build_F411CE
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411RE)
	BUILD_DIR = build_F411RE
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F429ZI)
	BUILD_DIR = build_F429ZI
else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F446RE)
	BUILD_DIR = build_F446RE
endif

#######################################
# auto-detect CMSIS / STMDevices
# (ищем сначала в папке проекта, потом в F:/STM32/MAKE)
#######################################
ifneq ($(wildcard CMSIS),)
	CMSIS_ROOT = CMSIS
else ifneq ($(wildcard F:/STM32/MAKE/CMSIS),)
	CMSIS_ROOT = F:/STM32/MAKE/CMSIS
else
	CMSIS_ROOT = CMSIS
endif

ifneq ($(wildcard STMDevices),)
	STMDEV_ROOT = STMDevices
else ifneq ($(wildcard F:/STM32/MAKE/STMDevices),)
	STMDEV_ROOT = F:/STM32/MAKE/STMDevices
else
	STMDEV_ROOT = STMDevices
endif

######################################
# selecting source
######################################
# C sources

ifeq ($(TARGET_SERIES), STM32F103)
	SYS = $(CMSIS_ROOT)/Devices/STM32F1xx/Src/system_stm32f1xx.c $(CMSIS_ROOT)/Devices/Src/syscalls.c $(CMSIS_ROOT)/Devices/Src/sysmem.c
	CMSIS_INC_DEV = $(CMSIS_ROOT)/Devices/STM32F1xx/Inc
	CMSIS_INC = $(CMSIS_ROOT)/Include
	ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F103C8)
		ASM = $(STMDEV_ROOT)/STM32F103C8Tx/startup_stm32f103xb.s
		CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F1xx/Inc/STM32f103xB
		LD = $(STMDEV_ROOT)/STM32F103C8Tx/STM32F103C8Tx_FLASH.ld
		DEF = STM32F103xB
	else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F103C6)
		ASM = $(STMDEV_ROOT)/STM32F103x6/startup_stm32f103x6.s
		CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F1xx/Inc/STM32f103x6
		LD = $(STMDEV_ROOT)/STM32F103x6/STM32F103X6_FLASH.ld
		DEF = STM32F103x6
	endif
	MCPU = cortex-m3
	MFPU = NONE
	TRGT_CFG = stm32f1x
else ifeq ($(TARGET_SERIES), STM32F407)
	SYS = $(CMSIS_ROOT)/Devices/STM32F4xx/Src/system_stm32f4xx.c $(CMSIS_ROOT)/Devices/Src/syscalls.c $(CMSIS_ROOT)/Devices/Src/sysmem.c
	ASM = $(STMDEV_ROOT)/STM32F407xx/startup_stm32f407xx.s
	CMSIS_INC_DEV = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc
	CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc/STM32F407xx
	CMSIS_INC = $(CMSIS_ROOT)/Include
	ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F407VE)
		LD = $(STMDEV_ROOT)/STM32F407xx/STM32F407VETx_FLASH.ld
	endif
	DEF = STM32F407xx
	MCPU = cortex-m4
	MFPU = fpv4-sp-d16
	TRGT_CFG = stm32f4x
else ifeq ($(TARGET_SERIES), STM32F411)
	SYS = $(CMSIS_ROOT)/Devices/STM32F4xx/Src/system_stm32f4xx.c $(CMSIS_ROOT)/Devices/Src/syscalls.c $(CMSIS_ROOT)/Devices/Src/sysmem.c
	ASM = $(STMDEV_ROOT)/STM32F411xe/startup_stm32f411xe.s
	CMSIS_INC_DEV = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc
	CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc/STM32F411xE
	CMSIS_INC = $(CMSIS_ROOT)/Include
	ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411VE)
		LD = $(STMDEV_ROOT)/STM32F411xe/STM32F411VETx_FLASH.ld
	else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411CE)
		LD = $(STMDEV_ROOT)/STM32F411xe/STM32F411CEUx_FLASH.ld
	else ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F411RE)
		LD = $(STMDEV_ROOT)/STM32F411xe/STM32F411RETx_FLASH.ld
	endif
	DEF = STM32F411xE
	MCPU = cortex-m4
	MFPU = fpv4-sp-d16
	TRGT_CFG = stm32f4x
else ifeq ($(TARGET_SERIES), STM32F429)
	SYS = $(CMSIS_ROOT)/Devices/STM32F4xx/Src/system_stm32f4xx.c $(CMSIS_ROOT)/Devices/Src/syscalls.c $(CMSIS_ROOT)/Devices/Src/sysmem.c
	ASM = $(STMDEV_ROOT)/STM32F429xx/startup_stm32f429xx.s
	CMSIS_INC_DEV = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc
	CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc/STM32F429xx
	CMSIS_INC = $(CMSIS_ROOT)/Include
	ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F429ZI)
		LD = $(STMDEV_ROOT)/STM32F429xx/STM32F429ZITx_FLASH.ld
	endif
	DEF = STM32F429xx
	MCPU = cortex-m4
	MFPU = fpv4-sp-d16
	TRGT_CFG = stm32f4x
else ifeq ($(TARGET_SERIES), STM32F446)
	SYS = $(CMSIS_ROOT)/Devices/STM32F4xx/Src/system_stm32f4xx.c $(CMSIS_ROOT)/Devices/Src/syscalls.c $(CMSIS_ROOT)/Devices/Src/sysmem.c
	ASM = $(STMDEV_ROOT)/STM32F446xx/startup_stm32f446xx.s
	CMSIS_INC_DEV = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc
	CMSIS_INC_UNIT = $(CMSIS_ROOT)/Devices/STM32F4xx/Inc/STM32F446xx
	CMSIS_INC = $(CMSIS_ROOT)/Include
	ifeq ($(TARGET_SERIES)$(TARGET_VERSION), STM32F446RE)
		LD = $(STMDEV_ROOT)/STM32F446xx/STM32F446RETx_FLASH.ld
	endif
	DEF = STM32F446xx
	MCPU = cortex-m4
	MFPU = fpv4-sp-d16
	TRGT_CFG = stm32f4x
endif

######################################
# source
######################################
C_SOURCES = $(SYS) Core/Src/main.c Core/Src/init.c Core/Src/it_handlers.c
ASM_SOURCES = $(ASM)

#######################################
# binaries
#######################################
PREFIX = arm-none-eabi-
ifdef GCC_PATH
	CC = $(GCC_PATH)/$(PREFIX)gcc
	AS = $(GCC_PATH)/$(PREFIX)gcc -x assembler-with-cpp
	CP = $(GCC_PATH)/$(PREFIX)objcopy
	SZ = $(GCC_PATH)/$(PREFIX)size
else
	CC = $(PREFIX)gcc
	AS = $(PREFIX)gcc -x assembler-with-cpp
	CP = $(PREFIX)objcopy
	SZ = $(PREFIX)size
endif
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

#######################################
# CFLAGS
#######################################
CPU = -mcpu=$(MCPU)

ifneq ($(MFPU), NONE)
	FPU = -mfpu=$(MFPU)
	FLOAT-ABI = -mfloat-abi=hard
endif

MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

AS_DEFS =
C_DEFS = -D$(DEF)
AS_INCLUDES =

C_INCLUDES = -I$(CMSIS_INC_DEV) -I$(CMSIS_INC_UNIT) -I$(CMSIS_INC) -ICore/Inc

ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
CFLAGS += $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

ifeq ($(DEBUG), 1)
	CFLAGS += -g -gdwarf-2
endif

CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

#######################################
# LDFLAGS
#######################################
LDSCRIPT = $(LD) -Wl,--no-warn-rwx-segment
LIBS = -lc -lm -lnosys
LIBDIR =
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).map,--cref -Wl,--gc-sections

all: $(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).elf $(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).hex $(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).bin
	@echo "==========================================="
	@echo "|| The build was completed successfully! ||"
	@echo "==========================================="

#######################################
# build the application
#######################################
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@

$(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).elf: $(OBJECTS) Makefile
	@echo "---------------------   SIZE   ----------------------"
	@$(CC) $(OBJECTS) $(LDFLAGS) -o $@  -Wl,--print-memory-usage
	@echo ""
	@$(SZ) $@
	@echo "-----------------------------------------------------"

$(BUILD_DIR):
	@"mkdir" $@

#######################################
# clean up
#######################################
clean:
	@"rm" -fR $(BUILD_DIR)

#######################################
# openocd
#######################################
flash: all
	openocd -f interface/stlink.cfg -f target/$(TRGT_CFG).cfg -c "program $(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).elf verify reset exit"
	@echo "=================================="
	@echo "|| The download was successful! ||"
	@echo "=================================="

flash-reset: all
	openocd -f interface/stlink.cfg -c "transport select swd" -f target/$(TRGT_CFG).cfg \
		-c "reset_config srst_only srst_nogate connect_assert_srst" \
		-c "adapter speed 1000" \
		-c "program $(BUILD_DIR)/$(TARGET_SERIES)$(TARGET_VERSION).elf verify reset exit"
	@echo "=== Recovery flash successful ==="

erase:
	openocd -f interface/stlink.cfg -c "transport select swd" -f target/$(TRGT_CFG).cfg \
		-c "reset_config srst_only srst_nogate connect_assert_srst" \
		-c "adapter speed 1000" \
		-c "init" -c "reset halt" \
		-c "stm32f4x mass_erase 0" \
		-c "exit"
	@echo "=== Chip erased ==="

#######################################
# dependencies
#######################################
-include $(wildcard $(BUILD_DIR)/*.d)

# *** EOF ***