FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI:append:verdin-imx8mm = "\
    file://u-boot-optee.cfg \
"

SRC_URI:append:verdin-imx8mp = "\
    file://u-boot-optee.cfg \
    file://dram-banks.cfg \
"

SRC_URI:append:toradex-smarc-imx8mp = "\
    file://u-boot-optee.cfg \
    file://dram-banks.cfg \
"

SRC_URI:append:mx7-generic-bsp = "\
    file://enable-sec-mode.cfg \
"

IMX_BOOT_CONTAINER_FIRMWARE:append = "tee.bin"

# set the OP-TEE load address from TDX_OPTEE_ADDR_LOAD, when defined
do_configure:append:mx8m-generic-bsp() {
    if [ -n "${TDX_OPTEE_ADDR_LOAD}" ]; then
        found=0
        for builddir in ${B} ${B}/*; do
            [ -f "${builddir}/.config" ] || continue
            grep -q '^CONFIG_IMX8M_OPTEE_LOAD_ADDR=' "${builddir}/.config" || continue
            sed -i 's/^CONFIG_IMX8M_OPTEE_LOAD_ADDR=.*/CONFIG_IMX8M_OPTEE_LOAD_ADDR=${TDX_OPTEE_ADDR_LOAD}/' \
                "${builddir}/.config"
            found=1
        done
        [ $found = 1 ] || bbfatal "CONFIG_IMX8M_OPTEE_LOAD_ADDR not found in the U-Boot configuration, so the OP-TEE load address (TDX_OPTEE_ADDR_LOAD) cannot be set"
    fi
}
