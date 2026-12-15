# compatible machine in OP-TEE source code
OPTEEMACHINE = "imx-mx8mmevk"

# uart base address (to print debug messages)
UART_BASE_ADDR = "0x30860000"

# eMMC RPMB partition device node ID
TDX_OPTEE_FS_RPMB_DEV_ID ?= "0"

# extra arguments to build OP-TEE OS
OPTEE_OS_EXTRA_MACHINE_ARGS = "\
    CFG_TZDRAM_START=${TDX_OPTEE_ADDR_LOAD} \
    CFG_DDR_SIZE=0x100000000 \
    CFG_CORE_LARGE_PHYS_ADDR=y \
    CFG_CORE_ARM64_PA_BITS=36 \
"
