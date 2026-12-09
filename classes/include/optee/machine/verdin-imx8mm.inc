# Run OP-TEE at the top of the first 1 GiB of RAM, which exists on every
# Verdin iMX8M Mini RAM variant. The NXP default (0xbe000000) is not backed
# by RAM on 1 GiB modules.
TDX_OPTEE_ADDR_LOAD = "0x7e000000"
