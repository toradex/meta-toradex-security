# jump to OP-TEE where this layer places it
EXTRA_OEMAKE:append = " BL32_BASE=${TDX_OPTEE_ADDR_LOAD}"
